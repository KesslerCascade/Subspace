// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "backup/import.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/log.h>
#include <ctype.h>
#include <sqlite3.h>
#include "backup/backup_private.h"
#include "backup/importjob.h"
#include "backup/record.h"
#include "backup/restore.h"
#include "db/database.h"
#include "run/categories.h"
#include "util/syncfolder.h"
#include "util/uniqueid.h"

#define TEMP_DB  _S"/cache/import.db"
#define MODS_DIR _S"/mods"

typedef struct Import {
    Backup* self;
    ImportJob* job;
    sqlite3* db;        // ours, to read from
    sa_int64 changed;
    bool same;          // the other one is this one
    bool fresh;         // there were no runs here
    bool partly;
} Import;

// Settings under backup that aren't about one installation
static const char* const kept[] = { "enabled", "sync", "folder", "syncrunfiles", "syncscreenshots" };

_objfactory_guaranteed ImportJob* ImportJob_create(_In_opt_ strref dir, bool all)
{
    ImportJob* self;
    self = objInstCreate(ImportJob);

    strDup(&self->dir, dir);
    self->all = all;

    objInstInit(self);
    return self;
}

static bool stopped(Import* imp)
{
    return atomicLoad(bool, &imp->job->cancel, Acquire) || bkStopping(imp->self);
}

static void setStage(Import* imp, int32 stage, int32 total)
{
    atomicStore(int32, &imp->job->done, 0, Release);
    atomicStore(int32, &imp->job->total, total, Release);
    atomicStore(int32, &imp->job->stage, stage, Release);
}

/* ---------- Files ---------- */

static bool copyFile(strref from, strref to)
{
    FSStat stat = { 0 };
    string temp = 0, dir = 0;
    pathParent(&dir, to);
    strConcat(&temp, to, _S".subspace-new");
    bool ret = fsStat(from, &stat) == FS_File && (fsIsDir(dir) || fsCreateAll(dir)) &&
        vfsCopy(filesys, from, temp) && fsSetTimes(temp, stat.modified, stat.modified) && fsRename(temp, to);
    if (!ret) {
        logFmt(Error, _S"Import: Can't copy ${string}", stvar(strref, from));
        if (fsExist(temp))
            fsDelete(temp);
    }
    strDestroy(&temp);
    strDestroy(&dir);
    return ret;
}

// The files in a folder and those in it, by their paths from there
static void listTree(sa_string* out, strref root, strref rel)
{
    string dir = 0, path = 0;
    FSSearchIter iter;
    pathJoin(&dir, root, rel);
    if (fsIsDir(dir)) {
        if (fsSearchInit(&iter, dir, NULL, false)) {
            while (fsSearchValid(&iter)) {
                pathJoin(&path, rel, iter.name);
                if (iter.type == FS_File)
                    saPush(out, string, path);
                else if (iter.type == FS_Directory)
                    listTree(out, root, path);
                fsSearchNext(&iter);
            }
        }
        fsSearchFinish(&iter);
    }
    strDestroy(&dir);
    strDestroy(&path);
}

// Where a file goes that is called like this
// @return false if it's there already
static bool freeName(string* path, int64 size)
{
    string base = 0, ext = 0, orig = 0;
    FSStat stat = { 0 };
    bool ret    = true;
    strDup(&orig, *path);
    pathGetExt(&ext, orig);
    pathRemoveExt(&base, orig);
    for (int32 i = 2; ret && fsStat(*path, &stat) != FS_Nonexistent; i++) {
        ret = (int64)stat.size != size;
        if (ret && strEmpty(ext))
            strFormat(path, _S"${string} (${int})", stvar(string, base), stvar(int32, i));
        else if (ret)
            strFormat(path, _S"${string} (${int}).${string}", stvar(string, base), stvar(int32, i), stvar(string, ext));
    }
    strDestroy(&base);
    strDestroy(&ext);
    strDestroy(&orig);
    return ret;
}

// Copies what isn't there yet
// @param both Whether to keep files that have the same name, but aren't the same
static void copyTree(Import* imp, strref fromdir, strref todir, bool both, bool count)
{
    string from = 0, to = 0;
    FSStat stat = { 0 };
    sa_string files;
    saInit(&files, string, 64);
    listTree(&files, fromdir, NULL);
    if (count)
        setStage(imp, IMPORTSTAGE_Files, saSize(files));
    foreach (sarray, idx, string, rel, files) {
        if (stopped(imp))
            break;
        pathJoin(&from, fromdir, rel);
        pathJoin(&to, todir, rel);
        bool need = both ? fsStat(from, &stat) == FS_File && freeName(&to, (int64)stat.size) : !fsExist(to);
        if (need) {
            if (copyFile(from, to))
                imp->job->files++;
            else
                imp->partly = true;
        }
        if (count)
            atomicFetchAdd(int32, &imp->job->done, 1, AcqRel);
    }
    saDestroy(&files);
    strDestroy(&from);
    strDestroy(&to);
}

