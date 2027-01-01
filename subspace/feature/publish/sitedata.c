#include "sitedata.h"
#include "pngsave.h"

#include <cx/format.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/serialize/jsonout.h>
#include <cx/time.h>

#include "db/database.h"
#include "gamedata/blueprint.h"
#include "gamedata/gamedata.h"
#include "run/hulltracker.h"
#include "run/logent.h"
#include "run/runinfo.h"
#include "run/scraptracker.h"
#include "control/controlserver.h"
#include "run/streak.h"
#include "run/summarytracker.h"
#include "ui/image/gameimage.h"

// A longer time without anything in the log is a break
#define BREAK timeS(600)

typedef struct SiteData {
    Subspace* ss;
    GameData* data;
    string dir;
    hashtable seen;    // what the names were already given of, as type and name
    string names;      // that part of the file
    string sectors;    // the names of sector types
} SiteData;

// One of the ship's systems
typedef struct SiteSystem {
    string name;
    int64 sectorpoint;   // where it came aboard, 0 if the ship started with it
    bool bought;
    int32 from;          // level before the first upgrade, 0 if there was none
    int32 level;         // at the end, 0 if not known
} SiteSystem;

// What is found out by going through the log of a run
typedef struct RunScan {
    SummaryTracker* summary;
    ScrapTracker* scrap;
    HullTracker* hull;
    hashtable beacons;    // how many were explored, by sector
    SiteSystem* systems;
    int32 nsystems;
    int64 savepoint;      // the last one that was counted
    int64 last;           // time of the last entry
    int64 played;
    bool any;
    bool haveitems;       // what the log has of it; older ones don't have all
    bool havesystems;
    string reason;        // of a defeat
} RunScan;

/* ---------- JSON ---------- */

static void comma(string* out)
{
    if (!strEmpty(*out) && !strEndsWith(*out, _S"{") && !strEndsWith(*out, _S"[") && !strEndsWith(*out, _S":"))
        strAppend(out, _S",");
}

static void addString(string* out, strref val)
{
    comma(out);
    strAppend(out, _S"\"");
    jsonStrEscape(out, val, 0);
    strAppend(out, _S"\"");
}

static void addInt(string* out, int64 val)
{
    string num = 0;
    strFromInt64(&num, val, 10);
    comma(out);
    strAppend(out, num);
    strDestroy(&num);
}

static void addKey(string* out, strref key)
{
    addString(out, key);
    strAppend(out, _S":");
}

static void addStringAt(string* out, strref key, strref val)
{
    addKey(out, key);
    addString(out, val);
}

static void addIntAt(string* out, strref key, int64 val)
{
    addKey(out, key);
    addInt(out, val);
}

// Most are 0, and left out
static void addIntIf(string* out, strref key, int64 val)
{
    if (val != 0)
        addIntAt(out, key, val);
}

static void addDay(string* out, int64 time)
{
    TimeParts tp = { 0 };
    string day   = 0;
    timeDecompose(&tp, toLocalTime(time));
    strFormat(&day,
              _S"${int}-${0int(2)}-${0int(2)}",
              stvar(int32, tp.year),
              stvar(int32, tp.month),
              stvar(int32, tp.day));
    addString(out, day);
    strDestroy(&day);
}

/* ---------- Names and pictures ---------- */

