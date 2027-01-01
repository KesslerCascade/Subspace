#include "record.h"
#include <cx/format.h>
#include <cx/log.h>
#include <sqlite3.h>
#include "backup/backup_private.h"
#include "backup/backuplist.h"
#include "backup/pack.h"
#include "db/database.h"
#include "db/kcschema.h"
#include "db/schema.h"
#include "util/pathfilter.h"

#define BUSY_WAIT 5000   // ms

// Everything there is about a run. The rows of each table keep their order.
static const struct {
    const char* name;
    const char* order;
    const char* count;
} tables[] = {
    // what the user has deleted isn't missing
    { "runs", "rowid", "count(*) + ifnull(sum(combat_removed), 0)" },
    { "sectors", "rowid", "count(*)" },
    { "beacons", "rowid", "count(*)" },
    { "saves", "rowid", "count(*)" },
    { "log", "rowid", "count(*)" },
    // packing entries of the combat log deletes them from the current ones
    { "combatlog", "rowid", "ifnull(sum(count), 0)" },
    { "combatlog_current", "seq", "count(*)" },
    // like an edit, this isn't more of the run
    { "kc_runs", "runid", "0" },
};

// What changes in the tables when anything happens in a run, besides its row in runs. A copy of a run in another
// database has to give the same.
static const char* const prints[] = {
    "SELECT runid, 's' || count(*) || ',' || max(sectorpoint) FROM sectors GROUP BY runid",
    "SELECT runid, 'b' || count(*) || ',' || max(savepoint) || ',' || "
    "sum(length(ifnull(initial_event, '')) + length(ifnull(other_ship, ''))) FROM beacons GROUP BY runid",
    "SELECT runid, 'f' || count(*) || ',' || max(savepoint) FROM saves GROUP BY runid",
    "SELECT runid, 'l' || count(*) || ',' || max(time) || ',' || sum(time % 1000000007) FROM log GROUP BY runid",
    "SELECT runid, 'c' || sum(count) || ',' || max(seq) || ',' || sum(size) FROM combatlog GROUP BY runid",
    "SELECT runid, 'n' || count(*) || ',' || max(seq) FROM combatlog_current GROUP BY runid",
    "SELECT runid, 'k' || ifnull(item_value, '') || ',' || ifnull(weapons, '') FROM kc_runs",
};

static bool failed(sqlite3* db, const char* what)
{
    logFmt(Error,
           _S"Backup: ${string}: ${string}",
           stvar(strref, (strref)what),
           stvar(strref, (strref)sqlite3_errmsg(db)));
    return false;
}

static void dbPath(Subspace* ss, string* out)
{
    pathToPlatform(out, ss->db->path);
}

