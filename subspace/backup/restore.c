#include "restore.h"
#include <cx/format.h>
#include <cx/log.h>
#include <cx/time.h>
#include <sqlite3.h>
#include "backup/backup_private.h"
#include "backup/record.h"
#include "backup/savegame.h"
#include "feature/featureregistry.h"
#include "gamemgr/gameinst.h"
#include "gamemgr/gamemgr.h"
#include "run/runinfo.h"
#include "ui/subspaceui.h"

bool restorePlaying(Subspace* ss)
{
    string exe = 0;
    bool ret   = gmgrIsPlaying(ss->gmgr);
    // Windows keeps others from writing to a program that runs
    if (!ret && ssdStringOut(ss->settings, _S"ftl/exe", &exe) && !strEmpty(exe))
        ret = fileInUse(exe);
    strDestroy(&exe);
    return ret;
}

/* ---------- What there is ---------- */

static void readProfile(BackupState* state, Buffer data)
{
    ProfileInfo profile;
    profileRead(&profile, data);
    state->unlocked     = profile.ships;
    state->achievements = profile.achievements;
}

static void readSave(BackupState* state, Buffer data)
{
    SaveGameInfo save;
    state->hasrun = data != NULL;
    if (savegameRead(&save, data)) {
        strDup(&state->shiptype, save.shipType);
        strDup(&state->shipname, save.shipName);
        state->sector  = save.sector;
        state->beacons = save.beacons;
        savegameDestroy(&save);
    }
}

BackupState* bkReadState(Backup* self, strref path)
{
    PackFile files[] = {
        { .name = _S"ae_prof.sav" },
        { .name = _S"prof.sav" },
        { .name = _S"continue.sav" },
    };
    SSDNode* info = packRead(path, files, 3);
    if (!info)
        return NULL;

    BackupState* state = backupstateCreate();
    strDup(&state->path, path);
    ssdStringOut(info, _S"id", &state->id);
    ssdStringOut(info, _S"install", &state->install);
    ssdStringOut(info, _S"sync", &state->content);
    ssdStringOut(info, _S"run/id", &state->run);
    state->time       = ssdVal(int64, info, _S"time", 0);
    state->status     = ssdVal(int32, info, _S"run/status", RUNSTATUS_None);
    state->foreign    = !strEq(state->install, self->install);
    withReadLock (&self->lock) {
        foreach (sarray, idx, SyncComputer*, computer, self->computers) {
            if (strEq(computer->install, state->install))
                strDup(&state->computer, computer->name);
        }
    }
    state->parts      = partsCreate();
    partsMerge(state->parts, info, _S"parts");
    state->replaced   = ssdVal(bool, info, _S"replaced", false);
    state->hasprofile = files[0].data || files[1].data;
    readProfile(state, files[0].data);
    state->saved      = files[2].time;
    readSave(state, files[2].data);

    packFilesDestroy(files, 3);
    objRelease(&info);
    return state;
}

// The result of a run in the history, or -1 if it isn't there
// @param later Receives whether another one was started after it
static int32 runResult(sqlite3* db, strref uid, bool* later)
{
    sqlite3_stmt* s = NULL;
    int32 ret       = -1;
    if (db && !strEmpty(uid) &&
        sqlite3_prepare_v2(db,
                           "SELECT result, EXISTS (SELECT 1 FROM runs n WHERE n.start > r.start) FROM runs r WHERE uid = ? AND uid <> ''",
                           -1,
                           &s,
                           NULL) == SQLITE_OK) {
        sqlite3_bind_text(s, 1, strC(uid), -1, SQLITE_TRANSIENT);
        if (sqlite3_step(s) == SQLITE_ROW) {
            ret = sqlite3_column_int(s, 0);
            if (later)
                *later = sqlite3_column_int(s, 1) != 0;
        }
    }
    sqlite3_finalize(s);
    return ret;
}