// Names from a game with mods can have anything in them, and this one becomes the name of a file
static bool safeName(strref name)
{
    striter it;
    striBorrow(&it, name);
    bool ret = !strEmpty(name);
    while (it.len > 0) {
        for (uint32 i = 0; i < it.len; i++) {
            uint8 c = it.bytes[i];
            ret &= (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
        }
        striNext(&it);
    }
    return ret;
}

static bool savePicture(SiteData* sd, strref type, strref name)
{
    string file = 0, path = 0, lower = 0;
    bool ret    = false;
    if (safeName(name)) {
        strDup(&lower, type);
        strLower(&lower);
        strNConcat(&file, lower, _S"-", name, _S".png");
        pathJoin(&path, sd->dir, SITEDATA_PICTURES);
        pathJoin(&path, path, file);
        ret = fsExist(path);
        if (!ret) {
            strDup(&lower, name);
            if (strEq(type, _S"System"))
                strLower(&lower);   // the log has it capitalized
            Image* img = gameImageLoad(sd->data, type, lower);
            ret        = img && pngSave(img, path);
            objRelease(&img);
        }
    }
    strDestroy(&file);
    strDestroy(&path);
    strDestroy(&lower);
    return ret;
}

// Makes sure that the site knows what something is called, and has its picture
static void needName(SiteData* sd, strref type, strref name)
{
    string key = 0;
    strNConcat(&key, type, _S"/", name);
    if (!strEmpty(name) && !htFind(sd->seen, string, key, none, NULL)) {
        htInsert(&sd->seen, string, key, none, NULL);
        Blueprint* bp = gamedataGetBlueprint(sd->data, type, name);
        addKey(&sd->names, key);
        strAppend(&sd->names, _S"{");
        // ships have none that is of use here
        strref title = bp ? gamedataGetTextD(sd->data, bp->titleid, bp->title) : NULL;
        strref brief = bp ? gamedataGetTextD(sd->data, bp->shortid, bp->shorttitle) : NULL;
        addStringAt(&sd->names, _S"t", !strEmpty(title) ? title : name);
        if (!strEmpty(brief) && !strEq(brief, title))
            addStringAt(&sd->names, _S"s", brief);
        if (bp && bp->cost > 0)
            addIntAt(&sd->names, _S"c", bp->cost);
        if (savePicture(sd, type, name))
            addIntAt(&sd->names, _S"p", 1);
        strAppend(&sd->names, _S"}");
        objRelease(&bp);
    }
    strDestroy(&key);
}

static void needSector(SiteData* sd, strref type)
{
    string key = 0;
    strConcat(&key, _S"sectorname_", type);
    if (!strEmpty(type) && !htFind(sd->seen, string, key, none, NULL)) {
        htInsert(&sd->seen, string, key, none, NULL);
        addStringAt(&sd->sectors, type, gamedataGetTextD(sd->data, key, type));
    }
    strDestroy(&key);
}

/* ---------- Going through a log ---------- */

static SiteSystem* findSystem(RunScan* rs, strref name, bool add)
{
    for (int32 i = 0; i < rs->nsystems; i++) {
        if (strEq(rs->systems[i].name, name))
            return &rs->systems[i];
    }
    if (!add)
        return NULL;
    xaResize(&rs->systems, sizeof(SiteSystem) * (rs->nsystems + 1));
    SiteSystem* ret = &rs->systems[rs->nsystems++];
    *ret            = (SiteSystem){ 0 };
    strDup(&ret->name, name);
    return ret;
}

static void scanSystems(RunScan* rs, LogEnt* ent)
{
    strref name = cfieldString(ent->params, _S"name");
    if (ent->spec == &Log_SystemAdd) {
        strref source   = cfieldString(ent->params, _S"source");
        SiteSystem* sys = findSystem(rs, name, true);
        rs->havesystems = true;
        if (!strEq(source, _S"Starting")) {
            sys->sectorpoint = ent->sectorpoint;
            sys->bought      = strEq(source, _S"Store");
        }
    } else if (ent->spec == &Log_Upgrade) {
        SiteSystem* sys = findSystem(rs, name, true);
        if (sys->from == 0)
            sys->from = cfieldValD(int32, ent->params, _S"from", 0);
        sys->level = max(sys->level, cfieldValD(int32, ent->params, _S"to", 0));
    } else if (ent->spec == &Log_SystemRemove) {
        SiteSystem* sys = findSystem(rs, name, false);
        if (sys) {
            strDestroy(&sys->name);
            *sys = rs->systems[--rs->nsystems];
        }
    }
}

static void scanEntry(RunScan* rs, LogEnt* ent)
{
    summarytrackerLogNotify(rs->summary, ent, true);
    scraptrackerLogNotify(rs->scrap, ent, true);
    hulltrackerLogNotify(rs->hull, ent, true);
    scanSystems(rs, ent);

    if (ent->spec == &Log_InvAdd)
        rs->haveitems = true;
    else if (ent->spec == &Log_Defeat)
        strDup(&rs->reason, cfieldString(ent->params, _S"reason"));

    // one that has an extra number was explored before, or taken by the fleet
    if (ent->savepoint != rs->savepoint && SPOINT_EXTRA(ent->savepoint) == 0) {
        int32 count = 0;
        htFind(rs->beacons, int64, ent->sectorpoint, int32, &count);
        htInsert(&rs->beacons, int64, ent->sectorpoint, int32, count + 1);
        rs->savepoint = ent->savepoint;
    }

    if (rs->any && ent->time > rs->last && ent->time - rs->last < BREAK)
        rs->played += ent->time - rs->last;
    rs->last = ent->time;
    rs->any  = true;
}

static bool scanRun(RunScan* rs, Subspace* ss, int64 runid)
{
    *rs         = (RunScan){ .savepoint = -1 };
    rs->summary = summarytrackerCreateDetached(ss);
    rs->scrap   = scraptrackerCreateDetached(ss);
    rs->hull    = hulltrackerCreateDetached(ss);
    htInit(&rs->beacons, int64, int32, 16);

    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT savepoint, sectorpoint, time, gametime, id, param1, param2, param3, param4 "
                               "FROM log WHERE runid = ? ORDER BY savepoint, time, rowid");
    if (!stmt)
        return false;
    dbstmtBind(stmt, 1, stvar(int64, runid));
    bool ret;
    string id = 0;
    while ((ret = dbstmtExec(stmt)) && saSize(stmt->row) == 9) {
        int64 savepoint = 0, sectorpoint = 0, time = 0;
        float64 gametime = 0;
        stConvert(int64, &savepoint, stvar, stmt->row.a[0]);
        stConvert(int64, &sectorpoint, stvar, stmt->row.a[1]);
        stConvert(int64, &time, stvar, stmt->row.a[2]);
        stConvert(float64, &gametime, stvar, stmt->row.a[3]);
        stConvert(string, &id, stvar, stmt->row.a[4]);

        stvar params[LOG_MAX_PARAMS] = { 0 };   // the row keeps what is in them
        for (int i = 0; i < 4; i++) params[i] = stmt->row.a[5 + i];
        LogEnt* ent = logentCreate(sectorpoint, savepoint, time, gametime, id, params);
        if (ent)
            scanEntry(rs, ent);
        objRelease(&ent);
    }
    strDestroy(&id);
    objRelease(&stmt);
    return ret;
}