/* ---------- Runs ---------- */

static void copyRunFolder(Import* imp, sqlite3* other, int64 theirs, int64 ours)
{
    string from = 0, to = 0, wanted = 0, folder = 0;
    recordGetFolder(&wanted, other, theirs);
    if (!imp->same && bkSafeName(wanted) && recordFolder(&folder, imp->self->ss, ours, wanted)) {
        strNConcat(&from, imp->job->dir, RUNDIR_FILENAME, _S"/", wanted);
        strNConcat(&to, imp->self->ss->basedir, RUNDIR_FILENAME, _S"/", folder);
        copyTree(imp, from, to, false, false);
    }
    strDestroy(&from);
    strDestroy(&to);
    strDestroy(&wanted);
    strDestroy(&folder);
}

// @param mine What it is here, if it's here
// @return Its number here, or 0 if that failed
static int64 importOne(Import* imp, strref path, const RunPrint* theirs, const RunPrint* mine)
{
    Subspace* ss = imp->self->ss;
    Buffer data = NULL, local = NULL;
    string uid = 0;
    int64 rows, replaced = 0, ret = 0;
    bool own     = imp->same || imp->fresh;
    bool changed = false;
    if (!recordBuildFrom(&data, &rows, path, theirs->runid))
        return 0;

    strDup(&uid, theirs->uid);
    if (mine) {
        ret = mine->runid;
        if (!recordBuild(&local, &rows, ss, mine->runid)) {
            ret = 0;
        } else if (recordContinues(local, data)) {
            // what is here has all of it, unless it was edited there
            if (!recordTakeEdits(ss, mine->runid, data, &changed))
                ret = 0;
            else if (changed)
                saPush(&imp->changed, int64, mine->runid);
            bufDestroy(&data);
        } else if (recordContinues(data, local)) {
            replaced = mine->runid;
        } else {
            // It was continued differently in both. All that import the same get the same id for it.
            uniqueidForFork(&uid, theirs->uid, theirs->print);
            ret = recordFind(imp->db, uid);
            if (ret > 0)
                bufDestroy(&data);
            else
                own = false;
        }
        if (ret == 0 && !local)
            bufDestroy(&data);
    }
    if (data) {
        ret = recordImport(ss, data, replaced, uid, own);
        if (ret > 0) {
            imp->job->runs++;
            saPush(&imp->changed, int64, ret);
        }
    }
    bufDestroy(&data);
    bufDestroy(&local);
    strDestroy(&uid);
    return ret;
}

// The ones that runs are in come with those
static void importCategories(Import* imp, sqlite3* other)
{
    sqlite3_stmt* s = NULL;
    if (sqlite3_prepare_v2(other, "SELECT name FROM categories", -1, &s, NULL) == SQLITE_OK) {
        withMutex (&imp->self->ss->db->transaction) {
            while (sqlite3_step(s) == SQLITE_ROW)
                categoriesAdd(imp->self->ss, (strref)sqlite3_column_text(s, 0));
        }
    }
    sqlite3_finalize(s);
}

static bool importRuns(Import* imp, sqlite3* other, strref path)
{
    sa_RunPrint theirs = saInitNone, ours = saInitNone;
    hashtable index;
    htInit(&index, string, int32, 512);
    bool ret = recordList(&theirs, other) && recordList(&ours, imp->db);
    foreach (sarray, idx, RunPrint, run, ours) {
        htInsert(&index, string, run.uid, int32, idx);
    }

    importCategories(imp, other);
    setStage(imp, IMPORTSTAGE_Runs, saSize(theirs));
    for (int32 i = 0; ret && i < saSize(theirs) && !stopped(imp); i++) {
        RunPrint* run  = &theirs.a[i];
        RunPrint* mine = NULL;
        int32 idx;
        if (htFind(index, string, run->uid, int32, &idx))
            mine = &ours.a[idx];
        int64 runid = mine && strEq(mine->print, run->print) ? mine->runid : importOne(imp, path, run, mine);
        if (runid > 0)
            copyRunFolder(imp, other, run->runid, runid);
        else
            imp->partly = true;
        atomicFetchAdd(int32, &imp->job->done, 1, AcqRel);
    }
    htDestroy(&index);
    recordListDestroy(&theirs);
    recordListDestroy(&ours);
    return ret;
}

// subspace-v8.db and subspace-v8-2.db are from before an upgrade, and have nothing that is new
static bool isUpgradeCopy(strref name)
{
    static const char start[] = "subspace-v";
    uint32 pos = sizeof(start) - 1, len = strLen(name);
    if (!strBeginsWith(name, (strref)start) || !isdigit(strGetChar(name, pos)))
        return false;
    while (pos < len && (isdigit(strGetChar(name, pos)) || strGetChar(name, pos) == '-')) pos++;
    return len - pos == 3 && strEndsWith(name, _S".db");
}