static void listStates(Backup* self, BackupList* list, sqlite3* db)
{
    string root = 0, dir = 0, path = 0;
    sa_string installs, sets, names;
    sa_int64 times;

    strConcat(&root, self->root, _S"/states");
    bkListDirs(&installs, root);
    foreach (sarray, iidx, string, install, installs) {
        pathJoin(&dir, root, install);
        bkListDirs(&sets, dir);
        foreach (sarray, sidx, string, set, sets) {
            strNConcat(&dir, root, _S"/", install, _S"/", set);
            bkListDated(&names, &times, dir);
            foreach (sarray, nidx, string, name, names) {
                pathJoin(&path, dir, name);
                BackupState* state = bkReadState(self, path);
                if (!state)
                    continue;
                state->result = max(runResult(db, state->run, NULL), RUN_Active);

                int32 at = 0;
                while (at < saSize(list->states) && list->states.a[at]->time > state->time) at++;
                saInsert(&list->states, at, object, state);
                objRelease(&state);
            }
            saDestroy(&names);
            saDestroy(&times);
        }
        saDestroy(&sets);
    }
    saDestroy(&installs);
    strDestroy(&root);
    strDestroy(&dir);
    strDestroy(&path);
}

// Finds the most complete record of a run, and reads it
static bool readRecord(Backup* self, Buffer* out, string* path, strref uid)
{
    string dir = 0, file = 0;
    sa_string names;
    int64 rows = -1, time = 0;

    strNConcat(&dir, self->root, _S"/runs/", uid);
    bkListFiles(&names, dir, _S"", _S".zip");
    foreach (sarray, idx, string, name, names) {
        pathJoin(&file, dir, name);
        PackFile data  = { .name = _S"run.db" };
        SSDNode* info  = packRead(file, &data, 1);
        int64 thisrows = info ? ssdVal(int64, info, _S"rows", 0) : -1;
        int64 thistime = info ? ssdVal(int64, info, _S"time", 0) : 0;
        if (data.data && (thisrows > rows || (thisrows == rows && thistime > time))) {
            bufDestroy(out);
            *out      = data.data;
            data.data = NULL;
            rows      = thisrows;
            time      = thistime;
            strDup(path, file);
        }
        packFilesDestroy(&data, 1);
        objRelease(&info);
    }
    saDestroy(&names);
    strDestroy(&dir);
    strDestroy(&file);
    return *out != NULL;
}

static bool wasDeleted(Backup* self, sa_string installs, strref uid)
{
    string path = 0;
    bool ret    = false;
    foreach (sarray, idx, string, install, installs) {
        strNConcat(&path, self->root, _S"/deleted/", install, _S"/", uid, _S".json");
        ret = ret || fsExist(path);
    }
    strDestroy(&path);
    return ret;
}

static void listRuns(Backup* self, BackupList* list, sqlite3* db)
{
    string dir = 0;
    sa_string uids, installs;
    strConcat(&dir, self->root, _S"/runs");
    bkListDirs(&uids, dir);
    strConcat(&dir, self->root, _S"/deleted");
    bkListDirs(&installs, dir);

    foreach (sarray, idx, string, uid, uids) {
        if (recordExists(db, uid))
            continue;
        Buffer data    = NULL;
        BackupRun* run = backuprunCreate();
        if (readRecord(self, &data, &run->path, uid) && recordDescribe(run, data) && strEq(run->uid, uid)) {
            run->deleted = wasDeleted(self, installs, uid);
            int32 at     = 0;
            while (at < saSize(list->runs) && list->runs.a[at]->start > run->start) at++;
            saInsert(&list->runs, at, object, run);
        }
        bufDestroy(&data);
        objRelease(&run);
    }
    saDestroy(&uids);
    saDestroy(&installs);
    strDestroy(&dir);
}

