#include "rundb.h"
#include <cx/string.h>
#include <cx/time.h>
#include "backup/backup.h"
#include "db/database.h"
#include "run/combatdb.h"
#include "run/streak.h"
#include "util/uniqueid.h"

bool rundbSetAbandoned(Subspace* ss, int64 runid)
{
    bool ret     = false;
    DbStmt* stmt = dbstmtCreate(ss->db, _S"UPDATE runs SET result=3 WHERE runid=? AND result=0");
    if (!stmt)
        return false;

    dbstmtBind(stmt, 1, stvar(int64, runid));
    if (dbstmtExec(stmt))
        ret = true;
    objRelease(&stmt);
    streakChanged(ss);

    return ret;
}

bool rundbHasCombat(Subspace* ss, int64 runid)
{
    bool ret     = false;
    DbStmt* stmt = dbPrepare(ss->db,
                             _S"SELECT 1 FROM combatlog WHERE runid=?1 UNION ALL "
                             "SELECT 1 FROM combatlog_current WHERE runid=?1 LIMIT 1");
    if (stmt) {
        dbstmtBind(stmt, 1, stvar(int64, runid));
        ret = dbstmtExec(stmt) && saSize(stmt->row) == 1;
        objRelease(&stmt);
    }
    return ret;
}

static void getUid(string* out, Subspace* ss, int64 runid)
{
    DbStmt* stmt = dbstmtCreate(ss->db, _S"SELECT uid FROM runs WHERE runid = ?");
    if (!stmt)
        return;
    dbstmtBind(stmt, 1, stvar(int64, runid));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 1)
        stConvert(string, out, stvar, stmt->row.a[0]);
    objRelease(&stmt);
}

static bool clearTable(Database* db, strref table, int64 runid)
{
    bool ret   = false;
    string sql = 0;
    strNConcat(&sql, _S"DELETE FROM ", table, _S" WHERE runid=?");
    DbStmt* stmt = dbstmtCreate(db, sql);
    strDestroy(&sql);

    if (!stmt)
        return false;

    dbstmtBind(stmt, 1, stvar(int64, runid));
    if (dbstmtExec(stmt))
        ret = true;
    objRelease(&stmt);

    return ret;
}

static bool removeRun(Subspace* ss, int64 runid)
{
    bool ret     = false;
    DbStmt* stmt = dbstmtCreate(ss->db, _S"BEGIN");
    if (!stmt || !dbstmtExec(stmt))
        goto out;
    objRelease(&stmt);

    ret = clearTable(ss->db, _S"beacons", runid) && clearTable(ss->db, _S"combatlog", runid) &&
        clearTable(ss->db, _S"combatlog_current", runid) && clearTable(ss->db, _S"kc_runs", runid) &&
        clearTable(ss->db, _S"log", runid) && clearTable(ss->db, _S"saves", runid) &&
        clearTable(ss->db, _S"sectors", runid) && clearTable(ss->db, _S"runs", runid);

    stmt = dbstmtCreate(ss->db, ret ? _S"COMMIT" : _S"ROLLBACK");
    if (!stmt || !dbstmtExec(stmt))
        ret = false;

out:
    objRelease(&stmt);
    return ret;
}

bool rundbRemove(Subspace* ss, int64 runid)
{
    bool ret = false;
    withMutex (&ss->db->transaction) {
        ret = removeRun(ss, runid);
    }
    if (ret)
        streakChanged(ss);
    return ret;
}

bool rundbDelete(Subspace* ss, int64 runid)
{
    string uid = 0;
    getUid(&uid, ss, runid);
    bool ret = rundbRemove(ss, runid);
    if (ret)
        backupRunDeleted(ss->backup, uid);
    strDestroy(&uid);
    return ret;
}

// The time of a file and those in the log aren't quite the same
#define SAVE_SLACK timeS(2)