sqlite3* recordOpenDb(Subspace* ss)
{
    sqlite3* db = NULL;
    string path = 0;
    dbPath(ss, &path);
    if (sqlite3_open_v2(strC(path), &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK) {
        sqlite3_busy_timeout(db, BUSY_WAIT);
    } else {
        failed(db, "Can't open the database");
        sqlite3_close(db);
        db = NULL;
    }
    strDestroy(&path);
    return db;
}

static bool exec(sqlite3* db, const char* sql)
{
    return sqlite3_exec(db, sql, NULL, NULL, NULL) == SQLITE_OK;
}

static void appendColumn(string* out, sqlite3_stmt* s, int col)
{
    const char* text = (const char*)sqlite3_column_text(s, col);
    strNConcat(out, *out, _S"|", text ? (strref)text : _S"");
}

static bool listRuns(sa_RunPrint* out, hashtable* index, sqlite3* db)
{
    // the columns aren't in the same order in every database, and where a run has its files is only for
    // this computer
    sqlite3_stmt* s = NULL;
    string sql      = 0;
    bool ret        = sqlite3_prepare_v2(db,
                                  "SELECT group_concat('\"' || name || '\"') FROM "
                                         "(SELECT name FROM pragma_table_info('runs') WHERE name NOT IN ('runid', 'rundir') ORDER BY name)",
                                  -1,
                                  &s,
                                  NULL) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW;
    if (ret)
        strNConcat(&sql,
                   _S"SELECT runid, uid, ",
                   (strref)sqlite3_column_text(s, 0),
                   _S" FROM runs WHERE uid <> '' ORDER BY start");
    sqlite3_finalize(s);
    s   = NULL;
    ret = ret && sqlite3_prepare_v2(db, strC(sql), -1, &s, NULL) == SQLITE_OK;
    strDestroy(&sql);

    int rc   = SQLITE_ERROR;
    int cols = ret ? sqlite3_column_count(s) : 0;
    while (ret && (rc = sqlite3_step(s)) == SQLITE_ROW) {
        RunPrint run = { .runid = sqlite3_column_int64(s, 0) };
        strCopy(&run.uid, (strref)sqlite3_column_text(s, 1));
        for (int i = 2; i < cols; i++) appendColumn(&run.print, s, i);
        int32 idx = saPush(out, opaque, run);
        htInsert(index, int64, run.runid, int32, idx);
    }
    sqlite3_finalize(s);
    return ret && rc == SQLITE_DONE;
}

bool recordList(_Inout_ sa_RunPrint* out, sqlite3* db)
{
    hashtable index;
    htInit(&index, int64, int32, 512);
    saInit(out, opaque(RunPrint), 256);

    // one transaction, so that it all fits together
    bool ret = exec(db, "BEGIN") && listRuns(out, &index, db);
    for (int i = 0; ret && i < sizeof(prints) / sizeof(prints[0]); i++) {
        sqlite3_stmt* s = NULL;
        ret             = sqlite3_prepare_v2(db, prints[i], -1, &s, NULL) == SQLITE_OK;
        int rc          = ret ? SQLITE_ROW : SQLITE_ERROR;
        while (ret && (rc = sqlite3_step(s)) == SQLITE_ROW) {
            int32 idx;
            if (htFind(index, int64, sqlite3_column_int64(s, 0), int32, &idx))
                appendColumn(&out->a[idx].print, s, 1);
        }
        ret = rc == SQLITE_DONE;
        sqlite3_finalize(s);
    }
    if (!ret)
        failed(db, "Can't list the runs");
    exec(db, "ROLLBACK");

    for (int32 i = 0; i < saSize(*out); i++) {
        string* print = &out->a[i].print;
        packHash(print, (const uint8*)strC(*print), strLen(*print));
    }

    htDestroy(&index);
    return ret;
}

void recordListDestroy(_Inout_ sa_RunPrint* list)
{
    for (int32 i = 0; i < saSize(*list); i++) {
        strDestroy(&list->a[i].uid);
        strDestroy(&list->a[i].print);
    }
    saDestroy(list);
}

// The names of a table's columns, which aren't in the same order in every database
static bool columnNames(string* out, sqlite3* db, strref table, bool runid)
{
    sqlite3_stmt* s = NULL;
    bool ret        = false;
    strClear(out);
    if (sqlite3_prepare_v2(db,
                           "SELECT group_concat('\"' || name || '\"') FROM pragma_table_info(?) WHERE ? OR name <> 'runid'",
                           -1,
                           &s,
                           NULL) == SQLITE_OK) {
        sqlite3_bind_text(s, 1, strC(table), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int(s, 2, runid);
        if (sqlite3_step(s) == SQLITE_ROW && sqlite3_column_type(s, 0) == SQLITE_TEXT) {
            strCopy(out, (strref)sqlite3_column_text(s, 0));
            ret = true;
        }
    }
    sqlite3_finalize(s);
    return ret;
}

static bool runSql(sqlite3* db, strref sql, int64 runid, int64* result)
{
    sqlite3_stmt* s = NULL;
    if (sqlite3_prepare_v2(db, strC(sql), -1, &s, NULL) != SQLITE_OK)
        return false;
    sqlite3_bind_int64(s, 1, runid);
    int rc = sqlite3_step(s);
    if (rc == SQLITE_ROW && result) {
        *result += sqlite3_column_int64(s, 0);
        rc = SQLITE_DONE;
    }
    sqlite3_finalize(s);
    return rc == SQLITE_DONE;
}

static bool copyRun(sqlite3* db, int64 runid, int64* rows)
{
    string cols = 0, sql = 0;
    bool ret    = true;
    for (int i = 0; ret && i < sizeof(tables) / sizeof(tables[0]); i++) {
        strref name = (strref)tables[i].name;
        ret         = columnNames(&cols, db, name, true);
        strNConcat(&sql,
                   _S"INSERT INTO main.",
                   name,
                   _S" (",
                   cols,
                   _S") SELECT ",
                   cols,
                   _S" FROM src.",
                   name,
                   _S" WHERE runid = ? ORDER BY ",
                   (strref)tables[i].order);
        ret = ret && runSql(db, sql, runid, NULL);
        strNConcat(&sql, _S"SELECT ", (strref)tables[i].count, _S" FROM main.", name, _S" WHERE runid = ?");
        ret = ret && runSql(db, sql, runid, rows);
    }
    strDestroy(&cols);
    strDestroy(&sql);
    return ret;
}

static bool writeOut(Buffer* out, sqlite3* db)
{
    sqlite3_int64 size  = 0;
    unsigned char* data = sqlite3_serialize(db, "main", &size, 0);
    bool ret            = data && size > 0;
    if (ret)
        bufAppendBytes(out, data, (size_t)size);
    sqlite3_free(data);
    return ret;
}

bool recordBuild(_Inout_ Buffer* out, _Out_ int64* rows, Subspace* ss, int64 runid)
{
    return recordBuildFrom(out, rows, ss->db->path, runid);
}

bool recordBuildFrom(_Inout_ Buffer* out, _Out_ int64* rows, strref from, int64 runid)
{
    sqlite3 *db     = NULL;
    sqlite3_stmt* s = NULL;
    string path     = 0;
    bool ret        = false;

    *rows = 0;
    pathToPlatform(&path, from);
    ret = sqlite3_open_v2(":memory:", &db, SQLITE_OPEN_READWRITE, NULL) == SQLITE_OK && dbCreateSchema(db);
    if (ret) {
        sqlite3_busy_timeout(db, BUSY_WAIT);
        ret = sqlite3_prepare_v2(db, "ATTACH ? AS src", -1, &s, NULL) == SQLITE_OK;
        if (ret) {
            sqlite3_bind_text(s, 1, strC(path), -1, SQLITE_TRANSIENT);
            ret = sqlite3_step(s) == SQLITE_DONE;
        }
        sqlite3_finalize(s);
    }
    ret = ret && exec(db, "BEGIN") && copyRun(db, runid, rows) && exec(db, "COMMIT") && writeOut(out, db);
    if (!ret)
        failed(db, "Can't copy a run");

    sqlite3_close(db);
    strDestroy(&path);
    return ret;
}

static bool checkDb(strref native)
{
    sqlite3* db     = NULL;
    sqlite3_stmt* s = NULL;
    bool ret        = sqlite3_open_v2(strC(native), &db, SQLITE_OPEN_READONLY, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(db, "PRAGMA quick_check(1)", -1, &s, NULL) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW && strEq((strref)sqlite3_column_text(s, 0), _S"ok");
    sqlite3_finalize(s);
    sqlite3_close(db);
    return ret;
}

sqlite3* recordOpenOther(strref path, _Out_ bool* newer)
{
    sqlite3* db     = NULL;
    sqlite3_stmt* s = NULL;
    string native   = 0;
    int ver         = -1;
    *newer          = false;
    pathToPlatform(&native, path);
    bool ret = sqlite3_open_v2(strC(native), &db, SQLITE_OPEN_READWRITE, NULL) == SQLITE_OK;
    if (ret && sqlite3_prepare_v2(db, "SELECT ver FROM subspace", -1, &s, NULL) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW)
        ver = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);

    *newer = ver > DB_CURRENT_SCHEMA_VER;
    ret    = ret && !*newer && ver > 0 && (ver == DB_CURRENT_SCHEMA_VER || dbUpgradeSchema(db, ver)) &&
        kcEnsureSchema(db);
    if (!ret) {
        if (!*newer)
            failed(db, "Can't read another database");
        sqlite3_close(db);
        db = NULL;
    }
    strDestroy(&native);
    return db;
}

bool recordCopyDb(Subspace* ss, strref path)
{
    sqlite3_stmt* s = NULL;
    string native   = 0;
    bool ret        = false;
    sqlite3* db     = recordOpenDb(ss);
    if (!db)
        return false;

    if (fsExist(path))
        fsDelete(path);
    pathToPlatform(&native, path);
    if (sqlite3_prepare_v2(db, "VACUUM INTO ?", -1, &s, NULL) == SQLITE_OK) {
        sqlite3_bind_text(s, 1, strC(native), -1, SQLITE_TRANSIENT);
        ret = sqlite3_step(s) == SQLITE_DONE;
    }
    if (!ret)
        failed(db, "Can't copy the database");
    sqlite3_finalize(s);
    sqlite3_close(db);

    if (ret && !checkDb(native)) {
        logStr(Error, _S"Backup: The copy of the database is damaged");
        ret = false;
    }
    if (!ret && fsExist(path))
        fsDelete(path);
    strDestroy(&native);
    return ret;
}

bool recordExists(sqlite3* db, strref uid)
{
    sqlite3_stmt* stmt = NULL;
    bool ret           = false;
    if (sqlite3_prepare_v2(db, "SELECT 1 FROM runs WHERE uid = ? AND uid <> ''", -1, &stmt, NULL) == SQLITE_OK) {
        sqlite3_bind_text(stmt, 1, strC(uid), -1, SQLITE_TRANSIENT);
        ret = sqlite3_step(stmt) == SQLITE_ROW;
    }
    sqlite3_finalize(stmt);
    return ret;
}

/* ---------- The way back ---------- */

// @param ver Receives the version of its tables
static sqlite3* openRecord(Buffer data, int* ver)
{
    sqlite3* db        = NULL;
    sqlite3_stmt* s    = NULL;
    size_t size        = bufLen(data);
    unsigned char* mem = size > 0 ? sqlite3_malloc64(size) : NULL;
    if (!mem)
        return NULL;
    memcpy(mem, data->data, size);

    *ver     = -1;
    // it takes the memory, whatever happens
    bool ret = sqlite3_open_v2(":memory:", &db, SQLITE_OPEN_READWRITE, NULL) == SQLITE_OK &&
        sqlite3_deserialize(db,
                            "main",
                            mem,
                            size,
                            size,
                            SQLITE_DESERIALIZE_FREEONCLOSE | SQLITE_DESERIALIZE_RESIZEABLE) == SQLITE_OK;
    if (ret && sqlite3_prepare_v2(db, "SELECT ver FROM subspace", -1, &s, NULL) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW)
        *ver = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);

    if (*ver < 0 || *ver > DB_CURRENT_SCHEMA_VER) {
        if (*ver > 0)
            logFmt(Warn, _S"Backup: A newer version of Subspace has made a record, with version ${int}", stvar(int32, *ver));
        else
            failed(db, "Can't read a record");
        sqlite3_close(db);
        db = NULL;
    }
    // it's only in memory, and may be from before these
    if (db && !kcEnsureSchema(db)) {
        sqlite3_close(db);
        db = NULL;
    }
    return db;
}

bool recordDescribe(_Inout_ BackupRun* out, Buffer data)
{
    int ver;
    sqlite3_stmt* s = NULL;
    sqlite3* db     = openRecord(data, &ver);
    if (!db)
        return false;

    bool ret = sqlite3_prepare_v2(db,
                                  "SELECT uid, start, result, shiptype, shipname, sectorpoint FROM runs",
                                  -1,
                                  &s,
                                  NULL) == SQLITE_OK &&
        sqlite3_step(s) == SQLITE_ROW;
    if (ret) {
        strCopy(&out->uid, (strref)sqlite3_column_text(s, 0));
        out->start  = sqlite3_column_int64(s, 1);
        out->result = sqlite3_column_int(s, 2);
        strCopy(&out->shiptype, (strref)sqlite3_column_text(s, 3));
        strCopy(&out->shipname, (strref)sqlite3_column_text(s, 4));
        out->sectorpoint = sqlite3_column_int64(s, 5);
    }
    sqlite3_finalize(s);
    sqlite3_close(db);
    return ret;
}

// Copies all rows of a table between two connections
// @param runid The run they get; if it's 0, that is a new one, and receives its number
static bool copyTable(sqlite3* to, sqlite3* from, strref name, strref order, int64* runid)
{
    string cols = 0, sql = 0;
    sqlite3_stmt *in = NULL, *out = NULL;
    // ours are the ones that count
    bool ret = columnNames(&cols, to, name, false);
    strNConcat(&sql, _S"SELECT ", cols, _S" FROM ", name, _S" ORDER BY ", order);
    ret = ret && sqlite3_prepare_v2(from, strC(sql), -1, &in, NULL) == SQLITE_OK;

    int count = ret ? sqlite3_column_count(in) : 0;
    strNConcat(&sql, _S"INSERT INTO ", name, _S" (runid, ", cols, _S") VALUES (?");
    for (int i = 0; i < count; i++) strAppend(&sql, _S", ?");
    strAppend(&sql, _S")");
    ret = ret && sqlite3_prepare_v2(to, strC(sql), -1, &out, NULL) == SQLITE_OK;

    int rc = SQLITE_DONE;
    while (ret && (rc = sqlite3_step(in)) == SQLITE_ROW) {
        if (*runid > 0)
            sqlite3_bind_int64(out, 1, *runid);
        for (int i = 0; i < count; i++) sqlite3_bind_value(out, i + 2, sqlite3_column_value(in, i));
        ret = sqlite3_step(out) == SQLITE_DONE;
        sqlite3_reset(out);
        if (*runid == 0)
            *runid = sqlite3_last_insert_rowid(to);
    }
    ret = ret && rc == SQLITE_DONE;
    sqlite3_finalize(in);
    sqlite3_finalize(out);
    strDestroy(&cols);
    strDestroy(&sql);
    return ret;
}

// Gives a run another id, unless it has that one
// @param runid 0 for all, which is one in a record
static bool setId(sqlite3* db, int64 runid, strref uid)
{
    sqlite3_stmt* s = NULL;
    bool ret        = sqlite3_prepare_v2(db, "UPDATE runs SET fromuid = uid, frompoint = 0, uid = ?1 WHERE uid <> ?1 AND (?2 = 0 OR runid = ?2)", -1, &s, NULL) ==
        SQLITE_OK;
    if (ret) {
        sqlite3_bind_text(s, 1, strC(uid), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(s, 2, runid);
        ret = sqlite3_step(s) == SQLITE_DONE;
    }
    sqlite3_finalize(s);
    return ret;
}

bool recordRename(Subspace* ss, int64 runid, strref uid)
{
    bool ret = false;
    withMutex (&ss->db->transaction) {
        ret = setId(ss->db->db, runid, uid);
        if (!ret)
            failed(ss->db->db, "Can't give a run another id");
    }
    return ret;
}

int64 recordFind(sqlite3* db, strref uid)
{
    sqlite3_stmt* s = NULL;
    int64 ret       = 0;
    if (sqlite3_prepare_v2(db, "SELECT runid FROM runs WHERE uid = ? AND uid <> ''", -1, &s, NULL) == SQLITE_OK) {
        sqlite3_bind_text(s, 1, strC(uid), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(s) == SQLITE_ROW)
            ret = sqlite3_column_int64(s, 0);
    }
    sqlite3_finalize(s);
    return ret;
}

bool recordContinues(Buffer data, Buffer from)
{
    static const char* sql = "SELECT time || '|' || savepoint || '|' || id FROM log ORDER BY rowid";
    int ver;
    sqlite3 *a = openRecord(data, &ver), *b = openRecord(from, &ver);
    sqlite3_stmt *sa = NULL, *sb = NULL;
    bool ret = a && b && sqlite3_prepare_v2(a, sql, -1, &sa, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(b, sql, -1, &sb, NULL) == SQLITE_OK;
    while (ret && sqlite3_step(sb) == SQLITE_ROW) {
        ret = sqlite3_step(sa) == SQLITE_ROW &&
            strEq((strref)sqlite3_column_text(sa, 0), (strref)sqlite3_column_text(sb, 0));
    }
    sqlite3_finalize(sa);
    sqlite3_finalize(sb);
    sqlite3_close(a);
    sqlite3_close(b);
    return ret;
}

// Gives a run the category and the notes of another one, if they were set later. The time of an edit is always
// later than that of the one before it, so this never undoes one that was made knowing the other. If both have
// the same time, all computers have to choose the same.
// @param toid 0 for the only run of a record, as is fromid
// What the spreadsheet had is added to a run later. Where both have something else, all take the same one.
static bool takeSheet(sqlite3* to, int64 toid, sqlite3* from, int64 fromid, bool* changed)
{
    static const char* get = "SELECT item_value, weapons FROM kc_runs WHERE ?1 = 0 OR runid = ?1";
    static const char* set =
        "INSERT INTO kc_runs (runid, item_value, weapons) SELECT runid, ?2, ?3 FROM runs WHERE ?1 = 0 OR runid = ?1 "
        "ON CONFLICT (runid) DO UPDATE SET "
        "item_value = max(ifnull(item_value, ?2), ifnull(?2, item_value)), "
        "weapons = max(ifnull(weapons, ?3), ifnull(?3, weapons)) "
        "WHERE item_value IS NOT max(ifnull(item_value, ?2), ifnull(?2, item_value)) "
        "OR weapons IS NOT max(ifnull(weapons, ?3), ifnull(?3, weapons))";
    sqlite3_stmt *in = NULL, *out = NULL;
    bool ret = sqlite3_prepare_v2(from, get, -1, &in, NULL) == SQLITE_OK &&
        sqlite3_prepare_v2(to, set, -1, &out, NULL) == SQLITE_OK;
    if (ret) {
        sqlite3_bind_int64(in, 1, fromid);
        int step = sqlite3_step(in);
        ret      = step == SQLITE_ROW || step == SQLITE_DONE;
        if (step == SQLITE_ROW) {
            sqlite3_bind_int64(out, 1, toid);
            sqlite3_bind_value(out, 2, sqlite3_column_value(in, 0));
            sqlite3_bind_value(out, 3, sqlite3_column_value(in, 1));
            ret      = sqlite3_step(out) == SQLITE_DONE;
            *changed = *changed || (ret && sqlite3_changes(to) > 0);
        }
    }
    sqlite3_finalize(in);
    sqlite3_finalize(out);
    return ret;
}

static bool takeEdits(sqlite3* to, int64 toid, sqlite3* from, int64 fromid, bool* changed)
{
    static const char* const sqls[][2] = {
        { "SELECT category, category_time FROM runs WHERE ?1 = 0 OR runid = ?1",
          "UPDATE runs SET category = ?2, category_time = ?3 WHERE (?1 = 0 OR runid = ?1) AND "
          "(category_time < ?3 OR (category_time = ?3 AND category < ?2))" },
        { "SELECT notes, notes_time FROM runs WHERE ?1 = 0 OR runid = ?1",
          "UPDATE runs SET notes = ?2, notes_time = ?3 WHERE (?1 = 0 OR runid = ?1) AND "
          "(notes_time < ?3 OR (notes_time = ?3 AND notes < ?2))" },
    };
    bool ret = true;
    for (int i = 0; ret && i < 2; i++) {
        sqlite3_stmt *in = NULL, *out = NULL;
        ret = sqlite3_prepare_v2(from, sqls[i][0], -1, &in, NULL) == SQLITE_OK &&
            sqlite3_prepare_v2(to, sqls[i][1], -1, &out, NULL) == SQLITE_OK;
        if (ret) {
            sqlite3_bind_int64(in, 1, fromid);
            ret = sqlite3_step(in) == SQLITE_ROW;
        }
        if (ret) {
            sqlite3_bind_int64(out, 1, toid);
            sqlite3_bind_value(out, 2, sqlite3_column_value(in, 0));
            sqlite3_bind_value(out, 3, sqlite3_column_value(in, 1));
            ret      = sqlite3_step(out) == SQLITE_DONE;
            *changed = *changed || (ret && sqlite3_changes(to) > 0);
        }
        sqlite3_finalize(in);
        sqlite3_finalize(out);
    }
    return ret && takeSheet(to, toid, from, fromid, changed);
}

// Opens a record that may be from an older version, and brings it up to date
static sqlite3* openCurrent(Buffer data)
{
    int ver;
    sqlite3* db = openRecord(data, &ver);
    if (db && ver != DB_CURRENT_SCHEMA_VER && !dbUpgradeSchema(db, ver)) {
        sqlite3_close(db);
        db = NULL;
    }
    return db;
}

bool recordMergeEdits(_Inout_ Buffer* data, Buffer from, _Out_ bool* changed)
{
    *changed   = false;
    sqlite3 *a = openCurrent(*data), *b = openCurrent(from);
    bool ret   = a && b && takeEdits(a, 0, b, 0, changed);
    if (ret && *changed) {
        Buffer merged = NULL;
        ret           = writeOut(&merged, a);
        if (ret) {
            bufDestroy(data);
            *data = merged;
        } else {
            bufDestroy(&merged);
        }
    }
    if (!ret && a)
        failed(a, "Can't merge the edits of a run");
    sqlite3_close(a);
    sqlite3_close(b);
    return ret;
}

bool recordTakeEdits(Subspace* ss, int64 runid, Buffer from, _Out_ bool* changed)
{
    *changed    = false;
    sqlite3* to = ss->db->db;
    sqlite3* db = openCurrent(from);
    bool ret    = false;
    if (!db)
        return false;
    withMutex (&ss->db->transaction) {
        ret = exec(to, "BEGIN") && takeEdits(to, runid, db, 0, changed);
        if (!ret)
            failed(to, "Can't take the edits of a run");
        if (!sqlite3_get_autocommit(to))
            ret = exec(to, ret ? "COMMIT" : "ROLLBACK") && ret;
    }
    sqlite3_close(db);
    return ret;
}

static bool clearRun(sqlite3* db, int64 runid)
{
    bool ret   = true;
    string sql = 0;
    for (int i = 0; ret && i < sizeof(tables) / sizeof(tables[0]); i++) {
        strNConcat(&sql, _S"DELETE FROM ", (strref)tables[i].name, _S" WHERE runid = ?");
        ret = runSql(db, sql, runid, NULL);
    }
    strDestroy(&sql);
    return ret;
}

static bool folderTaken(sqlite3* db, int64 runid, strref name)
{
    sqlite3_stmt* s = NULL;
    bool ret        = false;
    if (sqlite3_prepare_v2(db,
                           "SELECT 1 FROM runs WHERE rundir = ? COLLATE NOCASE AND runid <> ?",
                           -1,
                           &s,
                           NULL) == SQLITE_OK) {
        sqlite3_bind_text(s, 1, strC(name), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(s, 2, runid);
        ret = sqlite3_step(s) == SQLITE_ROW;
    }
    sqlite3_finalize(s);
    return ret;
}

void recordGetFolder(string* out, sqlite3* db, int64 runid)
{
    sqlite3_stmt* s = NULL;
    strClear(out);
    if (sqlite3_prepare_v2(db, "SELECT rundir FROM runs WHERE runid = ?", -1, &s, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(s, 1, runid);
        if (sqlite3_step(s) == SQLITE_ROW && sqlite3_column_type(s, 0) == SQLITE_TEXT)
            strCopy(out, (strref)sqlite3_column_text(s, 0));
    }
    sqlite3_finalize(s);
}

// @param fresh Whether it's a new one, which no other run may have
static bool setFolder(sqlite3* db, int64 runid, strref wanted, bool fresh)
{
    sqlite3_stmt* s = NULL;
    string base = 0, name = 0;
    if (!fresh || bkSafeName(wanted))
        strDup(&base, wanted);
    else
        pathFilter(&base, wanted);
    strDup(&name, base);
    for (int32 i = 2; fresh && !strEmpty(base) && folderTaken(db, runid, name); i++)
        strFormat(&name, _S"${string} (${int})", stvar(string, base), stvar(int32, i));

    bool ret = sqlite3_prepare_v2(db, "UPDATE runs SET rundir = ? WHERE runid = ?", -1, &s, NULL) == SQLITE_OK;
    if (ret) {
        if (!strEmpty(name))
            sqlite3_bind_text(s, 1, strC(name), -1, SQLITE_TRANSIENT);
        sqlite3_bind_int64(s, 2, runid);
        ret = sqlite3_step(s) == SQLITE_DONE;
    }
    sqlite3_finalize(s);
    strDestroy(&base);
    strDestroy(&name);
    return ret;
}

bool recordFolder(string* out, Subspace* ss, int64 runid, strref wanted)
{
    withMutex (&ss->db->transaction) {
        recordGetFolder(out, ss->db->db, runid);
        if (strEmpty(*out) && !strEmpty(wanted) && setFolder(ss->db->db, runid, wanted, true))
            recordGetFolder(out, ss->db->db, runid);
    }
    return bkSafeName(*out);
}

int64 recordImport(Subspace* ss, Buffer data, int64 runid, strref uid, bool own)
{
    int ver;
    string folder = 0;
    sqlite3* to   = ss->db->db;
    sqlite3* from = openRecord(data, &ver);
    if (!from)
        return 0;

    bool ret = (ver == DB_CURRENT_SCHEMA_VER || dbUpgradeSchema(from, ver)) &&
        (strEmpty(uid) || setId(from, 0, uid));
    if (ret) {
        withMutex (&ss->db->transaction) {
            bool edited = false;
            if (runid > 0)
                recordGetFolder(&folder, to, runid);
            ret = (runid == 0 || takeEdits(from, 0, to, runid, &edited)) && exec(to, "BEGIN") &&
                (runid == 0 || clearRun(to, runid));
            for (int i = 0; ret && i < sizeof(tables) / sizeof(tables[0]); i++) {
                // the first one is runs
                ret = copyTable(to, from, (strref)tables[i].name, (strref)tables[i].order, &runid) && runid > 0;
            }
            // It keeps the folder that it has here. One from another computer needs one that is still free.
            bool fresh = strEmpty(folder) && !own;
            if (ret && fresh)
                recordGetFolder(&folder, to, runid);
            if (!strEmpty(folder))
                ret = ret && setFolder(to, runid, folder, fresh);
            if (!ret)
                failed(to, "Can't restore a run");
            if (!sqlite3_get_autocommit(to))
                ret = exec(to, ret ? "COMMIT" : "ROLLBACK") && ret;
        }
    }
    sqlite3_close(from);
    strDestroy(&folder);
    return ret ? runid : 0;
}