static void scanDestroy(RunScan* rs)
{
    objRelease(&rs->summary);
    objRelease(&rs->scrap);
    objRelease(&rs->hull);
    htDestroy(&rs->beacons);
    for (int32 i = 0; i < rs->nsystems; i++) strDestroy(&rs->systems[i].name);
    xaDestroy(&rs->systems);
    strDestroy(&rs->reason);
}

/* ---------- The record of a run ---------- */

// The place of a sector in the list, from 1
static int32 sectorAt(SummaryTracker* sum, int64 sectorpoint)
{
    for (int32 i = 0; i < saSize(sum->sectors); i++) {
        if (sum->sectors.a[i]->sectorpoint == sectorpoint)
            return i + 1;
    }
    return 0;
}

// A log that starts in the middle of a sector doesn't say what type it is
static void findSectorType(string* out, Subspace* ss, int64 runid, SummarySector* sec)
{
    strDup(out, sec->type);
    DbStmt* stmt = strEmpty(sec->type) ?
        dbPrepare(ss->db, _S"SELECT type FROM sectors WHERE runid = ? AND sectorpoint = ?") :
        NULL;
    if (stmt) {
        dbstmtBind(stmt, 1, stvar(int64, runid));
        dbstmtBind(stmt, 2, stvar(int64, sec->sectorpoint));
        if (dbstmtExec(stmt) && saSize(stmt->row) == 1)
            stConvert(string, out, stvar, stmt->row.a[0]);
        objRelease(&stmt);
    }
}