bool rundbFindSaved(Subspace* ss, _Out_ SavedRun* out, RunInfo* run, int beacons, int64 savetime)
{
    bool ret = false;
    memset(out, 0, sizeof(SavedRun));
    if (savetime <= 0)
        return false;

    // Copies have the same entries as the run they are from, so several can fit equally well. Those that
    // came to the beacon last are the closest. A run that can be continued is better than one that can't.
    DbStmt* stmt = dbstmtCreate(
        ss->db,
        _S"SELECT runid, result = 0 AND end = 0 AND next IS NULL AS active FROM ("
        "SELECT r.runid, r.result, r.end, r.uid, min(l.time) AS arrival, "
        "(SELECT min(n.time) FROM log n WHERE n.runid = r.runid AND n.savepoint >= ?7) AS next "
        "FROM runs r JOIN log l ON l.runid = r.runid AND l.savepoint >= ?6 AND l.savepoint < ?7 "
        "WHERE r.seed = ?1 AND r.shiptype = ?2 AND r.shipname = ?3 AND r.difficulty = ?4 "
        "AND r.stableid = ?5 GROUP BY r.runid) "
        "WHERE arrival <= ?8 + ?9 AND ifnull(next, iif(end > 0, end, ?8)) >= ?8 - ?9 "
        "ORDER BY arrival DESC, active DESC, uid DESC LIMIT 1");
    if (!stmt)
        return false;

    withReadLock (&run->lock) {
        dbstmtBind(stmt, 1, stvar(int32, run->seed));
        dbstmtBind(stmt, 2, stvar(string, run->shipType));
        dbstmtBind(stmt, 3, stvar(string, run->shipName));
        dbstmtBind(stmt, 4, stvar(int32, run->difficulty));
        dbstmtBind(stmt, 5, stvar(int64, run->stableid));
    }
    dbstmtBind(stmt, 6, stvar(int64, SPOINT(beacons, 0)));
    dbstmtBind(stmt, 7, stvar(int64, SPOINT(beacons + 1, 0)));
    dbstmtBind(stmt, 8, stvar(int64, savetime));
    dbstmtBind(stmt, 9, stvar(int64, SAVE_SLACK));
    if (dbstmtExec(stmt) && saSize(stmt->row) == 2) {
        int64 active = 0;
        stConvert(int64, &out->runid, stvar, stmt->row.a[0]);
        stConvert(int64, &active, stvar, stmt->row.a[1]);
        out->active = active != 0;
        out->before = savetime + SAVE_SLACK;
        ret         = true;
    }
    objRelease(&stmt);
    if (!ret)
        return false;

    // where the fleet is, several beacons have the same number
    ret  = false;
    stmt = dbstmtCreate(ss->db,
                        _S"SELECT max(savepoint) FROM log WHERE runid = ? AND savepoint < ? AND time <= ?");
    if (stmt) {
        dbstmtBind(stmt, 1, stvar(int64, out->runid));
        dbstmtBind(stmt, 2, stvar(int64, SPOINT(beacons + 1, 0)));
        dbstmtBind(stmt, 3, stvar(int64, out->before));
        ret = dbstmtExec(stmt) && saSize(stmt->row) == 1 && stvarIs(&stmt->row.a[0], int64);
        if (ret)
            stConvert(int64, &out->savepoint, stvar, stmt->row.a[0]);
        objRelease(&stmt);
    }
    return ret;
}

// ?1 is the new run, ?2 the one it's from, ?3 the last savepoint, and ?4 the time
static bool copyRows(Subspace* ss, strref sql, int64 to, const SavedRun* from)
{
    DbStmt* stmt = dbstmtCreate(ss->db, sql);
    if (!stmt)
        return false;

    dbstmtBind(stmt, 1, stvar(int64, to));
    dbstmtBind(stmt, 2, stvar(int64, from->runid));
    dbstmtBind(stmt, 3, stvar(int64, from->savepoint));
    dbstmtBind(stmt, 4, stvar(int64, from->before));
    bool ret = dbstmtExec(stmt);
    objRelease(&stmt);
    return ret;
}