// The database of a copy of Subspace first, then what a program that synchronizes has made of it when it
// was changed in two places. They all give it other names, which begin the same.
static void listDbs(sa_string* out, strref dir, bool same)
{
    FSSearchIter iter;
    string path = 0;
    saInit(out, string, 4);
    pathJoin(&path, dir, DB_FILENAME);
    if (!same && fsIsFile(path))
        saPush(out, strref, DB_FILENAME);
    if (fsIsDir(dir)) {
        if (fsSearchInit(&iter, dir, _S"subspace*.db", false)) {
            while (fsSearchValid(&iter)) {
                if (iter.type == FS_File && !strEqi(iter.name, DB_FILENAME) && !isUpgradeCopy(iter.name))
                    saPush(out, string, iter.name);
                fsSearchNext(&iter);
            }
        }
        fsSearchFinish(&iter);
    }
    strDestroy(&path);
}

static void dropTemp(strref temp)
{
    static const char* const ends[] = { "", "-wal", "-shm" };
    string path = 0;
    for (int i = 0; i < 3; i++) {
        strConcat(&path, temp, (strref)ends[i]);
        if (fsExist(path))
            fsDelete(path);
    }
    strDestroy(&path);
}

// @return false if nothing more should be done
static bool importDb(Import* imp, strref dir, strref name)
{
    string from = 0, temp = 0, wal = 0, walto = 0;
    bool newer  = false;
    strConcat(&temp, imp->self->ss->basedir, TEMP_DB);
    dropTemp(temp);
    pathJoin(&from, dir, name);
    // what was changed last is in the other one
    strConcat(&wal, from, _S"-wal");
    strConcat(&walto, temp, _S"-wal");

    logFmt(Info, _S"Import: Reading ${string}", stvar(string, from));
    sqlite3* other = NULL;
    if (copyFile(from, temp) && (!fsExist(wal) || copyFile(wal, walto)))
        other = recordOpenOther(temp, &newer);
    if (newer)
        imp->job->result = IMPORT_Newer;
    else if (!other || !importRuns(imp, other, temp))
        imp->partly = true;
    if (other)
        sqlite3_close(other);
    dropTemp(temp);
    strDestroy(&from);
    strDestroy(&temp);
    strDestroy(&wal);
    strDestroy(&walto);
    return !newer;
}

/* ---------- Settings ---------- */

// A path from Windows, which leads nowhere elsewhere
static bool isForeign(strref path)
{
#ifdef _PLATFORM_WIN
    return false;
#else
    char sep = strGetChar(path, 2);
    return isalpha((uint8)strGetChar(path, 0)) && strGetChar(path, 1) == ':' && (sep == '/' || sep == '\\');
#endif
}

// Paths in the other folder become the same in this one
static void movePaths(SSDNode* node, strref from, strref to)
{
    string path = 0;
    sa_string keys;
    saInit(&keys, string, 32);
    foreach (ssd, iter, idx, key, val, node) {
        saPush(&keys, strref, key);
    }
    foreach (sarray, kidx, string, key, keys) {
        SSDNode* child = ssdSubtree(node, key, SSD_Create_None);
        if (child) {
            movePaths(child, from, to);
        } else if (ssdStringOut(node, key, &path)) {
            pathFromPlatform(&path, path);
            if (isForeign(path)) {
                ssdRemove(node, key);
            } else if (pathIsInside(path, from)) {
                strSubStrI(&path, (int32)strLen(from), strEnd);
                strPrepend(to, &path);
                ssdSet(node, key, true, stvar(string, path));
            }
        }
        objRelease(&child);
    }
    saDestroy(&keys);
    strDestroy(&path);
}

static void keepBackupSettings(SSDNode* settings)
{
    string path = 0;
    SSDNode* now = ssdCreateHashtable();
    for (int i = 0; i < sizeof(kept) / sizeof(kept[0]); i++) {
        stvar val = { 0 };
        strConcat(&path, _S"backup/", (strref)kept[i]);
        if (ssdGet(settings, path, &val))
            ssdSet(now, (strref)kept[i], true, val);
        stvarDestroy(&val);
    }
    ssdRemove(settings, _S"backup");
    ssdGraft(settings, _S"backup", now, NULL);
    objRelease(&now);
    strDestroy(&path);
}