static void addSector(SiteData* sd, string* out, RunScan* rs, SummarySector* sec, strref type)
{
    SummaryTotals* tot = &sec->totals;
    ScrapTotals scrap  = { 0 };
    HullTotals hull    = { 0 };
    int32 beacons      = 0;
    scraptrackerGetSector(rs->scrap, sec->sectorpoint, &scrap);
    hulltrackerGetSector(rs->hull, sec->sectorpoint, &hull);
    htFind(rs->beacons, int64, sec->sectorpoint, int32, &beacons);
    needSector(sd, type);

    comma(out);
    strAppend(out, _S"{");
    addIntAt(out, _S"n", SPOINT_NUM(sec->sectorpoint));
    if (SPOINT_EXTRA(sec->sectorpoint) != 0)
        addIntAt(out, _S"x", SPOINT_EXTRA(sec->sectorpoint));
    addStringAt(out, _S"t", type);
    addIntAt(out, _S"b", beacons);
    addIntIf(out, _S"scrap", scrap.rewards);
    addIntIf(out, _S"lost", scrap.eventloss);
    addIntIf(out, _S"spent", tot->scrapspent);
    addIntIf(out, _S"sold", scrap.storesold);
    addIntIf(out, _S"free", scrap.dropvalue);
    addIntIf(out, _S"stores", tot->stores);
    addIntIf(out, _S"dmg", hull.damage);
    addIntIf(out, _S"repair", hull.repair);
    if (tot->havehull)
        addIntAt(out, _S"hull", tot->hull);
    if (tot->haveresources) {
        SummaryResource* res[] = { &tot->fuel, &tot->missiles, &tot->drones };
        addKey(out, _S"res");   // gained, used, and left of each
        strAppend(out, _S"[");
        for (int i = 0; i < 3; i++) {
            addInt(out, res[i]->gained);
            addInt(out, res[i]->used);
            addInt(out, res[i]->end);
        }
        strAppend(out, _S"]");
    }
    strAppend(out, _S"}");
}

static void addDamage(string* out, RunScan* rs)
{
    HullTotals hull = { 0 };
    hulltrackerGetTotal(rs->hull, &hull);
    addKey(out, _S"hits");
    strAppend(out, _S"{");
    addIntIf(out, _S"projectile", hull.projectile);
    addIntIf(out, _S"missile", hull.missile);
    addIntIf(out, _S"beam", hull.beam);
    addIntIf(out, _S"asteroid", hull.asteroid);
    addIntIf(out, _S"asb", hull.asb);
    addIntIf(out, _S"flare", hull.solarflare);
    addIntIf(out, _S"system", hull.systemdestroyed);
    addIntIf(out, _S"event", hull.event);
    addIntIf(out, _S"other", hull.other);
    strAppend(out, _S"}");
}

// What came aboard, each as [type, name, sector, where it's from, what became of it, and in which sector]
static void addLine(SiteData* sd, string* out, RunScan* rs, SummaryLine* line, int32 sector)
{
    static const strref fates[] = { [SUMFATE_None] = _S"",         [SUMFATE_Installed] = _S"used",
                                    [SUMFATE_Cargo] = _S"cargo",   [SUMFATE_Sold] = _S"sold",
                                    [SUMFATE_Lost] = _S"lost",     [SUMFATE_Died] = _S"died",
                                    [SUMFATE_Dismissed] = _S"left" };
    bool crew   = line->kind == SUMMARY_Crew;
    strref type = crew ? _S"Crew" : line->type;
    strref name = crew ? line->type : line->name;
    if (strEmpty(name))
        return;
    needName(sd, type, name);

    comma(out);
    strAppend(out, _S"[");
    addString(out, type);
    addString(out, name);
    addInt(out, sector);
    addString(out, sector == 0 ? _S"start" : line->bought ? _S"bought" : _S"found");
    addString(out, fates[line->fate]);
    addInt(out, line->fate >= SUMFATE_Sold ? sectorAt(rs->summary, line->fatesector) : 0);
    strAppend(out, _S"]");
}