static int64 copyRun(Subspace* ss, const SavedRun* from, int beacons)
{
    int64 ret  = -1;
    string uid = 0, origin = 0;

    uniqueidNew(&uid, UNIQUEID_Run);
    uniqueidInstall(&origin, ss);

    // FTL has the statistics, and sends them once the game is loaded
    DbStmt* stmt = dbstmtCreate(
        ss->db,
        _S"INSERT INTO runs (seed, shiptype, shipname, difficulty, start, savepoint, beacons_explored, "
        "stableid, ae, ftlver, uid, origin, fromuid, frompoint, category, category_time, notes, notes_time) "
        "SELECT seed, shiptype, shipname, difficulty, start, ?2, ?3, stableid, ae, ftlver, ?4, ?5, uid, ?2, "
        "category, category_time, notes, notes_time FROM runs WHERE runid = ?1");
    if (stmt) {
        dbstmtBind(stmt, 1, stvar(int64, from->runid));
        dbstmtBind(stmt, 2, stvar(int64, from->savepoint));
        dbstmtBind(stmt, 3, stvar(int32, beacons));
        dbstmtBind(stmt, 4, stvar(string, uid));
        dbstmtBind(stmt, 5, stvar(string, origin));
        if (dbstmtExec(stmt))
            ret = dbLastId(ss->db);
        objRelease(&stmt);
    }

    strDestroy(&uid);
    strDestroy(&origin);
    return ret;
}

static int64 copyAll(Subspace* ss, const SavedRun* from, int beacons)
{
    int64 to     = -1;
    bool ok      = false;
    DbStmt* stmt = dbstmtCreate(ss->db, _S"BEGIN");
    if (!stmt || !dbstmtExec(stmt))
        goto out;
    objRelease(&stmt);

    to = copyRun(ss, from, beacons);
    ok = to >= 0 &&
        // Entries of the same time are in the order of their rows. The end of the run is left out.
        copyRows(ss,
                 _S"INSERT INTO log SELECT ?1, savepoint, sectorpoint, time, gametime, id, param1, param2, "
                 "param3, param4 FROM log WHERE runid = ?2 AND (savepoint < ?3 OR (savepoint = ?3 AND "
                 "time <= ?4)) AND id NOT IN ('Victory', 'Defeat', 'Abandon') ORDER BY rowid",
                 to,
                 from) &&
        copyRows(ss,
                 _S"INSERT INTO beacons (runid, savepoint, sectorpoint, visit, x, y, time, initial_event, "
                 "other_ship) SELECT ?1, savepoint, sectorpoint, visit, x, y, time, initial_event, "
                 "other_ship FROM beacons WHERE runid = ?2 AND savepoint <= ?3",
                 to,
                 from) &&
        copyRows(ss,
                 _S"INSERT INTO sectors (runid, sectorpoint, time, type, seed) "
                 "SELECT ?1, sectorpoint, time, type, seed FROM sectors WHERE runid = ?2 AND "
                 "sectorpoint <= (SELECT max(sectorpoint) FROM log WHERE runid = ?1)",
                 to,
                 from) &&
        combatdbCopy(ss, to, from->runid, from->savepoint, from->before) &&
        // as RunInfo_processScrap and RunInfo_processHullDamage count them
        copyRows(ss,
                 _S"UPDATE runs SET sectorpoint = (SELECT max(sectorpoint) FROM log WHERE runid = ?1), "
                 "scrap_actual = (SELECT ifnull(sum(param2), 0) FROM log WHERE runid = ?1 AND id = 'Scrap' "
                 "AND param1 = 'Event' AND param2 > 0), "
                 "damage_taken = (SELECT ifnull(sum(param2), 0) FROM log WHERE runid = ?1 AND "
                 "id = 'HullDamage' AND param2 > 0) WHERE runid = ?1",
                 to,
                 from);

    stmt = dbstmtCreate(ss->db, ok ? _S"COMMIT" : _S"ROLLBACK");
    if (!stmt || !dbstmtExec(stmt))
        ok = false;

out:
    objRelease(&stmt);
    if (!ok)
        logFmt(Error, _S"Could not copy run ${int}", stvar(int64, from->runid));
    return ok ? to : -1;
}

int64 rundbCopy(Subspace* ss, const SavedRun* from, int beacons)
{
    int64 ret = -1;
    withMutex (&ss->db->transaction) {
        ret = copyAll(ss, from, beacons);
    }
    return ret;
}
