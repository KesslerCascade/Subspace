#include "schema.h"
#include <cx/log.h>
#include <sqlite3.h>
#include "kcschema.h"
#include "util/uniqueid.h"

// Not for runs that something else has put there without an id
static bool dbCreateRunIdIndex(sqlite3* db)
{
    return sqlite3_exec(db,
                        "CREATE UNIQUE INDEX runs_uid ON runs (uid) WHERE uid <> ''",
                        NULL,
                        NULL,
                        NULL) == SQLITE_OK;
}

static bool dbCreateRuns(sqlite3* db)
{
    bool ret = true;

    if (sqlite3_exec(db,
                     "CREATE TABLE runs ("
                     "runid INTEGER PRIMARY KEY AUTOINCREMENT,"
                     "seed INTEGER NOT NULL,"
                     "shiptype TEXT NOT NULL,"
                     "shipname TEXT NOT NULL,"
                     "difficulty INTEGER NOT NULL,"
                     "result INTEGER NOT NULL DEFAULT 0,"
                     "start INTEGER NOT NULL DEFAULT 0,"
                     "end INTEGER NOT NULL DEFAULT 0,"
                     "savepoint INTEGER NOT NULL DEFAULT 0,"
                     "sectorpoint INTEGER NOT NULL DEFAULT 256,"
                     "beacons_explored INTEGER NOT NULL DEFAULT 0,"
                     "ships_defeated INTEGER NOT NULL DEFAULT 0,"
                     "scrap_collected INTEGER NOT NULL DEFAULT 0,"
                     "crew_hired INTEGER NOT NULL DEFAULT 0,"
                     "scrap_actual INTEGER NOT NULL DEFAULT 0,"
                     "damage_taken INTEGER NOT NULL DEFAULT 0,"
                     "rundir TEXT,"
                     "stableid INTEGER NOT NULL DEFAULT 0,"
                     "ae INTEGER NOT NULL DEFAULT -1,"
                     "ftlver TEXT NOT NULL DEFAULT '',"
                     // the same on every computer that has this run
                     "uid TEXT NOT NULL DEFAULT '',"
                     // the installation that it was started with, if known
                     "origin TEXT NOT NULL DEFAULT '',"
                     // if it continues from an older save of another run, which one, and the savepoint
                     "fromuid TEXT NOT NULL DEFAULT '',"
                     "frompoint INTEGER NOT NULL DEFAULT 0,"
                     // what the user says about it, and when each was last changed
                     "category TEXT NOT NULL DEFAULT '',"
                     "category_time INTEGER NOT NULL DEFAULT 0,"
                     "notes TEXT NOT NULL DEFAULT '',"
                     "notes_time INTEGER NOT NULL DEFAULT 0,"
                     // how many entries of its combat log the user has deleted
                     "combat_removed INTEGER NOT NULL DEFAULT 0"
                     ")",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX runs_shiptype ON runs (shiptype)", NULL, NULL, NULL) !=
        SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX runs_seed ON runs (seed)", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX runs_result ON runs (result)", NULL, NULL, NULL) !=
        SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX runs_start ON runs (start)", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    ret &= dbCreateRunIdIndex(db);

    if (!ret)
        logStr(Error, _S"Failed to create runs table");

    return ret;
}

// The categories that the user has made. A run has the name of its own, so that can be one that isn't here.
static bool dbCreateCategories(sqlite3* db)
{
    if (sqlite3_exec(db,
                     "CREATE TABLE categories (name TEXT NOT NULL PRIMARY KEY COLLATE NOCASE) WITHOUT ROWID",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK) {
        logStr(Error, _S"Failed to create categories table");
        return false;
    }
    return true;
}

static bool dbCreateSectors(sqlite3* db)
{
    bool ret = true;

    if (sqlite3_exec(db,
                     "CREATE TABLE sectors ("
                     "runid INTEGER NOT NULL,"
                     "sectorpoint INTEGER NOT NULL,"
                     "time INTEGER NOT NULL,"
                     "type TEXT NOT NULL,"
                     "seed INTEGER NOT NULL,"
                     "PRIMARY KEY (runid, sectorpoint))",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX sectors_runid ON sectors (runid)", NULL, NULL, NULL) !=
        SQLITE_OK)
        ret = false;

    if (!ret)
        logStr(Error, _S"Failed to create sectors table");

    return ret;
}

static bool dbCreateBeacons(sqlite3* db)
{
    bool ret = true;

    if (sqlite3_exec(db,
                     "CREATE TABLE beacons ("
                     "runid INTEGER NOT NULL,"
                     "savepoint INTEGER NOT NULL,"
                     "sectorpoint INTEGER NOT NULL,"
                     "visit INTEGER NOT NULL,"
                     "x INTEGER NOT NULL,"
                     "y INTEGER NOT NULL,"
                     "time INTEGER NOT NULL,"
                     "initial_event TEXT,"
                     "other_ship TEXT,"
                     "PRIMARY KEY (runid, savepoint))",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX beacons_runid ON beacons (runid)", NULL, NULL, NULL) !=
        SQLITE_OK)
        ret = false;

    if (!ret)
        logStr(Error, _S"Failed to create beacons table");

    return ret;
}

static bool dbUpgradeV1Beacons(sqlite3* db)
{
    bool ret = true;

    // the beacons table isn't actually used in V1 at all; so we can simply drop it

    if (sqlite3_exec(db, "DROP TABLE beacons", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    return ret && dbCreateBeacons(db);
}

static bool dbCreateSaves(sqlite3* db)
{
    bool ret = true;

    if (sqlite3_exec(db,
                     "CREATE TABLE saves ("
                     "runid INTEGER NOT NULL,"
                     "savepoint INTEGER NOT NULL,"
                     "time INTEGER NOT NULL,"
                     "filename TEXT NOT NULL,"
                     "PRIMARY KEY (runid, savepoint))",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX saves_runid ON saves (runid)", NULL, NULL, NULL) !=
        SQLITE_OK)
        ret = false;

    if (!ret)
        logStr(Error, _S"Failed to create saves table");

    return ret;
}

static bool dbCreateLog(sqlite3* db)
{
    bool ret = true;

    if (sqlite3_exec(db,
                     "CREATE TABLE log ("
                     "runid INTEGER NOT NULL,"
                     "savepoint INTEGER NOT NULL,"
                     "sectorpoint INTEGER NOT NULL,"
                     "time INTEGER NOT NULL,"
                     "gametime REAL NOT NULL,"
                     "id TEXT NOT NULL,"
                     "param1,"
                     "param2,"
                     "param3,"
                     "param4"
                     ")",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX log_runid ON log (runid)", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db,
                     "CREATE INDEX log_runid_savepoint ON log (runid, savepoint)",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db,
                     "CREATE INDEX log_runid_sectorpoint ON log (runid, sectorpoint)",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "CREATE INDEX log_id ON log (id)", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    if (!ret)
        logStr(Error, _S"Failed to create log table");

    return ret;
}

static bool dbCreateCombatLog(sqlite3* db)
{
    // The entries from the beacon that the ship is at. seq counts the entries of a run. Fights are
    // counted too, from 1; an entry outside of one has 0.
    if (sqlite3_exec(db,
                     "CREATE TABLE combatlog_current ("
                     "runid INTEGER NOT NULL,"
                     "seq INTEGER NOT NULL,"
                     "savepoint INTEGER NOT NULL,"
                     "sectorpoint INTEGER NOT NULL,"
                     "fight INTEGER NOT NULL,"
                     "time INTEGER NOT NULL,"
                     "gametime REAL NOT NULL,"
                     "id TEXT NOT NULL,"
                     "param1,"
                     "param2,"
                     "param3,"
                     "param4,"
                     "param5,"
                     "param6,"
                     "param7,"
                     "param8,"
                     "PRIMARY KEY (runid, seq)"
                     ") WITHOUT ROWID",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK) {
        logStr(Error, _S"Failed to create combatlog_current table");
        return false;
    }

    // The rest, packed; see run/combatdb.h. seq is that of the first entry, and fight the last number.
    // It has a rowid because WITHOUT ROWID needs a lot more space for blobs of this size.
    if (sqlite3_exec(db,
                     "CREATE TABLE combatlog ("
                     "runid INTEGER NOT NULL,"
                     "savepoint INTEGER NOT NULL,"
                     "sectorpoint INTEGER NOT NULL,"
                     "seq INTEGER NOT NULL,"
                     "count INTEGER NOT NULL,"
                     "fight INTEGER NOT NULL,"
                     "time INTEGER NOT NULL,"
                     "size INTEGER NOT NULL,"
                     "data BLOB NOT NULL,"
                     "PRIMARY KEY (runid, seq))",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK) {
        logStr(Error, _S"Failed to create combatlog table");
        return false;
    }

    // with this, no entry can be lost or be there twice, whatever happens while they are packed
    if (sqlite3_exec(db,
                     "CREATE TRIGGER combatlog_packed AFTER INSERT ON combatlog BEGIN "
                     "DELETE FROM combatlog_current WHERE runid = NEW.runid AND "
                     "seq >= NEW.seq AND seq < NEW.seq + NEW.count; END",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK) {
        logStr(Error, _S"Failed to create combatlog_packed trigger");
        return false;
    }

    return true;
}

// Nothing was ever saved in it before version 6, and only while testing before version 8
static bool dbRecreateCombatLog(sqlite3* db)
{
    return sqlite3_exec(db,
                        "DROP TABLE IF EXISTS combatlog; DROP TABLE IF EXISTS combatlog_current",
                        NULL,
                        NULL,
                        NULL) == SQLITE_OK &&
        dbCreateCombatLog(db);
}

bool dbCreateSchema(sqlite3* db)
{
    bool ret = false;

    if (!dbCreateRuns(db) || !dbCreateSectors(db) || !dbCreateBeacons(db) || !dbCreateSaves(db) ||
        !dbCreateLog(db) || !dbCreateCombatLog(db) || !dbCreateCategories(db) || !kcEnsureSchema(db))
        return false;

    if (sqlite3_exec(db, "CREATE TABLE subspace (ver INT)", NULL, NULL, NULL) != SQLITE_OK)
        return false;

    sqlite3_stmt* s;
    if (sqlite3_prepare_v2(db, "INSERT INTO subspace VALUES (?)", -1, &s, NULL) != SQLITE_OK)
        return false;

    sqlite3_bind_int(s, 1, DB_CURRENT_SCHEMA_VER);

    if (sqlite3_step(s) == SQLITE_DONE)
        ret = true;

    sqlite3_finalize(s);

    return ret;
}

static bool dbUpgradeV2RunLog(sqlite3* db)
{
    bool ret = true;

    // schema versions before V2 didn't have the Start runlog entry, but it can be synthesized from
    // the run data
    if (sqlite3_exec(
            db,
            "INSERT INTO log SELECT runid, 256 AS savepoint, 256 as sectorpoint, start AS time, "
            "'Start' AS id, "
            "shiptype AS param1, shipname AS param2, seed AS param3, difficulty AS "
            "param4 FROM runs",
            NULL,
            NULL,
            NULL) != SQLITE_OK)
        ret = false;

    // schema versions before V2 didn't have the Sector runlog entry, but it can be synthesized from
    // the sector data
    if (sqlite3_exec(
            db,
            "INSERT INTO log SELECT l.runid, min(l.savepoint) as savepoint, l.sectorpoint, s.time, "
            "'Sector' AS id, s.type AS param1, s.seed AS param2, NULL as param3, NULL as param4 FROM log l "
            "JOIN sectors s ON (s.runid = l.runid AND s.sectorpoint = l.sectorpoint) "
            "WHERE l.savepoint > 0 "
            "GROUP BY l.runid, l.sectorpoint",
            NULL,
            NULL,
            NULL) != SQLITE_OK)
        ret = false;

    // add gametime column, default it to 0
    if (sqlite3_exec(db, "ALTER TABLE log RENAME TO log_old", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    // renaming the table won't rename the indicies; drop them so that dbCreateLog won't fail
    if (sqlite3_exec(db, "DROP INDEX log_runid", NULL, NULL, NULL) != SQLITE_OK ||
        sqlite3_exec(db, "DROP INDEX log_runid_savepoint", NULL, NULL, NULL) != SQLITE_OK ||
        sqlite3_exec(db, "DROP INDEX log_runid_sectorpoint", NULL, NULL, NULL) != SQLITE_OK ||
        sqlite3_exec(db, "DROP INDEX log_id", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    // create new log table
    ret &= dbCreateLog(db);

    if (sqlite3_exec(
            db,
            "INSERT INTO log SELECT runid, savepoint, sectorpoint, time, 0, id, param1, param2, param3, param4 FROM log_old ORDER BY runid, savepoint, time, rowid",
            NULL,
            NULL,
            NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db, "DROP TABLE log_old", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;

    return ret;
}

static bool dbUpgradeV3Runs(sqlite3* db)
{
    bool ret = true;

    // schema versions before V2 didn't have the Start runlog entry, but it can be synthesized from
    // the run data
    if (sqlite3_exec(db, "ALTER TABLE runs RENAME COLUMN savepath TO rundir", NULL, NULL, NULL) !=
        SQLITE_OK)
        ret = false;

    return ret;
}

static bool dbUpgradeV3Saves(sqlite3* db)
{
    bool ret = true;

    // just drop saves table, it isn't used by anything yet
    if (sqlite3_exec(db, "DROP TABLE saves", NULL, NULL, NULL) != SQLITE_OK)
        ret = false;
    ret &= dbCreateSaves(db);

    return ret;
}

static bool dbUpgradeV4Runs(sqlite3* db)
{
    bool ret = true;

    // no run so far is a stable one, and whether they had Advanced Edition isn't known
    if (sqlite3_exec(db,
                     "ALTER TABLE runs ADD COLUMN stableid INTEGER NOT NULL DEFAULT 0",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    if (sqlite3_exec(db,
                     "ALTER TABLE runs ADD COLUMN ae INTEGER NOT NULL DEFAULT -1",
                     NULL,
                     NULL,
                     NULL) != SQLITE_OK)
        ret = false;

    return ret;
}

static bool updateVer(sqlite3* db, int newver)
{
    bool ret = false;

    sqlite3_stmt* s;
    if (sqlite3_prepare_v2(db, "UPDATE subspace SET ver=?", -1, &s, NULL) != SQLITE_OK)
        return false;

    sqlite3_bind_int(s, 1, newver);

    if (sqlite3_step(s) == SQLITE_DONE)
        ret = true;

    sqlite3_finalize(s);
    return ret;
}

static bool dbUpgradeFromV0(sqlite3* db, int* destver)
{
    // version 0 only has subspace table; create the rest
    if (!dbCreateRuns(db) || !dbCreateSectors(db) || !dbCreateBeacons(db) || !dbCreateSaves(db) ||
        !dbCreateLog(db) || !dbCreateCombatLog(db) || !dbCreateCategories(db))
        return false;

    // special case; this function upgrades stright to the current version and does not step through
    // the rest
    *destver = DB_CURRENT_SCHEMA_VER;

    return true;
}

static bool dbUpgradeFromV1(sqlite3* db, int* destver)
{
    return dbUpgradeV1Beacons(db);
}

static bool dbUpgradeFromV2(sqlite3* db, int* destver)
{
    return dbUpgradeV2RunLog(db);
}

static bool dbUpgradeFromV3(sqlite3* db, int* destver)
{
    return dbUpgradeV3Runs(db) && dbUpgradeV3Saves(db);
}

static bool dbUpgradeFromV4(sqlite3* db, int* destver)
{
    return dbUpgradeV4Runs(db);
}

static bool dbUpgradeFromV5(sqlite3* db, int* destver)
{
    return dbRecreateCombatLog(db);
}

static bool dbUpgradeFromV6(sqlite3* db, int* destver)
{
    // which version of FTL the runs so far were played with isn't known
    return sqlite3_exec(db,
                        "ALTER TABLE runs ADD COLUMN ftlver TEXT NOT NULL DEFAULT ''",
                        NULL,
                        NULL,
                        NULL) == SQLITE_OK;
}

static bool dbUpgradeFromV7(sqlite3* db, int* destver)
{
    return dbRecreateCombatLog(db);
}

static bool hasRunId(sqlite3* db, strref uid)
{
    sqlite3_stmt* s;
    if (sqlite3_prepare_v2(db, "SELECT 1 FROM runs WHERE uid = ?", -1, &s, NULL) != SQLITE_OK)
        return false;

    sqlite3_bind_text(s, 1, strC(uid), -1, SQLITE_TRANSIENT);
    bool ret = sqlite3_step(s) == SQLITE_ROW;
    sqlite3_finalize(s);
    return ret;
}

static bool dbUpgradeV8RunIds(sqlite3* db)
{
    sqlite3_stmt *next = NULL, *update = NULL;
    string uid = 0;
    int64 last = -1;
    int rc     = SQLITE_ERROR;

    if (sqlite3_prepare_v2(db,
                           "SELECT runid, start, seed, shiptype, difficulty FROM runs "
                           "WHERE runid > ? ORDER BY runid LIMIT 1",
                           -1,
                           &next,
                           NULL) != SQLITE_OK ||
        sqlite3_prepare_v2(db, "UPDATE runs SET uid = ? WHERE runid = ?", -1, &update, NULL) !=
            SQLITE_OK)
        goto out;

    for (;;) {
        sqlite3_bind_int64(next, 1, last);
        rc = sqlite3_step(next);
        if (rc != SQLITE_ROW)
            break;

        last = sqlite3_column_int64(next, 0);
        int nth = 0;
        do {
            uniqueidForRun(&uid,
                           sqlite3_column_int64(next, 1),
                           sqlite3_column_int(next, 2),
                           (strref)sqlite3_column_text(next, 3),
                           sqlite3_column_int(next, 4),
                           nth++);
        } while (hasRunId(db, uid));
        sqlite3_reset(next);

        sqlite3_bind_text(update, 1, strC(uid), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(update, 2, last);
        if (sqlite3_step(update) != SQLITE_DONE)
            break;   // rc isn't SQLITE_DONE
        sqlite3_reset(update);
    }

out:
    sqlite3_finalize(next);
    sqlite3_finalize(update);
    strDestroy(&uid);
    return rc == SQLITE_DONE;
}

static bool dbUpgradeFromV8(sqlite3* db, int* destver)
{
    static const char* columns[] = { "uid TEXT NOT NULL DEFAULT ''",
                                     "origin TEXT NOT NULL DEFAULT ''",
                                     "fromuid TEXT NOT NULL DEFAULT ''",
                                     "frompoint INTEGER NOT NULL DEFAULT 0",
                                     "category TEXT NOT NULL DEFAULT ''",
                                     "category_time INTEGER NOT NULL DEFAULT 0",
                                     "notes TEXT NOT NULL DEFAULT ''",
                                     "notes_time INTEGER NOT NULL DEFAULT 0",
                                     "combat_removed INTEGER NOT NULL DEFAULT 0" };
    bool ret   = true;
    string sql = 0;

    for (int i = 0; ret && i < sizeof(columns) / sizeof(columns[0]); i++) {
        strConcat(&sql, _S"ALTER TABLE runs ADD COLUMN ", (strref)columns[i]);
        ret = sqlite3_exec(db, strC(sql), NULL, NULL, NULL) == SQLITE_OK;
    }
    strDestroy(&sql);

    return ret && dbCreateRunIdIndex(db) && dbUpgradeV8RunIds(db) && dbCreateCategories(db);
}

static bool dbUpgradeOnce(sqlite3* db, int* ver)
{
    bool ret    = true;
    int origver = *ver;
    int destver = origver + 1;

    switch (*ver) {
    case 0:
        ret = dbUpgradeFromV0(db, &destver);
        break;
    case 1:
        ret = dbUpgradeFromV1(db, &destver);
        break;
    case 2:
        ret = dbUpgradeFromV2(db, &destver);
        break;
    case 3:
        ret = dbUpgradeFromV3(db, &destver);
        break;
    case 4:
        ret = dbUpgradeFromV4(db, &destver);
        break;
    case 5:
        ret = dbUpgradeFromV5(db, &destver);
        break;
    case 6:
        ret = dbUpgradeFromV6(db, &destver);
        break;
    case 7:
        ret = dbUpgradeFromV7(db, &destver);
        break;
    case 8:
        ret = dbUpgradeFromV8(db, &destver);
        break;
    default:
        ret = false;
    }

    if (ret) {
        ret = updateVer(db, destver);
    }

    if (ret) {
        logFmt(Notice,
               _S"Upgraded database schema from version ${int} to ${int}",
               stvar(int32, origver),
               stvar(int32, destver));
        *ver = destver;
        return true;
    } else {
        logFmt(Error, _S"Failed to upgrade database schema to version ${int}", stvar(int32, destver));
        return false;
    }
}

bool dbUpgradeSchema(sqlite3* db, int from)
{
    if (sqlite3_exec(db, "BEGIN", NULL, NULL, NULL) != SQLITE_OK)
        return false;

    while (from < DB_CURRENT_SCHEMA_VER) {
        if (!dbUpgradeOnce(db, &from)) {
            sqlite3_exec(db, "ROLLBACK", NULL, NULL, NULL);
            return false;
        }
    }

    if (sqlite3_exec(db, "COMMIT", NULL, NULL, NULL) != SQLITE_OK)
        return false;

    return true;
}
