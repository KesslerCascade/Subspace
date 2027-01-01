#include "streak.h"
#include <cx/container.h>
#include <cx/log.h>
#include <cx/platform/os.h>
#include <cx/time.h>
#include "backup/backup.h"
#include "db/database.h"
#include "feature/featureregistry.h"
#include "feature/seededruns/seededruns.h"
#include "feature/publish/publish.h"
#include "feature/streaks/streaks.h"
#include "run/categories.h"
#include "run/runinfo.h"
#include "ui/subspaceui.h"
#include "util/uniqueid.h"

#define DEFAULT_CATEGORY _S"Streak"
#define STATE_MODE       _S"mode"
#define STATE_ONDECK     _S"ondeck"
#define STATE_TITLE      _S"title"

stDeclare(StreakRun);
saDeclare(StreakRun);

void streakCategory(_Inout_ string* out, Subspace* ss)
{
    if (!ssdStringOut(ss->settings, _S"feature/Streaks/settings/category", out) || strEmpty(*out))
        strDup(out, DEFAULT_CATEGORY);
}

void streakChanged(Subspace* ss)
{
    Streaks* feature = fregGet(Streaks, ss->freg);
    if (feature)
        streaksUpdateHangar(feature);
    ssuiUpdateMain(ss->ui, _S"streak");
    ssuiUpdateMain(ss->ui, NULL);   // the button
}

/* ---------- What is kept ---------- */

static void getState(Subspace* ss, strref name, string* out)
{
    strClear(out);
    DbStmt* stmt = dbPrepare(ss->db, _S"SELECT val FROM kc_state WHERE name = ?");
    if (!stmt)
        return;
    dbstmtBind(stmt, 1, stvar(strref, name));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 1)
        stConvert(string, out, stvar, stmt->row.a[0]);
    objRelease(&stmt);
}

// A change gets a later time than the one before, even if that was on a computer whose clock is ahead
static bool setState(Subspace* ss, strref name, strref val)
{
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"INSERT INTO kc_state (name, val, changed) VALUES (?1, ?2, ?3) "
                               "ON CONFLICT (name) DO UPDATE SET val = ?2, changed = max(?3, changed + 1) "
                               "WHERE val <> ?2");
    if (!stmt)
        return false;
    dbstmtBind(stmt, 1, stvar(strref, name));
    dbstmtBind(stmt, 2, stvar(strref, val));
    dbstmtBind(stmt, 3, stvar(int64, clockWall()));
    bool ret = dbstmtExec(stmt);
    objRelease(&stmt);
    if (!ret)
        logStr(Error, _S"Could not save the state of the streak");
    backupRunsEdited(ss->backup);
    return ret;
}

bool streakMode(Subspace* ss)
{
    string val = 0;
    getState(ss, STATE_MODE, &val);
    bool ret = strEq(val, _S"on");
    strDestroy(&val);
    return ret;
}

void streakSetMode(Subspace* ss, bool on)
{
    setState(ss, STATE_MODE, on ? _S"on" : _S"off");
    streakChanged(ss);
}

int32 streakOnDeck(Subspace* ss)
{
    string val = 0;
    getState(ss, STATE_ONDECK, &val);
    int32 ret = streakFindShip(strC(val));
    strDestroy(&val);
    return ret;
}

void streakSetOnDeck(Subspace* ss, int32 ship)
{
    setState(ss, STATE_ONDECK, ship >= 0 && ship < STREAK_SHIPS ? (strref)streakShips[ship].id : _S"");
    streakChanged(ss);
}

void streakSiteTitle(_Inout_ string* out, Subspace* ss)
{
    getState(ss, STATE_TITLE, out);
    if (strEmpty(*out))
        strDup(out, STREAK_SITE_TITLE);
}

void streakSetSiteTitle(Subspace* ss, _In_opt_ strref title)
{
    setState(ss, STATE_TITLE, strEq(title, STREAK_SITE_TITLE) || strEmpty(title) ? _S"" : title);
}

/* ---------- Counting ---------- */

// one that was given up to continue from an older save is continued by the other one
#define WHERE_COUNTS \
    "WHERE category = ?1 COLLATE NOCASE AND NOT (result = 3 AND uid <> '' AND EXISTS " \
    "(SELECT 1 FROM runs AS later WHERE later.fromuid = runs.uid))"

void streakListRuns(_Out_ sa_int64* out, Subspace* ss)
{
    string category = 0;
    saInit(out, int64, 512);
    streakCategory(&category, ss);
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT runid FROM runs " WHERE_COUNTS " AND result <> 0 ORDER BY start, runid");
    if (stmt)
        dbstmtBind(stmt, 1, stvar(string, category));
    while (stmt && dbstmtExec(stmt) && saSize(stmt->row) == 1) {
        int64 runid = 0;
        stConvert(int64, &runid, stvar, stmt->row.a[0]);
        saPush(out, int64, runid);
    }
    objRelease(&stmt);
    strDestroy(&category);
}

void streakListResets(_Out_ sa_int64* out, Subspace* ss)
{
    saInit(out, int64, 4);
    DbStmt* stmt = dbPrepare(ss->db, _S"SELECT time FROM kc_resets WHERE active <> 0 ORDER BY time");
    while (stmt && dbstmtExec(stmt) && saSize(stmt->row) == 1) {
        int64 time = 0;
        stConvert(int64, &time, stvar, stmt->row.a[0]);
        saPush(out, int64, time);
    }
    objRelease(&stmt);
}

