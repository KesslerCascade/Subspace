// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "db/database.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <sqlite3.h>
#include "schema.h"

_objfactory_guaranteed Database* Database_create(Subspace* ss)
{
    Database* self;
    self = objInstCreate(Database);

    self->ss = ss;

    objInstInit(self);
    return self;
}

bool Database_open(_In_ Database* self)
{
    string fspath = 0;
    bool ret      = false;

    vfsCreateAll(self->ss->fs, DBDIR_FILENAME);
    if (!vfsGetFSPath(&fspath, self->ss->fs, DBDIR_FILENAME))
        return false;

    pathJoin(&fspath, fspath, DB_FILENAME);
    strDup(&self->path, fspath);
    pathToPlatform(&fspath, fspath);

    if (sqlite3_open_v2(strC(fspath),
                        &self->db,
                        SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_FULLMUTEX,
                        NULL) == SQLITE_OK)
        ret = true;

    sqlite3_exec(self->db, "PRAGMA journal_mode=WAL", NULL, NULL, NULL);
    sqlite3_exec(self->db, "PRAGMA synchronous=NORMAL", NULL, NULL, NULL);

    strDestroy(&fspath);
    return ret;
}

bool Database_backup(_In_ Database* self, int ver, _Inout_ string* out)
{
    string dir = 0, name = 0, path = 0, temp = 0, native = 0;
    sqlite3_stmt* s = NULL;
    bool ret        = false;

    pathParent(&dir, self->path);
    strFormat(&name, _S"subspace-v${int}.db", stvar(int32, ver));
    pathJoin(&path, dir, name);
    for (int i = 2; fsExist(path); i++) {
        strFormat(&name, _S"subspace-v${int}-${int}.db", stvar(int32, ver), stvar(int32, i));
        pathJoin(&path, dir, name);
    }

    // it only gets its name once it's complete
    strConcat(&temp, path, _S".tmp");
    if (fsExist(temp))
        fsDelete(temp);
    pathToPlatform(&native, temp);

    if (sqlite3_prepare_v2(self->db, "VACUUM INTO ?", -1, &s, NULL) == SQLITE_OK) {
        sqlite3_bind_text(s, 1, strC(native), -1, SQLITE_TRANSIENT);
        ret = sqlite3_step(s) == SQLITE_DONE;
    }
    if (!ret)
        logFmt(Error,
               _S"Failed to back up the database: ${string}",
               stvar(strref, (strref)sqlite3_errmsg(self->db)));
    sqlite3_finalize(s);

    ret = ret && fsRename(temp, path);
    if (ret)
        logFmt(Info, _S"Backed up the database to ${string}", stvar(string, path));
    else if (fsExist(temp))
        fsDelete(temp);
    strDup(out, path);

    strDestroy(&dir);
    strDestroy(&name);
    strDestroy(&path);
    strDestroy(&temp);
    strDestroy(&native);
    return ret;
}

DbStatus Database_check(_In_ Database* self)
{
    // check if schema table exists (i.e. blank database)
    sqlite3_stmt* s;
    if (sqlite3_prepare_v2(self->db,
                           "SELECT name FROM sqlite_master WHERE type='table' AND name='subspace'",
                           -1,
                           &s,
                           NULL) != SQLITE_OK)
        return DB_Error;

    int code = sqlite3_step(s);
    sqlite3_finalize(s);

    // tables does not exist, create the schema
    if (code == SQLITE_DONE)
        return dbCreateSchema(self->db) ? DB_Ready : DB_Error;

    if (code != SQLITE_ROW)
        return DB_Error;   // something else went wrong

    int ver = -1;
    // get current schema version
    if (sqlite3_prepare_v2(self->db, "SELECT ver FROM subspace", -1, &s, NULL) != SQLITE_OK)
        return DB_Error;
    code = sqlite3_step(s);
    if (code == SQLITE_ROW)
        ver = sqlite3_column_int(s, 0);
    sqlite3_finalize(s);

    if (ver == -1)
        return dbCreateSchema(self->db) ? DB_Ready : DB_Error;   // shouldn't happen

    if (ver > DB_CURRENT_SCHEMA_VER) {
        logFmt(Error,
               _S"The database has version ${int}, and the latest known is ${int}",
               stvar(int32, ver),
               stvar(int32, DB_CURRENT_SCHEMA_VER));
        return DB_TooNew;
    }

    if (ver < DB_CURRENT_SCHEMA_VER) {
        string copy = 0;
        DbStatus ret = DB_NoBackup;
        if (dbBackup(self, ver, &copy)) {
            ret = dbUpgradeSchema(self->db, ver) ? DB_Ready : DB_Error;
            // nothing was changed then, and there would be one more for every try
            if (ret != DB_Ready)
                fsDelete(copy);
        }
        strDestroy(&copy);
        return ret;
    }

    return DB_Ready;
}

DbStmt* Database_prepare(_In_ Database* self, _In_opt_ strref sql)
{
    DbStmt* ret = dbstmtCreate(self, sql);
    return ret;
}

void Database_close(_In_ Database* self)
{
    if (self->db) {
        sqlite3_close(self->db);
        self->db = NULL;
    }
    return;
}

void Database_destroy(_In_ Database* self)
{
    dbClose(self);
    // Autogen begins -----
    strDestroy(&self->path);
    mutexDestroy(&self->transaction);
    // Autogen ends -------
}

int64 Database_lastId(_In_ Database* self)
{
    return sqlite3_last_insert_rowid(self->db);
}

_objinit_guaranteed bool Database_init(_In_ Database* self)
{
    // Autogen begins -----
    mutexInit(&self->transaction);
    return true;
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "db/database.auto.inc"
// clang-format on
// Autogen ends -------