BackupList* restoreList(Backup* self)
{
    BackupList* list = backuplistCreate();
    SaveFiles where;
    PackFile files[3] = { 0 };

    list->nosaves = !bkFindSaves(self, &where);
    if (!list->nosaves) {
        bkReadLive(files, &where, restorePlaying(self->ss), false);
        list->current->hasprofile = files[0].data != NULL;
        readProfile(list->current, files[0].data);
        readSave(list->current, files[1].data);
        packFilesDestroy(files, 3);
    }
    saveFilesDestroy(&where);

    list->nofolder = !bkOpenFolder(self);
    if (!list->nofolder) {
        sqlite3* db = recordOpenDb(self->ss);
        listStates(self, list, db);
        if (db)
            listRuns(self, list, db);
        sqlite3_close(db);
    }
    return list;
}

/* ---------- Files ---------- */

// Puts a file in the place of another, which stays if that fails
bool bkPutFile(strref path, const PackFile* file)
{
    string temp = 0, old = 0;
    strConcat(&temp, path, _S".subspace-new");
    strConcat(&old, path, _S".subspace-old");

    FSFile* f = fsOpen(temp, FS_Overwrite);
    bool ret  = f && fsWrite(f, file->data->data, bufLen(file->data), NULL) && fsFlush(f);
    if (f)
        fileClose(&f);
    // when a saved game was made tells how much of the run's history belongs to it
    ret = ret && fsSetTimes(temp, file->time, clockWall());
    if (ret) {
        if (fsExist(old))
            fsDelete(old);
        bool had = fsExist(path);
        ret      = (!had || fsRename(path, old)) && fsRename(temp, path);
        if (!ret && had && !fsExist(path))
            fsRename(old, path);
        if (ret && had)
            fsDelete(old);
    }
    if (!ret) {
        logFmt(Error, _S"Backup: Can't write ${string}", stvar(strref, path));
        if (fsExist(temp))
            fsDelete(temp);
    }
    strDestroy(&temp);
    strDestroy(&old);
    return ret;
}

static bool sameData(Buffer a, Buffer b)
{
    return bufLen(a) == bufLen(b) && (!a || !b || memcmp(a->data, b->data, bufLen(a)) == 0);
}

bool bkKeepCurrent(Backup* self, const SaveFiles* where, Buffer profile, Buffer save)
{
    PackFile live[3];
    bool ret  = bkReadLive(live, where, false, false);
    bool lost = (profile && live[0].data && !sameData(profile, live[0].data)) ||
        (save && live[1].data && !sameData(save, live[1].data));
    packFilesDestroy(live, 3);
    return ret && (!lost || bkWriteState(self, BACKUP_Replaced, NULL, false, NULL));
}

bool bkPutSave(const SaveFiles* where, const PackFile* save, const PackFile* extra)
{
    string path = 0;
    strConcat(&path, where->save, _S".subspace");
    bool ret = true;
    if (extra->data)
        ret = bkPutFile(path, extra);
    else if (fsExist(path))
        fsDelete(path);   // it belongs to the other one
    ret = ret && bkPutFile(where->save, save);
    strDestroy(&path);
    return ret;
}

bool bkPutProfile(const SaveFiles* where, const PackFile* profile, const PackFile* older)
{
    string path = 0;
    bool ret    = true;
    pathJoin(&path, where->folder, profile->name);
    if (profile->data) {
        ret = bkPutFile(path, profile);
    } else {
        // FTL doesn't look at this one if it has the other
        string other = 0;
        pathJoin(&other, where->folder, older->name);
        ret = bkPutFile(other, older) && (!fsExist(path) || fsDelete(path));
        strDestroy(&other);
    }
    strDestroy(&path);
    return ret;
}

// @return RestoreResult
static int32 restoreRun(Backup* self, strref uid)
{
    string path = 0, name = 0;
    Buffer data = NULL;
    int32 ret   = RESTORE_Damaged;
    if (readRecord(self, &data, &path, uid)) {
        pathFilename(&name, path);
        bool own = strBeginsWith(name, self->install);
        ret      = recordImport(self->ss, data, 0, NULL, own) > 0 ? RESTORE_Done : RESTORE_Failed;
    }
    strDestroy(&name);
    if (ret == RESTORE_Done) {
        // It is newer than the marks that say that it was deleted. Without a print it's written again.
        string key     = 0;
        SSDNode* parts = partsCreate();
        SSDNode* info  = packInfo(path);
        partsMerge(parts, info, _S"parts");
        syncMarksOf(self, parts, uid);
        bkLoadIndex(self);
        bkRunPath(&key, uid, NULL);
        ssdRemove(self->index, key);
        bkRunPath(&key, uid, _S"parts");
        partsStore(self->index, key, parts);
        self->unfinished = true;
        objRelease(&parts);
        objRelease(&info);
        strDestroy(&key);
        logFmt(Info, _S"Backup: Restored a run from ${string}", stvar(string, path));
    }
    bufDestroy(&data);
    strDestroy(&path);
    return ret;
}