static void addLines(SiteData* sd, string* out, RunScan* rs)
{
    SummaryTracker* sum = rs->summary;
    addKey(out, _S"things");
    strAppend(out, _S"[");
    foreach (sarray, idx, SummaryLine*, line, sum->start) {
        addLine(sd, out, rs, line, 0);
    }
    for (int32 i = 0; i < saSize(sum->sectors); i++) {
        foreach (sarray, idx, SummaryLine*, line, sum->sectors.a[i]->lines) {
            if (line->kind == SUMMARY_Item || line->kind == SUMMARY_Crew)
                addLine(sd, out, rs, line, i + 1);
        }
    }
    strAppend(out, _S"]");
}

// Each as [name, sector, where it's from, level before the first upgrade, and at the end], levels 0 if not known
static void addSystems(SiteData* sd, string* out, RunScan* rs)
{
    addKey(out, _S"systems");
    strAppend(out, _S"[");
    for (int32 i = 0; i < rs->nsystems; i++) {
        SiteSystem* sys = &rs->systems[i];
        needName(sd, _S"System", sys->name);
        comma(out);
        strAppend(out, _S"[");
        addString(out, sys->name);
        addInt(out, sys->sectorpoint ? sectorAt(rs->summary, sys->sectorpoint) : 0);
        addString(out, sys->sectorpoint == 0 ? _S"start" : sys->bought ? _S"bought" : _S"found");
        addInt(out, sys->from);
        addInt(out, sys->level);
        strAppend(out, _S"]");
    }
    strAppend(out, _S"]");
}

// What only the spreadsheet had
static void addSheet(SiteData* sd, string* out, int64 runid)
{
    DbStmt* stmt = dbPrepare(sd->ss->db, _S"SELECT item_value, weapons FROM kc_runs WHERE runid = ?");
    if (!stmt)
        return;
    dbstmtBind(stmt, 1, stvar(int64, runid));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 2) {
        int32 value    = 0;
        string weapons = 0;
        if (!stvarIs(&stmt->row.a[0], none) && stConvert(int32, &value, stvar, stmt->row.a[0])) {
            addIntAt(out, _S"free", value);
        }
        if (!stvarIs(&stmt->row.a[1], none) && stConvert(string, &weapons, stvar, stmt->row.a[1]) &&
            !strEmpty(weapons)) {
            sa_string list;
            saInit(&list, string, 4);
            strSplit(&list, weapons, _S",", false);
            addKey(out, _S"noted");
            strAppend(out, _S"[");
            foreach (sarray, idx, string, name, list) {
                needName(sd, _S"Weapon", name);
                addString(out, name);
            }
            strAppend(out, _S"]");
            saDestroy(&list);
        }
        strDestroy(&weapons);
    }
    objRelease(&stmt);
}

// What the table of runs has, without all that a run needs to be shown
static RunInfo* loadRun(Subspace* ss, int64 runid)
{
    RunInfo* ret = NULL;
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT shiptype, shipname, start, result, difficulty, scrap_collected, beacons_explored, "
                               "ships_defeated, damage_taken, ftlver, notes FROM runs WHERE runid = ?");
    if (!stmt)
        return NULL;
    dbstmtBind(stmt, 1, stvar(int64, runid));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 11) {
        int32 result = 0;
        stvar* row   = stmt->row.a;
        ret          = runinfoCreate(ss);
        ret->runid   = runid;
        stConvert(string, &ret->shipType, stvar, row[0]);
        stConvert(string, &ret->shipName, stvar, row[1]);
        stConvert(int64, &ret->startTime, stvar, row[2]);
        stConvert(int32, &result, stvar, row[3]);
        stConvert(int32, &ret->difficulty, stvar, row[4]);
        stConvert(int32, &ret->scrapCollected, stvar, row[5]);
        stConvert(int32, &ret->beaconsExplored, stvar, row[6]);
        stConvert(int32, &ret->shipsDefeated, stvar, row[7]);
        stConvert(int32, &ret->damageTaken, stvar, row[8]);
        stConvert(string, &ret->ftlVersion, stvar, row[9]);
        stConvert(string, &ret->notes, stvar, row[10]);
        ret->result = (RunResult)clamp(result, RUN_Active, RUN_Abandoned);
    }
    objRelease(&stmt);
    return ret;
}

