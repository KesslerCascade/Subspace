#include "kcschema.h"
#include <cx/log.h>
#include <sqlite3.h>

static int getVer(sqlite3* db)
{
    sqlite3_stmt* s = NULL;
    int ver         = 0;
    // it can't be prepared without the table
    if (sqlite3_prepare_v2(db, "SELECT ver FROM kc", -1, &s, NULL) == SQLITE_OK && sqlite3_step(s) == SQLITE_ROW)
        ver = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);
    return ver;
}

bool kcEnsureSchema(sqlite3* db)
{
    int ver = getVer(db);
    if (ver >= KC_CURRENT_SCHEMA_VER)
        return true;

    bool ret = sqlite3_exec(db,
                            "SAVEPOINT kc;"
                            "CREATE TABLE IF NOT EXISTS kc (ver INT);"
                            "CREATE TABLE IF NOT EXISTS kc_state ("
                            "name TEXT NOT NULL PRIMARY KEY,"
                            "val TEXT NOT NULL DEFAULT '',"
                            "changed INTEGER NOT NULL DEFAULT 0"
                            ") WITHOUT ROWID;"
                            "CREATE TABLE IF NOT EXISTS kc_resets ("
                            "id TEXT NOT NULL PRIMARY KEY,"
                            "time INTEGER NOT NULL,"
                            "active INTEGER NOT NULL DEFAULT 1,"
                            "changed INTEGER NOT NULL DEFAULT 0"
                            ") WITHOUT ROWID;"
                            "CREATE TABLE IF NOT EXISTS kc_runs ("
                            "runid INTEGER PRIMARY KEY,"
                            "item_value INTEGER,"
                            "weapons TEXT"
                            ");"
                            "DELETE FROM kc; INSERT INTO kc VALUES (1);"
                            "RELEASE kc;",
                            NULL,
                            NULL,
                            NULL) == SQLITE_OK;
    if (!ret) {
        logFmt(Error,
               _S"Failed to create the tables for streaks: ${string}",
               stvar(strref, (strref)sqlite3_errmsg(db)));
        sqlite3_exec(db, "ROLLBACK TO kc; RELEASE kc;", NULL, NULL, NULL);
    }
    return ret;
}