bool streakGet(_Out_ StreakCount* out, _Out_ StreakRun* run, _Out_ int64* runid, Subspace* ss)
{
    string category = 0, ship = 0;
    sa_StreakRun runs;
    sa_int64 resets;
    saInit(&runs, opaque(StreakRun), 512);
    *run   = (StreakRun){ .ship = -1 };
    *runid = -1;
    streakCategory(&category, ss);

    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT runid, shiptype, result, start FROM runs " WHERE_COUNTS " ORDER BY start, runid");
    bool ret     = stmt != NULL;
    if (ret)
        dbstmtBind(stmt, 1, stvar(string, category));
    int64 last = -1;
    while (ret && (ret = dbstmtExec(stmt)) && saSize(stmt->row) == 4) {
        StreakRun next = { 0 };
        int32 result   = 0;
        stConvert(int64, &last, stvar, stmt->row.a[0]);
        stConvert(string, &ship, stvar, stmt->row.a[1]);
        stConvert(int32, &result, stvar, stmt->row.a[2]);
        stConvert(int64, &next.start, stvar, stmt->row.a[3]);
        next.ship    = streakFindShip(strC(ship));
        next.outcome = result == RUN_Active ? STREAK_Playing : result == RUN_Victory ? STREAK_Won : STREAK_Lost;
        saPush(&runs, opaque, next);
    }
    objRelease(&stmt);

    streakListResets(&resets, ss);
    streakCount(out, runs.a, saSize(runs), resets.a, saSize(resets));
    if (out->playing >= 0) {
        *run   = runs.a[out->playing];
        *runid = last;
    }
    if (!ret)
        logStr(Error, _S"Could not count the streak");

    saDestroy(&runs);
    saDestroy(&resets);
    strDestroy(&category);
    strDestroy(&ship);
    return ret;
}

static uint32_t systemRandom(uint32_t bound)
{
    // what is left over at the top would make the first ones more likely
    uint32 limit = UINT32_MAX - UINT32_MAX % bound;
    uint32 val;
    do {
        if (!osGenRandom((uint8*)&val, sizeof(val)))
            return 0;
    } while (val >= limit);
    return val % bound;
}

int32 streakPickNext(Subspace* ss, bool fair, _Out_ int32* passed)
{
    StreakCount count;
    StreakRun run;
    int64 runid;
    *passed = -1;
    if (!streakGet(&count, &run, &runid, ss))
        return -1;

    int first;
    int32 ret = streakPick(&count, run.ship, fair, systemRandom, &first);
    *passed   = first;
    if (ret >= 0) {
        logFmt(Info,
               _S"Picked ${string} for the next run${string}${string}",
               stvar(strref, (strref)streakShips[ret].label),
               stvar(strref, first >= 0 ? _S", after " : _S""),
               stvar(strref, first >= 0 ? (strref)streakShips[first].label : _S""));
        streakSetOnDeck(ss, ret);
    }
    return ret;
}

/* ---------- New runs ---------- */

bool streakTakesRun(_Inout_ string* category, Subspace* ss, int32 seed)
{
    int32 chosen = 0;
    bool stable;
    SeededRuns* seeded = fregGet(SeededRuns, ss->freg);
    if (seeded && featureIsEnabled(seeded))
        seededrunsGetNext(seeded, &chosen, &stable);

    if (!fregIsEnabled(ss->freg, _S"Streaks") || !streakMode(ss) || (chosen != 0 && chosen == seed))
        return false;
    streakCategory(category, ss);
    return true;
}

void streakRunStarted(Subspace* ss, _In_opt_ strref shiptype)
{
    string category = 0;
    int32 ship      = streakFindShip(strC(shiptype));
    streakCategory(&category, ss);
    if (!categoriesFind(&category, ss, category))
        categoriesAdd(ss, category);
    if (ship >= 0 && ship == streakOnDeck(ss))
        setState(ss, STATE_ONDECK, _S"");
    strDestroy(&category);
}

/* ---------- Starting over ---------- */

bool streakReset(Subspace* ss)
{
    string id    = 0;
    int64 now    = clockWall();
    DbStmt* stmt = dbPrepare(ss->db, _S"INSERT INTO kc_resets (id, time, active, changed) VALUES (?1, ?2, 1, ?2)");
    if (!stmt)
        return false;
    uniqueidNew(&id, UNIQUEID_Reset);
    dbstmtBind(stmt, 1, stvar(string, id));
    dbstmtBind(stmt, 2, stvar(int64, now));
    bool ret = dbstmtExec(stmt);
    objRelease(&stmt);
    strDestroy(&id);
    if (!ret)
        logStr(Error, _S"Could not reset the streak");
    backupRunsEdited(ss->backup);
    streakChanged(ss);
    return ret;
}

int64 streakLastReset(Subspace* ss)
{
    sa_int64 resets;
    streakListResets(&resets, ss);
    int32 n   = saSize(resets);
    int64 ret = n > 0 ? resets.a[n - 1] : 0;
    saDestroy(&resets);
    return ret;
}

bool streakUndoReset(Subspace* ss)
{
    // it isn't deleted, as another computer that still has it would bring it back
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"UPDATE kc_resets SET active = 0, changed = max(?1, changed + 1) WHERE id = "
                               "(SELECT id FROM kc_resets WHERE active <> 0 ORDER BY time DESC LIMIT 1)");
    if (!stmt)
        return false;
    dbstmtBind(stmt, 1, stvar(int64, clockWall()));
    bool ret = dbstmtExec(stmt);
    objRelease(&stmt);
    backupRunsEdited(ss->backup);
    streakChanged(ss);
    return ret;
}

void streakRunFinished(Subspace* ss, _In_opt_ strref category)
{
    string counts    = 0;
    Streaks* feature = fregGet(Streaks, ss->freg);
    streakCategory(&counts, ss);
    if (feature && strEqi(category, counts))
        publisherRunFinished(feature->publisher);
    strDestroy(&counts);
}