// @param resets The times of them
// @param next The first one that is later than the run before, which is moved on
static bool addRun(SiteData* sd, string* out, int64 runid, sa_int64 resets, int32* next)
{
    static const strref results[] = {
        [RUN_Active] = _S"", [RUN_Victory] = _S"won", [RUN_Defeat] = _S"lost", [RUN_Abandoned] = _S"abandoned"
    };
    RunScan rs     = { 0 };
    string rec     = 0;
    string type    = 0;
    RunInfo* run   = loadRun(sd->ss, runid);
    bool ret       = run && scanRun(&rs, sd->ss, runid);
    if (!ret)
        goto out;

    needName(sd, _S"Ship", run->shipType);
    strDup(&rec, _S"{");
    addStringAt(&rec, _S"ship", run->shipType);
    addStringAt(&rec, _S"name", run->shipName);
    addKey(&rec, _S"day");
    addDay(&rec, run->startTime);
    addStringAt(&rec, _S"end", results[run->result]);
    addIntAt(&rec, _S"diff", run->difficulty);
    addIntAt(&rec, _S"scrap", run->scrapCollected);
    addIntAt(&rec, _S"beacons", run->beaconsExplored);
    addIntAt(&rec, _S"ships", run->shipsDefeated);
    addIntIf(&rec, _S"dmg", run->damageTaken);
    // a run that had started before a reset doesn't count after it
    if (*next < saSize(resets) && run->startTime > resets.a[*next])
        addIntAt(&rec, _S"reset", 1);
    while (*next < saSize(resets) && run->startTime > resets.a[*next]) ++*next;
    if (!strEmpty(run->ftlVersion))
        addStringAt(&rec, _S"ver", run->ftlVersion);
    if (!strEmpty(run->notes))
        addStringAt(&rec, _S"notes", run->notes);
    if (!strEmpty(rs.reason))
        addStringAt(&rec, _S"why", rs.reason);
    addSheet(sd, &rec, runid);

    if (rs.any) {
        SummaryTracker* sum = rs.summary;
        bool stores         = false;
        foreach (sarray, idx, SummarySector*, sec, sum->sectors) {
            stores |= sec->totals.havestores;
        }

        addIntAt(&rec, _S"min", (rs.played + timeS(60) / 2) / timeS(60));
        addDamage(&rec, &rs);
        addKey(&rec, _S"sectors");
        strAppend(&rec, _S"[");
        foreach (sarray, idx, SummarySector*, sec, sum->sectors) {
            findSectorType(&type, sd->ss, runid, sec);
            addSector(sd, &rec, &rs, sec, type);
        }
        strAppend(&rec, _S"]");
        if (rs.haveitems)
            addLines(sd, &rec, &rs);
        if (rs.havesystems) {
            addSystems(sd, &rec, &rs);
            // the value of items is in the log since then too
            ScrapTotals tot = { 0 };
            scraptrackerGetTotal(rs.scrap, &tot);
            addIntAt(&rec, _S"value", tot.dropvalue);
        }
        if (stores)
            addIntAt(&rec, _S"shops", 1);   // that they are in the log
    }
    strAppend(&rec, _S"}");
    comma(out);
    strNConcat(out, *out, _S"\n", rec);

out:
    scanDestroy(&rs);
    strDestroy(&rec);
    strDestroy(&type);
    objRelease(&run);
    return ret;
}