int32 restoreState(Backup* self, BackupState* state, bool profile, bool run)
{
    SaveFiles where;
    PackFile files[] = {
        { .name = _S"ae_prof.sav" },
        { .name = _S"prof.sav" },
        { .name = _S"continue.sav" },
        { .name = _S"continue.sav.subspace" },
    };
    int32 ret     = RESTORE_Done;
    SSDNode* info = NULL;
    bool known    = bkFindSaves(self, &where);

    if (!known) {
        ret = RESTORE_NoSaves;
        goto out;
    }
    info = packRead(state->path, files, 4);
    if (!info || (profile && !files[0].data && !files[1].data) || (run && !files[2].data)) {
        ret = RESTORE_Damaged;
        goto out;
    }
    if (restorePlaying(self->ss)) {
        ret = RESTORE_Playing;
        goto out;
    }
    if (!bkOpenFolder(self) ||
        !bkKeepCurrent(self,
                     &where,
                     !profile          ? NULL :
                         files[0].data ? files[0].data :
                                         files[1].data,
                     run ? files[2].data : NULL)) {
        ret = RESTORE_NotKept;
        goto out;
    }

    if (!fsIsDir(where.folder))
        fsCreateAll(where.folder);
    if ((profile && !bkPutProfile(&where, &files[0], &files[1])) ||
        (run && !bkPutSave(&where, &files[2], &files[3]))) {
        ret = RESTORE_Failed;
        goto out;
    }
    logFmt(Notice,
           _S"Backup: Restored ${string} from ${string}",
           stvar(strref, profile && run ? _S"the profile and the saved game" :
                     run                ? _S"the saved game" :
                                          _S"the profile"),
           stvar(string, state->path));

    // the game continues with the history of the run, or with a copy of it
    if (run && !strEmpty(state->run)) {
        sqlite3* db  = recordOpenDb(self->ss);
        bool missing = db && !recordExists(db, state->run);
        if (missing && restoreRun(self, state->run) == RESTORE_Done)
            bkDeletedRuns(self, db);
        sqlite3_close(db);
    }

    // the latest state is this one now, and it has all that was in the other
    if (run && (profile || !state->hasprofile))
        partsMerge(self->known, state->parts, NULL);
    bkWriteState(self, BACKUP_Restored, NULL, false, run ? state->run : NULL);
    restoreFindLost(self, NULL, false);

out:
    packFilesDestroy(files, 4);
    objRelease(&info);
    saveFilesDestroy(&where);
    return ret;
}

int32 restoreRuns(Backup* self, sa_BackupRun runs, _Out_ int32* count)
{
    int32 ret = RESTORE_Done;
    *count    = 0;
    if (restorePlaying(self->ss))
        return RESTORE_Playing;
    if (!bkOpenFolder(self))
        return RESTORE_Damaged;

    sqlite3* db = recordOpenDb(self->ss);
    if (!db)
        return RESTORE_Failed;
    foreach (sarray, idx, BackupRun*, run, runs) {
        if (recordExists(db, run->uid))
            continue;
        int32 result = restoreRun(self, run->uid);
        if (result == RESTORE_Done)
            (*count)++;
        else
            ret = result;
    }
    bkDeletedRuns(self, db);
    sqlite3_close(db);
    return ret;
}