static bool copySettings(Import* imp)
{
    string path = 0, exe = 0;
    strConcat(&path, imp->job->dir, SETTINGS_FILENAME);
    if (!fsExist(path)) {
        strDestroy(&path);
        return true;
    }

    SSDNode* settings = bkReadJson(path);
    bool ret          = settings != NULL;
    if (ret) {
        keepBackupSettings(settings);
        ssdRemove(settings, _S"ui/firstrun");
        ssdRemove(settings, _S"ui/syncfolder");
        movePaths(settings, imp->job->dir, imp->self->ss->basedir);
        // it may be from another computer
        if (ssdStringOut(settings, _S"ftl/exe", &exe) && !fsIsFile(exe))
            ssdRemove(settings, _S"ftl/exe");
        strConcat(&path, imp->self->ss->basedir, IMPORTED_FILENAME);
        ret = bkWriteJson(path, settings);

        imp->job->settings = ret;
    }
    if (!ret)
        logStr(Error, _S"Import: Can't take over the settings");
    objRelease(&settings);
    strDestroy(&path);
    strDestroy(&exe);
    return ret;
}

void importSettings(Subspace* ss)
{
    if (!vfsIsFile(ss->fs, IMPORTED_FILENAME))
        return;
    if (vfsIsFile(ss->fs, SETTINGS_FILENAME))
        vfsDelete(ss->fs, SETTINGS_FILENAME);
    vfsRename(ss->fs, IMPORTED_FILENAME, SETTINGS_FILENAME);
}

/* ---------- All of it ---------- */

bool importPossible(strref dir)
{
    string path = 0;
    bool ret    = false;
    static const strref names[] = { SETTINGS_FILENAME, DBDIR_FILENAME, RUNDIR_FILENAME };
    for (int i = 0; !ret && i < sizeof(names) / sizeof(names[0]); i++) {
        strConcat(&path, dir, names[i]);
        ret = fsExist(path);
    }
    strDestroy(&path);
    return ret;
}

static void copyFolder(Import* imp, strref name, bool both)
{
    string from = 0, to = 0;
    strConcat(&from, imp->job->dir, name);
    strConcat(&to, imp->self->ss->basedir, name);
    if (!stopped(imp))
        copyTree(imp, from, to, both, true);
    strDestroy(&from);
    strDestroy(&to);
}

static bool hasRuns(sqlite3* db)
{
    sqlite3_stmt* s = NULL;
    bool ret        = sqlite3_prepare_v2(db, "SELECT 1 FROM runs LIMIT 1", -1, &s, NULL) != SQLITE_OK ||
        sqlite3_step(s) != SQLITE_DONE;
    sqlite3_finalize(s);
    return ret;
}

void importRun(Backup* self, ImportJob* job)
{
    Import imp = { .self = self, .job = job, .same = pathIsSame(job->dir, self->ss->basedir) };
    string dir = 0;
    job->result = IMPORT_Done;
    if (!importPossible(job->dir))
        job->result = IMPORT_Nothing;
    else if (restorePlaying(self->ss))
        job->result = IMPORT_Playing;
    else if (!imp.same && folderInUse(job->dir))
        job->result = IMPORT_InUse;
    if (job->result != IMPORT_Done)
        return;

    imp.db = recordOpenDb(self->ss);
    if (!imp.db) {
        job->result = IMPORT_Failed;
        return;
    }
    logFmt(Notice, _S"Import: From ${string}", stvar(string, job->dir));
    saInit(&imp.changed, int64, 64);
    imp.fresh = !hasRuns(imp.db);

    sa_string dbs;
    strConcat(&dir, job->dir, DBDIR_FILENAME);
    listDbs(&dbs, dir, imp.same);
    bool ok = true;
    foreach (sarray, idx, string, name, dbs) {
        ok = ok && !stopped(&imp) && importDb(&imp, dir, name);
    }
    saDestroy(&dbs);

    if (ok && !imp.same)
        copyFolder(&imp, SCREENSHOTDIR_FILENAME, true);
    if (ok && !imp.same && job->all) {
        copyFolder(&imp, MODS_DIR, false);
        copyFolder(&imp, SAVEDIR_FILENAME, false);
        if (!stopped(&imp) && !copySettings(&imp))
            imp.partly = true;
    }

    if (job->result == IMPORT_Done) {
        if (stopped(&imp))
            job->result = IMPORT_Cancelled;
        else if (imp.partly)
            job->result = IMPORT_Partly;
    }
    logFmt(Notice,
           _S"Import: Runs: ${int}, files: ${int}, result ${int}",
           stvar(int32, job->runs),
           stvar(int32, job->files),
           stvar(int32, job->result));
    if (saSize(imp.changed) > 0)
        syncShowChanged(self, imp.changed);
    saDestroy(&imp.changed);
    sqlite3_close(imp.db);
    strDestroy(&dir);
}

void ImportJob_destroy(_In_ ImportJob* self)
{
    // Autogen begins -----
    strDestroy(&self->dir);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "backup/import.auto.inc"
// clang-format on
// Autogen ends -------