/* ---------- The whole file ---------- */

static void addStreak(string* out, Subspace* ss)
{
    StreakCount count;
    StreakRun run;
    int64 runid;
    streakGet(&count, &run, &runid, ss);
    strAppend(out, _S",\n\"streak\":{");
    addIntAt(out, _S"current", count.current);
    addIntAt(out, _S"longest", count.longest);
    addIntAt(out, _S"cycle", count.cycle);
    addKey(out, _S"won");
    strAppend(out, _S"[");
    for (int32 i = 0; i < STREAK_SHIPS; i++) {
        if (count.won[i])
            addString(out, (strref)streakShips[i].id);
    }
    strAppend(out, _S"]}");
}

static void addShips(SiteData* sd, string* out)
{
    strAppend(out, _S",\n\"ships\":[");
    for (int32 i = 0; i < STREAK_SHIPS; i++) {
        needName(sd, _S"Ship", (strref)streakShips[i].id);
        comma(out);
        strAppend(out, _S"[");
        addString(out, (strref)streakShips[i].id);
        addString(out, (strref)streakShips[i].label);
        strAppend(out, _S"]");
    }
    strAppend(out, _S"]");
}

static bool writeFile(strref path, strref text)
{
    string temp    = 0;
    size_t written = 0;
    bool ret       = false;
    strConcat(&temp, path, _S".new");
    FSFile* file = fsOpen(temp, FS_Overwrite);
    if (file) {
        ret = fsWriteString(file, text, &written) && written == strLen(text);
        ret &= fileClose(&file);
        if (ret)
            fsDelete(path);   // Windows doesn't replace it
        ret = ret && fsRename(temp, path);
        if (!ret)
            fsDelete(temp);
    }
    strDestroy(&temp);
    return ret;
}

int32 siteDataWrite(Subspace* ss, GameData* data, strref dir)
{
    SiteData sd = { .ss = ss, .data = data };
    string out = 0, runs = 0, path = 0;
    sa_int64 ids, resets;
    bool ok      = true;
    int32 next   = 0;
    int64 before = clockTimer();
    strDup(&sd.dir, dir);
    htInit(&sd.seen, string, none, 64);
    streakListRuns(&ids, ss);
    streakListResets(&resets, ss);

    pathJoin(&path, dir, SITEDATA_PICTURES);
    ok = fsIsDir(path) || fsCreateAll(path);

    strFormat(&out, _S"window.FTLSTATS={\"format\":${int},\"made\":", stvar(int32, SITEDATA_VERSION));
    addDay(&out, clockWall());
    addStreak(&out, ss);
    addShips(&sd, &out);

    for (int32 i = 0; ok && i < saSize(ids); i++) ok = addRun(&sd, &runs, ids.a[i], resets, &next);
    if (next < saSize(resets))
        strAppend(&out, _S",\n\"reset\":1");   // there was one after the last run

    strNConcat(&out, out, _S",\n\"sectors\":{", sd.sectors, _S"},\n\"names\":{", sd.names, _S"},\n\"runs\":[", runs, _S"\n]};\n");
    pathJoin(&path, dir, SITEDATA_FILE);
    ok = ok && writeFile(path, out);

    int32 ret = ok ? saSize(ids) : -1;
    if (ok)
        logFmt(Info,
               _S"Wrote the statistics of ${int} runs in ${int} ms",
               stvar(int32, ret),
               stvar(int64, timeToMsec(clockTimer() - before)));
    else
        logFmt(Error, _S"Could not write the statistics to ${string}", stvar(strref, dir));

    saDestroy(&ids);
    saDestroy(&resets);
    htDestroy(&sd.seen);
    strDestroy(&sd.dir);
    strDestroy(&sd.names);
    strDestroy(&sd.sectors);
    strDestroy(&out);
    strDestroy(&runs);
    strDestroy(&path);
    return ret;
}