bool restoreForPractice(Backup* self, BackupState* state, _Inout_ string* path)
{
    SaveFiles where  = { 0 };
    PackFile files[] = {
        { .name = _S"continue.sav" },
        { .name = _S"continue.sav.subspace" },
    };
    SSDNode* info = packRead(state->path, files, 2);
    bool ret      = files[0].data != NULL;
    if (ret) {
        // it stays there, as practice mode can go back to it
        strConcat(&where.folder, self->ss->basedir, CACHE_DIR);
        pathJoin(&where.save, where.folder, _S"practice.sav");
        ret = (fsIsDir(where.folder) || fsCreateAll(where.folder)) && bkPutSave(&where, &files[0], &files[1]);
        strDup(path, where.save);
    }
    packFilesDestroy(files, 2);
    objRelease(&info);
    saveFilesDestroy(&where);
    return ret;
}

/* ---------- A run whose saved game is gone ---------- */

// Whether a state is from the last run that was played, and that run is known not to have ended
static bool isLastRun(Backup* self, GameInst* inst, BackupState* state)
{
    bool ret     = true;
    RunInfo* run = NULL;
    if (inst) {
        withReadLock (&inst->lock) {
            run = objAcquire(inst->lastRun);
        }
    }

    sqlite3* db  = recordOpenDb(self->ss);
    bool later   = false;
    int32 result = runResult(db, state->run, &later);
    if (result > RUN_Active || later || (!run && result < 0))
        ret = false;

    if (run) {
        withReadLock (&run->lock) {
            ret = ret && run->result == RUN_Active && strEq(run->shipName, state->shipname) && strEq(run->shipType, state->shiptype);
        }
        if (ret && result >= 0 && run->runid > 0) {
            // there may be several with that name
            sqlite3_stmt* s = NULL;
            if (sqlite3_prepare_v2(db, "SELECT 1 FROM runs WHERE runid = ? AND uid = ?", -1, &s, NULL) == SQLITE_OK) {
                sqlite3_bind_int64(s, 1, run->runid);
                sqlite3_bind_text(s, 2, strC(state->run), -1, SQLITE_TRANSIENT);
                ret = sqlite3_step(s) == SQLITE_ROW;
            }
            sqlite3_finalize(s);
        }
    }
    sqlite3_close(db);
    objRelease(&run);
    return ret;
}

static BackupState* lastSaved(Backup* self)
{
    string path        = 0;
    BackupState* state = NULL;
    sa_string names;
    sa_int64 times;
    bkListDated(&names, &times, self->laststate);
    for (int32 i = saSize(names) - 1; i >= 0 && !state; i--) {
        pathJoin(&path, self->laststate, names.a[i]);
        SSDNode* info = packInfo(path);
        if (info && ssdVal(int32, info, _S"run/status", RUNSTATUS_None) == RUNSTATUS_Saved)
            state = bkReadState(self, path);
        objRelease(&info);
    }
    saDestroy(&names);
    saDestroy(&times);
    strDestroy(&path);
    return state;
}

void restoreFindLost(Backup* self, GameInst* inst, bool crashed)
{
    string forgotten = 0;
    bool changed     = false;
    BackupState* state = NULL;
    // without the run tracker, nobody knows whether the run has ended
    if (self->status == RUNSTATUS_Missing && fregIsEnabled(self->ss->freg, _S"RunTracker"))
        state = lastSaved(self);
    if (state) {
        ssdStringOut(self->ss->settings, SETTING_FORGOTTEN, &forgotten);
        if (strEq(forgotten, state->id) || !isLastRun(self, inst, state))
            objRelease(&state);
    }

    withWriteLock (&self->lock) {
        changed = !state != !self->offer || (state && !strEq(state->id, self->offer->id));
        // looking at it again doesn't tell that it wasn't a crash
        crashed       = state && (crashed || (!changed && self->crashed));
        changed       = changed || crashed != self->crashed;
        self->crashed = crashed;
        objRelease(&self->offer);
        self->offer = state;
    }
    strDestroy(&forgotten);
    if (changed)
        ssuiUpdateMain(self->ss->ui, NULL);
}
