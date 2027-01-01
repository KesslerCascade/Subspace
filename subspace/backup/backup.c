// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "backup/backup.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/platform/os.h>
#include <cx/taskqueue.h>
#include <cx/time.h>
#include "backup/backup_private.h"
#include "backup/record.h"
#include "backup/restore.h"
#include "backup/retention.h"
#include "backup/savegame.h"
#include "db/schema.h"
#include "feature/featureregistry.h"
#include "feature/quantumslipstream/quantumslipstream.h"
#include "gamemgr/gameinst.h"
#include "run/runinfo.h"
#include "ui/subspaceui.h"
#include "util/syncfolder.h"
#include "util/uniqueid.h"
#include <sqlite3.h>

#define DEFAULT_DIR _S"/backup"
#define CACHE_INDEX _S"/cache/backup.json"
#define CACHE_DB    _S"/cache/backup.db"

#define SETTING_ENABLED _S"backup/enabled"
#define SETTING_SYNC    _S"backup/sync"
#define SETTING_RUNFILES _S"backup/syncrunfiles"
#define SETTING_PICTURES _S"backup/syncscreenshots"
#define SETTING_KNOWN   _S"backup/known/"
#define SETTING_FOLDER  _S"backup/folder"
#define SETTING_NAME    _S"backup/name/"   // for each installation, as several computers can share the settings
#define SETTING_LAST    _S"backup/last"
#define SETTING_DELETED _S"backup/deleted"
#define SETTING_SAVES   _S"backup/saves"   // where FTL last had its files

#define SAVE_INTERVAL timeS(5 * 60)        // between states while playing
#define EDIT_DELAY    timeS(60)            // after the last edit of a run
#define COPY_INTERVAL timeS(7 * 24 * 60 * 60)
#define DELETED_KEPT  timeS(30 * 24 * 60 * 60LL)
#define REPLACED_KEPT timeS(30 * 24 * 60 * 60LL)
#define LOOK_INTERVAL timeS(60)            // for something from other computers
#define SETTLE        timeS(1)             // FTL may still be writing
#define STOP_RECORDS  timeS(3)             // how long the end of the program waits for the runs
#define STOP_WAIT     timeS(30)

#define READ_TRIES 20
#define READ_RETRY timeMS(100)

#define MAX_PROFILE (16 * 1024 * 1024)

_objfactory_guaranteed Backup* Backup_create(Subspace* ss)
{
    Backup* self;
    self = objInstCreate(Backup);

    self->ss = ss;

    objInstInit(self);
    self->last   = ssdVal(int64, ss->settings, SETTING_LAST, 0);
    self->result = self->last > 0 ? BACKUPRES_Good : BACKUPRES_None;
    uniqueidInstall(&self->install, ss);
    return self;
}

_objinit_guaranteed bool Backup_init(_In_ Backup* self)
{
    TaskQueueConfig conf;
    tqPresetSingle(&conf);
    self->queue = tqCreate(_S"Backup", &conf);
    if (self->queue)
        tqStart(self->queue);
    // Autogen begins -----
    eventInit(&self->wake);
    eventInit(&self->stopped);
    rwlockInit(&self->lock);
    saInit(&self->computers, object, 1);
    return true;
    // Autogen ends -------
}

bool bkStopping(Backup* self)
{
    return atomicLoad(bool, &self->stopping, Acquire);
}

static void setResult(Backup* self, int32 result)
{
    withWriteLock (&self->lock) {
        self->result = result;
        if (result == BACKUPRES_Good) {
            self->last = clockWall();
            ssdSet(self->ss->settings, SETTING_LAST, true, stvar(int64, self->last));
        }
    }
    if (!bkStopping(self))
        ssuiUpdateSettings(self->ss->ui, _S"backup");
}

SSDNode* bkMakeInfo(Backup* self, strref kind, strref uid, int64 now)
{
    string path   = 0;
    int64 counter = 0;
    SSDNode* info = ssdCreateHashtable();
    ssdSet(info, _S"format", true, stvar(int32, BACKUP_FORMAT));
    ssdSet(info, _S"kind", true, stvar(strref, kind));
    ssdSet(info, _S"id", true, stvar(strref, uid));
    ssdSet(info, _S"install", true, stvar(string, self->install));
    ssdSet(info, _S"time", true, stvar(int64, now));

    // this goes up with everything that an installation writes
    strConcat(&path, _S"backup/counter/", self->install);
    ssdLockedTransaction(self->ss->settings)
    {
        counter = ssdVal(int64, self->ss->settings, path, 0) + 1;
        ssdSet(self->ss->settings, path, true, stvar(int64, counter));
    }
    ssdSet(info, _S"counter", true, stvar(int64, counter));
    strDestroy(&path);
    return info;
}

/* ---------- States ---------- */

// Reads something that FTL may be writing, until it holds still
// @return false if it's there, but can't be read. If it isn't there, out is NULL.
static bool readLive(Buffer* out, int64* time, strref path, bool expected)
{
    for (int i = 0; i < READ_TRIES; i++) {
        FSStat stat = { 0 };
        if (fsStat(path, &stat) != FS_File) {
            // FTL deletes both files for a moment when it writes them
            if (!expected && i >= 2)
                return true;
        } else if (stat.size > 0 && bkReadFile(out, path, MAX_PROFILE, time)) {
            FSStat after = { 0 };
            if (fsStat(path, &after) == FS_File && after.modified == *time && after.size == bufLen(*out))
                return true;
        }
        bufDestroy(out);
        osSleep(READ_RETRY);
    }
    return !fsExist(path);
}

void saveFilesDestroy(SaveFiles* files)
{
    strDestroy(&files->save);
    strDestroy(&files->folder);
}

// What the place of FTL's files depends on. If it's something else now, they are somewhere else.
static void savesKey(Backup* self, string* out)
{
    string exe = 0, override = 0;
    ssdStringOut(self->ss->settings, _S"ftl/exe", &exe);
    ssdStringOut(self->ss->settings, _S"ftl/saveoverride", &override);
    strNConcat(out, exe, _S"|", override);
    strDestroy(&exe);
    strDestroy(&override);
}

bool bkFindSaves(Backup* self, SaveFiles* out)
{
    SSDNode* settings = self->ss->settings;
    string override = 0, key = 0, known = 0;
    *out            = (SaveFiles) { 0 };
    ssdStringOut(settings, _S"ftl/saveoverride", &override);

    if (strEmpty(override)) {
        // only FTL knows
        savesKey(self, &key);
        ssdStringOut(settings, SETTING_SAVES "/for", &known);
        if (strEq(key, known)) {
            ssdStringOut(settings, SETTING_SAVES "/save", &out->save);
            ssdStringOut(settings, SETTING_SAVES "/folder", &out->folder);
        }
    } else {
        if (strEq(override, SAVEOVERRIDE_SUBSPACE)) {
            strConcat(&out->folder, self->ss->basedir, SAVEDIR_FILENAME);
        } else if (strEq(override, SAVEOVERRIDE_USER)) {
            ssdStringOut(settings, _S"ftl/exe", &out->folder);
            pathParent(&out->folder, out->folder);
            pathJoin(&out->folder, out->folder, _S"user");
        } else {
            pathMakeAbsolute(&out->folder, override);
        }
        pathJoin(&out->save, out->folder, _S"continue.sav");
    }
    strDestroy(&override);
    strDestroy(&key);
    strDestroy(&known);
    return !strEmpty(out->save) && !strEmpty(out->folder);
}

// Different copies of FTL may have a profile each. This is what names the one in a folder.
static void setPath(string* out, strref folder)
{
    string path = 0, hash = 0;
    strDup(&path, folder);
    strLower(&path);
    packHash(&hash, (const uint8*)strC(path), strLen(path));
    strSubStrI(&hash, 0, 16);
    strConcat(out, _S"backup/sets/", hash);
    strDestroy(&path);
    strDestroy(&hash);
}

static void saveSet(Backup* self, string* out, strref folder)
{
    string path = 0;
    setPath(&path, folder);
    ssdLockedTransaction(self->ss->settings)
    {
        if (!ssdStringOut(self->ss->settings, path, out) || strEmpty(*out)) {
            int32 count = ssdCount(self->ss->settings, _S"backup/sets", false);
            if (count > 0)
                strFormat(out, _S"other${int}", stvar(int32, count + 1));
            else
                strDup(out, _S"main");
            ssdSet(self->ss->settings, path, true, stvar(string, *out));
        }
    }
    strDestroy(&path);
}

void bkMoveSet(Backup* self, strref from, strref to)
{
    string set = 0, path = 0;
    saveSet(self, &set, from);
    setPath(&path, to);
    ssdSet(self->ss->settings, path, true, stvar(string, set));
    strDestroy(&set);
    strDestroy(&path);
}

// @param exists Whether there is a saved game
// @param over Whether the run it's from has ended
// @param played Whether a run was played since FTL was last at the menu
// @param last How the run stood in the last state
static int32 runStatus(int32 reason, bool exists, bool over, bool played, int32 last)
{
    if (over)
        return RUNSTATUS_None;
    if (exists)
        return RUNSTATUS_Saved;
    // FTL deletes the saved game before the menu if the run has ended. If it's missing otherwise,
    // nobody has seen the run end.
    if (played)
        return reason == BACKUP_Menu ? RUNSTATUS_None : RUNSTATUS_Missing;
    return last == RUNSTATUS_None ? RUNSTATUS_None : RUNSTATUS_Missing;
}

void bkContent(string* out, strref profile, strref save)
{
    string text = 0;
    if (strEmpty(profile) && strEmpty(save)) {
        strClear(out);
        return;
    }
    strNConcat(&text, profile, _S"|", save);
    packHash(out, (const uint8*)strC(text), strLen(text));
    strDestroy(&text);
}

static void knownPath(Backup* self, string* out)
{
    strNConcat(out, SETTING_KNOWN, self->install, _S"/", self->set);
}

void bkSaveKnown(Backup* self, strref content, strref profile)
{
    string path = 0;
    SSDNode* tree = ssdCreateHashtable();
    strDup(&self->knowncontent, content);
    strDup(&self->knownprofile, profile);
    ssdSet(tree, _S"content", true, stvar(strref, content));
    ssdSet(tree, _S"profile", true, stvar(strref, profile));
    partsStore(tree, _S"parts", self->known);
    knownPath(self, &path);
    ssdGraft(self->ss->settings, path, tree, NULL);
    objRelease(&tree);
    strDestroy(&path);
}

// @param info Of the last state that was written, which counts if it's newer than the settings
static void loadKnown(Backup* self, SSDNode* info)
{
    string path = 0;
    knownPath(self, &path);
    objRelease(&self->known);
    strClear(&self->knowncontent);
    strClear(&self->knownprofile);
    self->known = partsCreate();

    SSDNode* tree = ssdSubtree(self->ss->settings, path, SSD_Create_None);
    if (tree) {
        ssdStringOut(tree, _S"content", &self->knowncontent);
        ssdStringOut(tree, _S"profile", &self->knownprofile);
        partsMerge(self->known, tree, _S"parts");
    }
    if (info) {
        SSDNode* parts = partsCreate();
        partsMerge(parts, info, _S"parts");
        if (!partsCovers(self->known, parts)) {
            ssdStringOut(info, _S"sync", &self->knowncontent);
            ssdStringOut(info, _S"profile", &self->knownprofile);
            partsMerge(self->known, parts, NULL);
        }
        objRelease(&parts);
    }
    objRelease(&tree);
    strDestroy(&path);
}

// Reads what the last state was, unless it's known
static void loadLast(Backup* self, strref dir)
{
    if (strEq(self->laststate, dir))
        return;

    sa_string names;
    sa_int64 times;
    string path    = 0;
    SSDNode* found = NULL;
    strDup(&self->laststate, dir);
    strClear(&self->lastcontent);
    strClear(&self->lastover);
    strClear(&self->lastprofile);
    self->lastrun = RUNSTATUS_None;
    bkListDated(&names, &times, dir);
    for (int32 i = saSize(names) - 1; i >= 0 && !found; i--) {
        pathJoin(&path, dir, names.a[i]);
        SSDNode* info = packInfo(path);
        if (info) {
            ssdStringOut(info, _S"content", &self->lastcontent);
            ssdStringOut(info, _S"run/over", &self->lastover);
            ssdStringOut(info, _S"profile", &self->lastprofile);
            self->lastrun = ssdVal(int32, info, _S"run/status", RUNSTATUS_None);
            found         = info;
        }
    }
    loadKnown(self, found);
    objRelease(&found);
    saDestroy(&names);
    saDestroy(&times);
    strDestroy(&path);
}

// Whether a saved game can be from a run
static bool isFrom(RunInfo* run, const SaveGameInfo* save)
{
    bool ret = false;
    withReadLock (&run->lock) {
        ret = strEq(run->shipName, save->shipName) && strEq(run->shipType, save->shipType) &&
            save->beacons <= SPOINT_NUM(run->savepoint) + 1;
    }
    return ret;
}

static void describeRun(Backup* self, SSDNode* info, RunInfo* run, strref uid, const SaveGameInfo* save)
{
    ssdSet(info, _S"run/shipname", true, stvar(string, save->shipName));
    ssdSet(info, _S"run/shiptype", true, stvar(string, save->shipType));
    ssdSet(info, _S"run/difficulty", true, stvar(int32, save->difficulty));
    ssdSet(info, _S"run/sector", true, stvar(int32, save->sector));
    ssdSet(info, _S"run/beacons", true, stvar(int32, save->beacons));
    ssdSet(info, _S"run/ships", true, stvar(int32, save->ships));
    ssdSet(info, _S"run/scrap", true, stvar(int32, save->scrap));
    ssdSet(info, _S"run/crew", true, stvar(int32, save->crew));
    if (!strEmpty(uid))
        ssdSet(info, _S"run/id", true, stvar(strref, uid));
    if (!run || !isFrom(run, save))
        return;

    sqlite3* db = recordOpenDb(self->ss);
    if (!db)
        return;
    sqlite3_stmt* s = NULL;
    if (sqlite3_prepare_v2(db, "SELECT uid FROM runs WHERE runid = ?", -1, &s, NULL) == SQLITE_OK) {
        sqlite3_bind_int64(s, 1, run->runid);
        if (sqlite3_step(s) == SQLITE_ROW)
            ssdSet(info, _S"run/id", true, stvar(strref, (strref)sqlite3_column_text(s, 0)));
    }
    sqlite3_finalize(s);
    sqlite3_close(db);
}

bool bkReadLive(_Out_writes_(3) PackFile* files, const SaveFiles* where, bool profile, bool save)
{
    string path = 0;
    files[0]    = (PackFile) { .name = _S"ae_prof.sav" };
    files[1]    = (PackFile) { .name = _S"continue.sav" };
    files[2]    = (PackFile) { .name = _S"continue.sav.subspace" };

    pathJoin(&path, where->folder, files[0].name);
    bool ret = readLive(&files[0].data, &files[0].time, path, profile);
    if (ret && !files[0].data) {
        // the profile from before Advanced Edition only counts without the other
        files[0].name = _S"prof.sav";
        pathJoin(&path, where->folder, files[0].name);
        ret = readLive(&files[0].data, &files[0].time, path, false);
    }

    ret = readLive(&files[1].data, &files[1].time, where->save, save) && ret;
    if (files[1].data) {
        strConcat(&path, where->save, _S".subspace");
        bkReadFile(&files[2].data, path, MAX_PROFILE, &files[2].time);
    }
    strDestroy(&path);
    return ret;
}

// The mods that FTL starts with, as a hash. They can't change while it runs.
static void modsHash(Backup* self, string* out)
{
    QuantumSlipstream* qs = fregGet(QuantumSlipstream, self->ss->freg);
    string text = 0;
    strClear(out);
    if (qs && featureIsEnabled(qs)) {
        sa_string mods;
        saInit(&mods, string, 8);
        quantumslipstreamEnabledMods(qs, &mods);
        foreach (sarray, idx, string, mod, mods) {
            strNConcat(&text, text, mod, _S"|");
        }
        saDestroy(&mods);
    }
    if (!strEmpty(text)) {
        strLower(&text);
        packHash(out, (const uint8*)strC(text), strLen(text));
        strSubStrI(out, 0, 16);
    }
    strDestroy(&text);
}

void bkDescribeGame(Backup* self, SSDNode* info, GameInst* inst)
{
    string ver = 0;
    if (inst) {
        withReadLock (&inst->lock) {
            ginstGetVersion(inst, &ver);
        }
    }
    string mods = 0;
    modsHash(self, &mods);
    ssdSet(info, _S"ftl/mods", true, stvar(string, mods));
    strDestroy(&mods);
    if (strEmpty(ver))
        ssdStringOut(self->ss->settings, _S"ftl/ver", &ver);
    ssdSet(info, _S"ftl/version", true, stvar(string, ver));

    string dat  = 0;
    FSStat stat = { 0 };
    ssdStringOut(self->ss->settings, _S"ftl/exe", &dat);
    pathParent(&dat, dat);
    pathJoin(&dat, dat, FTLDAT_FILENAME);
    if (fsStat(dat, &stat) == FS_File)
        ssdSet(info, _S"ftl/datsize", true, stvar(int64, stat.size));
    strDestroy(&dat);
    strDestroy(&ver);
}

// Whether a state was made because something else was restored in its place
static bool wasReplaced(strref dir, strref name)
{
    string path = 0;
    pathJoin(&path, dir, name);
    SSDNode* info = packInfo(path);
    bool ret      = info && ssdVal(bool, info, _S"replaced", false);
    objRelease(&info);
    strDestroy(&path);
    return ret;
}

static void thinStates(Backup* self, strref dir)
{
    sa_string names;
    sa_int64 times;
    string path = 0;
    bkListDated(&names, &times, dir);
    int32 count = saSize(names);
    if (count > 0) {
        bool* keep = xaAlloc(count * sizeof(bool), XA_Zero);
        retainStates(times.a, keep, count, clockWall());

        // the last one with a run stays, whatever came after it
        for (int32 i = count - 1; i >= 0; i--) {
            pathJoin(&path, dir, names.a[i]);
            SSDNode* info = packInfo(path);
            bool saved    = info && ssdVal(int32, info, _S"run/status", RUNSTATUS_None) == RUNSTATUS_Saved;
            objRelease(&info);
            if (saved) {
                keep[i] = true;
                break;
            }
        }
        for (int32 i = 0; i < count; i++) {
            if (!keep[i] && !(clockWall() - times.a[i] < REPLACED_KEPT && wasReplaced(dir, names.a[i])))
                bkDeleteFile(dir, names.a[i]);
        }
        xaFree(keep);
    }
    strDestroy(&path);
    saDestroy(&names);
    saDestroy(&times);
}

bool bkWriteState(Backup* self, int32 reason, GameInst* inst, bool played, strref runuid)
{
    SaveFiles files;
    if (!bkFindSaves(self, &files)) {
        saveFilesDestroy(&files);
        return true;   // there's nothing to back up yet
    }

    bool ret     = true;
    RunInfo* run = NULL;
    if (inst) {
        withReadLock (&inst->lock) {
            run = objAcquire(inst->lastRun);
            if (reason != BACKUP_Menu) {
                played = inst->played;
            } else if (inst->played) {
                // the menu is already gone again
                reason = BACKUP_Saved;
                played = true;
            }
        }
    }

    string dir = 0, path = 0, set = 0, content = 0, text = 0, uid = 0, name = 0, left = 0,
           profile = 0, savehash = 0;
    SaveGameInfo save = { 0 };
    PackFile live[3];

    saveSet(self, &set, files.folder);
    strNConcat(&dir, self->root, _S"/states/", self->install, _S"/", set);
    strDup(&self->set, set);
    loadLast(self, dir);

    ret = bkReadLive(live, &files, true, played && reason != BACKUP_Menu);

    bool known = savegameRead(&save, live[1].data);
    bool over  = run && run->result != RUN_Active && (!live[1].data || (known && isFrom(run, &save)));
    if (live[1].data) {
        // Post-Game Save leaves one until the menu
        packHash(&left, live[1].data->data, bufLen(live[1].data));
        over = over || (!played && strEq(left, self->lastover));
        if (reason == BACKUP_Replaced || reason == BACKUP_Restored || reason == BACKUP_Answered)
            over = false;
    }
    if (!over)
        strClear(&left);
    int32 status = runStatus(reason, live[1].data != NULL, over, played, self->lastrun);
    self->status = ret ? status : RUNSTATUS_None;
    if (status != RUNSTATUS_Saved) {
        bufDestroy(&live[1].data);
        bufDestroy(&live[2].data);
    }

    // the same as last time? The times of the files don't matter for that.
    strFormat(&text, _S"${int}${string}", stvar(int32, status), stvar(string, left));
    for (int i = 0; i < 3; i++) {
        if (live[i].data) {
            packHash(&content, live[i].data->data, bufLen(live[i].data));
            strNConcat(&text, text, _S"|", live[i].name, _S":", content);
            if (i == 0)
                strDup(&profile, content);
            else if (i == 1)
                strDup(&savehash, content);
        }
    }
    packHash(&content, (const uint8*)strC(text), strLen(text));
    bkContent(&self->livecontent, profile, savehash);
    strDup(&self->liveprofile, profile);
    bool changed = !strEq(self->livecontent, self->knowncontent);

    // with the saved game gone, the last state is the better one unless the profile is newer
    bool same = (strEq(content, self->lastcontent) && !changed) ||
        (status == RUNSTATUS_Missing && strEq(profile, self->lastprofile));
    if (reason == BACKUP_Replaced || reason == BACKUP_Answered)
        same = false;

    if (!ret) {
        logStr(Error, _S"Backup: Can't read FTL's profile or saved game");
    } else if ((live[0].data || live[1].data) && !same) {
        int64 now = clockWall();
        uniqueidNew(&uid, UNIQUEID_State);
        bkDatedName(&name, now, uid);
        pathJoin(&path, dir, name);

        SSDNode* info = bkMakeInfo(self, _S"state", uid, now);
        ssdSet(info, _S"set", true, stvar(string, set));
        ssdSet(info, _S"content", true, stvar(string, content));
        ssdSet(info, _S"profile", true, stvar(string, profile));
        ssdSet(info, _S"sync", true, stvar(string, self->livecontent));
        ssdSet(info, _S"run/status", true, stvar(int32, status));
        // a copy of what this computer has taken or written before is no newer than that
        if (changed || reason == BACKUP_Answered)
            partsRaise(self->known, self->install, ssdVal(int64, info, _S"counter", 0));
        partsStore(info, _S"parts", self->known);
        if (reason == BACKUP_Replaced)
            ssdSet(info, _S"replaced", true, stvar(bool, true));
        if (!strEmpty(left))
            ssdSet(info, _S"run/over", true, stvar(string, left));
        if (status == RUNSTATUS_Saved && known)
            describeRun(self, info, run, runuid, &save);
        bkDescribeGame(self, info, inst);

        ret = fsIsDir(dir) || fsCreateAll(dir);
        if (ret) {
            Pack pack;
            packBegin(&pack, path);
            for (int i = 0; i < 3; i++) {
                if (live[i].data)
                    packAdd(&pack, live[i].name, live[i].data, live[i].time);
            }
            ret = packEnd(&pack, info);
        }
        if (ret)
            syncNoteState(self, info, name);
        objRelease(&info);

        if (ret) {
            bkSaveKnown(self, self->livecontent, profile);
            strDup(&self->lastcontent, content);
            strDup(&self->lastover, left);
            strDup(&self->lastprofile, profile);
            self->lastrun = status;
            thinStates(self, dir);
        } else {
            logFmt(Error, _S"Backup: Can't write ${string}", stvar(string, path));
        }
    }

    for (int i = 0; i < 3; i++) bufDestroy(&live[i].data);
    savegameDestroy(&save);
    saveFilesDestroy(&files);
    objRelease(&run);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&set);
    strDestroy(&content);
    strDestroy(&text);
    strDestroy(&uid);
    strDestroy(&name);
    strDestroy(&left);
    strDestroy(&profile);
    strDestroy(&savehash);
    return ret;
}

/* ---------- Runs ---------- */

void bkOwnRecords(Backup* self, sa_string* out, strref dir)
{
    string prefix = 0;
    strConcat(&prefix, self->install, _S"-");
    bkListFiles(out, dir, prefix, _S".zip");
    strDestroy(&prefix);
}

// Keeps the record of a run that was just written, and one with more rows if there is one: the
// database may have lost some
static void thinRecords(strref dir, sa_string names, int64 rows)
{
    string path = 0;
    int32 best  = -1;
    for (int32 i = 0; i < saSize(names); i++) {
        pathJoin(&path, dir, names.a[i]);
        SSDNode* info = packInfo(path);
        int64 has     = info ? ssdVal(int64, info, _S"rows", 0) : 0;
        objRelease(&info);
        if (has > rows) {
            best = i;
            rows = has;
        }
    }
    for (int32 i = 0; i < saSize(names); i++) {
        if (i != best)
            bkDeleteFile(dir, names.a[i]);
    }
    strDestroy(&path);
}

void bkRunPath(string* out, strref uid, strref what)
{
    strNConcat(out, _S"runs/", uid, strEmpty(what) ? _S"" : _S"/", what);
}

// What a file says that is the same as a run in the history. Others' files count if they are in sync.
static SSDNode* findRecord(Backup* self, strref dir, strref print, bool others)
{
    string path = 0, other = 0;
    SSDNode* ret = NULL;
    sa_string names;
    if (others)
        bkListFiles(&names, dir, _S"", _S".zip");
    else
        bkOwnRecords(self, &names, dir);
    for (int32 i = saSize(names) - 1; i >= 0 && !ret; i--) {
        pathJoin(&path, dir, names.a[i]);
        ret = packInfo(path);
        if (!ret)
            continue;
        ssdStringOut(ret, _S"print", &other);
        if (!strEq(other, print) || ssdVal(int32, ret, _S"schema", 0) != DB_CURRENT_SCHEMA_VER)
            objRelease(&ret);
    }
    saDestroy(&names);
    strDestroy(&path);
    strDestroy(&other);
    return ret;
}

// Writes a run, unless a file has it already, and notes it in the index
static bool writeRecord(Backup* self, const RunPrint* run, bool changed)
{
    string dir = 0, path = 0, by = 0;
    Buffer data   = NULL;
    int64 rows    = 0;
    bool ret      = false;
    SSDNode* have = NULL;
    SSDNode* parts = partsCreate();
    sa_string names;

    strNConcat(&dir, self->root, _S"/runs/", run->uid);
    bkOwnRecords(self, &names, dir);
    bkRunPath(&path, run->uid, _S"parts");
    partsMerge(parts, self->index, path);
    bool known = partsCount(parts) > 0;
    bkRunPath(&path, run->uid, _S"by");
    ssdStringOut(self->index, path, &by);
    if (strEmpty(by))
        strDup(&by, self->install);

    if (!changed || !known)
        have = findRecord(self, dir, run->print, backupSyncEnabled(self));
    if (have) {
        ret = true;
        if (!known) {
            // the index was lost, or it's the same run as on another computer
            partsMerge(parts, have, _S"parts");
            ssdStringOut(have, _S"by", &by);
        }
    } else if (recordBuild(&data, &rows, self->ss, run->runid) && (fsIsDir(dir) || fsCreateAll(dir))) {
        int64 now     = clockWall();
        SSDNode* info = bkMakeInfo(self, _S"run", run->uid, now);
        // when the database has lost some of it, that's not what others should get
        bool less = false;
        for (int32 i = 0; i < saSize(names); i++) {
            pathJoin(&path, dir, names.a[i]);
            SSDNode* old = packInfo(path);
            less         = less || (old && ssdVal(int64, old, _S"rows", 0) > rows);
            if (!known)
                partsMerge(parts, old, _S"parts");
            objRelease(&old);
        }
        if ((changed && !less) || partsCount(parts) == 0) {
            partsRaise(parts, self->install, ssdVal(int64, info, _S"counter", 0));
            strDup(&by, self->install);
        }
        ssdSet(info, _S"rows", true, stvar(int64, rows));
        ssdSet(info, _S"print", true, stvar(string, run->print));
        ssdSet(info, _S"schema", true, stvar(int32, DB_CURRENT_SCHEMA_VER));
        ssdSet(info, _S"by", true, stvar(string, by));
        partsStore(info, _S"parts", parts);

        strFormat(&path,
                  _S"${string}/${string}-${0int(8)}.zip",
                  stvar(string, dir),
                  stvar(string, self->install),
                  stvar(int64, ssdVal(int64, info, _S"counter", 0)));
        Pack pack;
        packBegin(&pack, path);
        packAdd(&pack, _S"run.db", data, now);
        ret = packEnd(&pack, info);
        objRelease(&info);
        if (ret)
            thinRecords(dir, names, rows);
        else
            logFmt(Error, _S"Backup: Can't write ${string}", stvar(string, path));
    }

    if (ret) {
        bkRunPath(&path, run->uid, NULL);
        ssdRemove(self->index, path);
        bkRunPath(&path, run->uid, _S"print");
        ssdSet(self->index, path, true, stvar(string, run->print));
        bkRunPath(&path, run->uid, _S"by");
        ssdSet(self->index, path, true, stvar(string, by));
        bkRunPath(&path, run->uid, _S"parts");
        partsStore(self->index, path, parts);
    }

    saDestroy(&names);
    bufDestroy(&data);
    objRelease(&have);
    objRelease(&parts);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&by);
    return ret;
}

// The index saves reading all records each time to find out which runs have changed
void bkLoadIndex(Backup* self)
{
    string path = 0, folder = 0;
    if (self->index)
        ssdStringOut(self->index, _S"folder", &folder);
    if (!self->index) {
        strConcat(&path, self->ss->basedir, CACHE_INDEX);
        self->index = bkReadJson(path);
        if (self->index)
            ssdStringOut(self->index, _S"folder", &folder);
        else
            self->index = ssdCreateHashtable();
        self->oldindex = ssdVal(int32, self->index, _S"schema", DB_CURRENT_SCHEMA_VER) != DB_CURRENT_SCHEMA_VER ||
            ssdVal(int32, self->index, _S"prints", 1) != RECORD_PRINTS;
    }
    if (!strEq(folder, self->root)) {
        // the runs are still the same, but their files have to go there too
        ssdRemove(self->index, _S"seen");
        ssdSet(self->index, _S"folder", true, stvar(string, self->root));
    }
    ssdSet(self->index, _S"schema", true, stvar(int32, DB_CURRENT_SCHEMA_VER));
    ssdSet(self->index, _S"prints", true, stvar(int32, RECORD_PRINTS));
    strDestroy(&path);
    strDestroy(&folder);
}

void bkSaveIndex(Backup* self)
{
    string path = 0;
    strConcat(&path, self->ss->basedir, CACHE_DIR);
    if (!fsIsDir(path))
        fsCreateAll(path);
    strConcat(&path, self->ss->basedir, CACHE_INDEX);
    if (!bkWriteJson(path, self->index))
        logFmt(Warn, _S"Backup: Can't write ${string}", stvar(string, path));
    strDestroy(&path);
}

void bkMarkDeleted(Backup* self, strref uid, int64 time)
{
    string path = 0;
    strNConcat(&path, SETTING_DELETED, _S"/", uid);
    ssdSet(self->ss->settings, path, true, stvar(int64, time));
    strDestroy(&path);
}

// Writes marks for the runs that the user has deleted since the last time
static void writeMarks(Backup* self, strref dir)
{
    string path = 0;
    int64 now   = clockWall();
    SSDNode* marks = ssdSubtree(self->ss->settings, SETTING_DELETED, SSD_Create_None);
    if (!marks)
        return;

    sa_string uids;
    saInit(&uids, string, 4);
    foreach (ssd, iter, idx, key, val, marks) {
        saPush(&uids, strref, key);
    }
    foreach (sarray, idx, string, uid, uids) {
        // It has everything that was known about the run here, and what may have been added since. If
        // others continue it, theirs is newer, and stays.
        SSDNode* parts = partsCreate();
        SSDNode* mark  = bkMakeInfo(self, _S"deleted", uid, ssdVal(int64, marks, uid, now));
        bkRunPath(&path, uid, _S"parts");
        partsMerge(parts, self->index, path);
        syncMarksOf(self, parts, uid);
        partsRaise(parts, self->install, ssdVal(int64, mark, _S"counter", 0));
        partsStore(mark, _S"parts", parts);
        strNConcat(&path, dir, _S"/", uid, _S".json");
        if ((fsIsDir(dir) || fsCreateAll(dir)) && bkWriteJson(path, mark))
            ssdRemove(marks, uid);
        objRelease(&mark);
        objRelease(&parts);
    }
    saDestroy(&uids);
    objRelease(&marks);
    strDestroy(&path);
}

// Whether all other computers have seen a mark, and none of them has a file of the run anymore
static bool markDone(Backup* self, strref rundir, SSDNode* mark)
{
    bool ret    = true;
    string path = 0;
    sa_string records;
    sa_SyncComputer computers;
    if (!backupSyncEnabled(self))
        return true;

    bkListFiles(&records, rundir, _S"", _S".zip");
    ret = saSize(records) == 0;
    saDestroy(&records);
    backupGetComputers(self, &computers);
    strConcat(&path, _S"read/", self->install);
    foreach (sarray, idx, SyncComputer*, other, computers) {
        if (!other->self && ssdVal(int64, other->note, path, 0) < ssdVal(int64, mark, _S"counter", 0))
            ret = false;
    }
    saDestroy(&computers);
    strDestroy(&path);
    return ret;
}

void bkDeletedRuns(Backup* self, sqlite3* db)
{
    string root = 0, dir = 0, path = 0, uid = 0, rundir = 0;
    int64 now = clockWall();
    sa_string installs, names;

    bkLoadIndex(self);
    strNConcat(&root, self->root, _S"/deleted");
    pathJoin(&dir, root, self->install);
    writeMarks(self, dir);

    saInit(&installs, string, 1);
    if (backupSyncEnabled(self))
        bkListDirs(&installs, root);
    else
        saPush(&installs, string, self->install);
    foreach (sarray, iidx, string, install, installs) {
        bool own = strEq(install, self->install);
        pathJoin(&dir, root, install);
        bkListFiles(&names, dir, _S"", _S".json");
        foreach (sarray, idx, string, name, names) {
            if (!own && bkOutOfTime(self))
                break;
            pathJoin(&path, dir, name);
            pathRemoveExt(&uid, name);
            SSDNode* mark = bkReadJson(path);
            int64 time    = mark ? ssdVal(int64, mark, _S"time", now) : now;

            if (recordExists(db, uid)) {
                // it was restored
                if (own)
                    bkDeleteFile(dir, name);
            } else if (now - time > DELETED_KEPT) {
                sa_string records;
                strNConcat(&rundir, self->root, _S"/runs/", uid);
                bkOwnRecords(self, &records, rundir);
                foreach (sarray, ridx, string, rname, records) {
                    bkDeleteFile(rundir, rname);
                }
                saDestroy(&records);
                syncDropRunFiles(self, uid);
                bool done = markDone(self, rundir, mark);
                if (fsIsDir(rundir))
                    fsRemoveDir(rundir);   // unless another installation has something there
                if (own && done)
                    bkDeleteFile(dir, name);
            }
            objRelease(&mark);
        }
        saDestroy(&names);
    }
    saDestroy(&installs);
    strDestroy(&root);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&uid);
    strDestroy(&rundir);
}

// Whether to leave the other runs for later. That is so if there's more to do, as the profile and the
// run in progress can't wait for them, or if the end of the program has waited long enough.
bool bkOutOfTime(Backup* self)
{
    if (atomicLoad(int32, &self->waiting, Acquire) > 0)
        return true;
    if (!bkStopping(self))
        return false;
    if (self->laststop == 0)
        self->laststop = clockTimer() + STOP_RECORDS;
    return clockTimer() > self->laststop;
}

static bool writeRuns(Backup* self, int32 reason, sa_RunPrint runs)
{
    bool ret = true, dirty = false;
    string path = 0, print = 0;
    sa_string dirs, gone;
    strConcat(&path, self->root, _S"/runs");
    bkListDirs(&dirs, path);
    self->unfinished = false;
    bkLoadIndex(self);

    hashtable here;
    htInit(&here, string, none, 512);
    foreach (sarray, idx, RunPrint, run, runs) {
        htInsert(&here, string, run.uid, none, NULL);
        bkRunPath(&path, run.uid, _S"print");
        strClear(&print);
        ssdStringOut(self->index, path, &print);
        // other tables make other prints, but no other runs
        bool changed = !strEq(print, run.print) && !(self->oldindex && !strEmpty(print));
        bkRunPath(&path, run.uid, _S"gone");
        if (changed || !strEq(print, run.print) || reason == BACKUP_Asked || saFind(dirs, string, run.uid) < 0 ||
            ssdVal(bool, self->index, path, false)) {
            // whatever is backed up next does the rest
            if (bkOutOfTime(self)) {
                self->unfinished = true;
                break;
            }
            dirty = true;
            ret   = writeRecord(self, &runs.a[idx], changed) && ret;
        }
    }
    if (!self->unfinished)
        self->oldindex = false;

    // forget the ones that aren't here anymore, once they are marked
    string dir = 0;
    strNConcat(&dir, self->root, _S"/deleted/", self->install);
    writeMarks(self, dir);
    strDestroy(&dir);
    if (!self->unfinished) {
        saInit(&gone, string, 4);
        SSDNode* known = ssdSubtree(self->index, _S"runs", SSD_Create_None);
        if (known) {
            foreach (ssd, iter, kidx, key, val, known) {
                if (!htHasKey(here, strref, key))
                    saPush(&gone, strref, key);
            }
            foreach (sarray, gidx, string, uid, gone) {
                ssdRemove(known, uid);
                dirty = true;
            }
            objRelease(&known);
        }
        saDestroy(&gone);
    }
    if (dirty)
        bkSaveIndex(self);

    htDestroy(&here);
    saDestroy(&dirs);
    strDestroy(&path);
    strDestroy(&print);
    return ret;
}

bool bkWriteRuns(Backup* self, int32 reason, sqlite3* db)
{
    sa_RunPrint runs = saInitNone;
    bool ret         = recordList(&runs, db) && writeRuns(self, reason, runs);
    recordListDestroy(&runs);
    return ret;
}

/* ---------- The whole database ---------- */

static bool writeDatabase(Backup* self, int32 reason, sa_RunPrint runs)
{
    string dir = 0, path = 0, name = 0, uid = 0, content = 0, last = 0, copy = 0;
    sa_string names;
    sa_int64 times;
    int64 now = clockWall();
    bool ret  = true;

    strNConcat(&dir, self->root, _S"/database/", self->install);
    bkListDated(&names, &times, dir);
    int32 count = saSize(names);
    int64 age   = count > 0 ? now - times.a[count - 1] : timeForever;
    if (saSize(runs) == 0 || (reason != BACKUP_Asked && age >= 0 && age < COPY_INTERVAL))
        goto out;

    foreach (sarray, idx, RunPrint, run, runs) {
        strNConcat(&content, content, run.uid, run.print);
    }
    packHash(&content, (const uint8*)strC(content), strLen(content));
    if (count > 0) {
        pathJoin(&path, dir, names.a[count - 1]);
        SSDNode* info = packInfo(path);
        if (info)
            ssdStringOut(info, _S"content", &last);
        objRelease(&info);
        if (strEq(content, last))
            goto out;
    }

    strConcat(&copy, self->ss->basedir, CACHE_DIR);
    if (!fsIsDir(copy))
        fsCreateAll(copy);
    strConcat(&copy, self->ss->basedir, CACHE_DB);
    uniqueidNew(&uid, UNIQUEID_Copy);
    bkDatedName(&name, now, uid);
    pathJoin(&path, dir, name);

    ret = recordCopyDb(self->ss, copy) && (fsIsDir(dir) || fsCreateAll(dir));
    if (ret) {
        SSDNode* info = bkMakeInfo(self, _S"database", uid, now);
        ssdSet(info, _S"content", true, stvar(string, content));
        ssdSet(info, _S"runs", true, stvar(int32, saSize(runs)));
        Pack pack;
        packBegin(&pack, path);
        packAddFile(&pack, DB_FILENAME, copy);
        ret = packEnd(&pack, info);
        objRelease(&info);
    }
    if (fsExist(copy))
        fsDelete(copy);

    if (ret) {
        saPush(&names, string, name);
        saPush(&times, int64, now);
        count      = saSize(names);
        bool* keep = xaAlloc(count * sizeof(bool), XA_Zero);
        retainCopies(times.a, keep, count, now);
        for (int32 i = 0; i < count; i++) {
            if (!keep[i])
                bkDeleteFile(dir, names.a[i]);
        }
        xaFree(keep);
    } else {
        logFmt(Error, _S"Backup: Can't write ${string}", stvar(string, path));
    }

out:
    saDestroy(&names);
    saDestroy(&times);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&name);
    strDestroy(&uid);
    strDestroy(&content);
    strDestroy(&last);
    strDestroy(&copy);
    return ret;
}

/* ---------- The queue ---------- */

bool bkOpenFolder(Backup* self)
{
    string root = 0;
    string set  = 0;
    backupGetFolder(self, &root);
    // one that the user chose isn't made again, as the drive it's on may just not be there
    bool ret = fsIsDir(root) || (!ssdStringOut(self->ss->settings, SETTING_FOLDER, &set) && fsCreateAll(root));
    if (!strEq(root, self->root)) {
        strDup(&self->root, root);
        strClear(&self->laststate);
    }
    strDestroy(&root);
    strDestroy(&set);
    return ret;
}

static bool backupTask(stvlist* cvars, stvlist* args)
{
    Backup* self   = stvlNextPtr(cvars);
    int32 reason   = BACKUP_Start;
    stvlNext(cvars, int32, &reason);
    GameInst* inst = stvlNextObj(cvars, GameInst);
    bool played    = false;
    stvlNext(cvars, bool, &played);
    atomicFetchSub(int32, &self->waiting, 1, AcqRel);

    if (!bkStopping(self) &&
        (reason == BACKUP_Menu || reason == BACKUP_Saved || reason == BACKUP_Exit))
        eventWaitTimeout(&self->wake, SETTLE);

    bool wanted = reason == BACKUP_Asked || backupEnabled(self);
    if (reason == BACKUP_Playing || reason == BACKUP_Look) {
        // most of the time there's nothing to do
        wanted = false;
        if (backupSyncEnabled(self) && !bkStopping(self) && bkOpenFolder(self)) {
            sa_SyncComputer computers;
            syncReadNotes(self, &computers);
            if (reason == BACKUP_Look && !restorePlaying(self->ss)) {
                wanted = self->filesleft || syncHasNew(self, computers) || syncHasRunFiles(self);
                // a list tells what is new without looking at everything
                sqlite3* db = wanted ? NULL : recordOpenDb(self->ss);
                if (db)
                    syncPictures(self, db, false, true);
                sqlite3_close(db);
            }
            saDestroy(&computers);
            syncWriteNote(self);
            kcSync(self, true);
        }
    }

    if (wanted) {
        setResult(self, BACKUPRES_Running);
        if (!bkOpenFolder(self)) {
            logFmt(Error, _S"Backup: ${string} isn't there", stvar(string, self->root));
            setResult(self, BACKUPRES_NoFolder);
        } else {
            bool ok = true;
            if (reason != BACKUP_Deleted && reason != BACKUP_Stop && reason != BACKUP_Look) {
                ok = bkWriteState(self, reason, inst, played, NULL);
                restoreFindLost(self, inst, reason == BACKUP_Exit && played);
            }

            sa_RunPrint runs = saInitNone;
            sqlite3* db      = recordOpenDb(self->ss);
            if (db && recordList(&runs, db)) {
                ok = writeRuns(self, reason, runs) && ok;
                if (backupSyncEnabled(self) && reason != BACKUP_Stop) {
                    sa_SyncComputer computers;
                    syncReadNotes(self, &computers);
                    syncRuns(self, db, computers);
                    saDestroy(&computers);
                }
                bkDeletedRuns(self, db);
                self->filesleft = false;
                syncRunFiles(self, db, reason != BACKUP_Stop);
                syncPictures(self, db, true, reason != BACKUP_Stop);
                if (reason != BACKUP_Stop && self->measured)
                    syncMeasure(self, db);
                if (reason == BACKUP_Asked || reason == BACKUP_Stop)
                    ok = writeDatabase(self, reason, runs) && ok;
            } else {
                ok = false;
            }
            recordListDestroy(&runs);
            sqlite3_close(db);
            syncWriteNote(self);
            kcSync(self, backupSyncEnabled(self));
            setResult(self, ok ? BACKUPRES_Good : BACKUPRES_Failed);
        }
    }

    if (reason == BACKUP_Stop)
        eventSignal(&self->stopped);
    return true;
}

static bool start(Backup* self, int32 reason, GameInst* inst)
{
    if (!self->queue)
        return false;

    bool played = false;
    if (inst) {
        withWriteLock (&inst->lock) {
            played = inst->played;
            if (reason == BACKUP_Menu)
                inst->played = false;
        }
    }
    atomicFetchAdd(int32, &self->waiting, 1, AcqRel);
    bool ret = tqCall(self->queue,
                      closureCreate(backupTask,
                                    stvar(ptr, self),
                                    stvar(int32, reason),
                                    stvar(object, inst),
                                    stvar(bool, played)));
    if (!ret)
        atomicFetchSub(int32, &self->waiting, 1, AcqRel);
    return ret;
}

static bool queueTask(stvlist* cvars, stvlist* args)
{
    Backup* self = stvlNextPtr(cvars);
    closure cls  = stvlNextPtr(cvars);
    atomicFetchSub(int32, &self->waiting, 1, AcqRel);
    bool ret = closureCall(cls, stvNone);
    closureDestroy(&cls);

    // it may have interrupted this
    if (self->unfinished && !bkStopping(self))
        start(self, BACKUP_Deleted, NULL);
    else if (self->filesleft && !bkStopping(self))
        start(self, BACKUP_Look, NULL);
    return ret;
}

bool restoreQueue(Backup* self, closure cls)
{
    atomicFetchAdd(int32, &self->waiting, 1, AcqRel);
    bool ret = self->queue && tqCall(self->queue, closureCreate(queueTask, stvar(ptr, self), stvar(ptr, cls)));
    if (!ret) {
        atomicFetchSub(int32, &self->waiting, 1, AcqRel);
        closureDestroy(&cls);
    }
    return ret;
}

/* ---------- Everyone else ---------- */

bool Backup_enabled(_In_ Backup* self)
{
    return ssdVal(bool, self->ss->settings, SETTING_ENABLED, true);
}

void Backup_enable(_In_ Backup* self, bool yes)
{
    ssdSet(self->ss->settings, SETTING_ENABLED, true, stvar(bool, yes));
    if (yes)
        start(self, BACKUP_Start, NULL);
}

void Backup_getFolder(_In_ Backup* self, _Inout_ string* out)
{
    if (!ssdStringOut(self->ss->settings, SETTING_FOLDER, out) || strEmpty(*out))
        strConcat(out, self->ss->basedir, DEFAULT_DIR);
}

bool Backup_syncPossible(_In_ Backup* self)
{
    string dir = 0, base = 0;
    backupGetFolder(self, &dir);
    strConcat(&base, self->ss->basedir, _S"/");
    strNConcat(&dir, dir, _S"/");
    bool ret = !strBeginsWithi(dir, base);
    strDestroy(&dir);
    strDestroy(&base);
    return ret;
}

bool Backup_syncEnabled(_In_ Backup* self)
{
    return backupEnabled(self) && ssdVal(bool, self->ss->settings, SETTING_SYNC, false) && backupSyncPossible(self);
}

static bool dropTask(stvlist* cvars, stvlist* args)
{
    Backup* self = stvlNextPtr(cvars);
    if (bkOpenFolder(self))
        syncDropNote(self);
    return true;
}

void Backup_enableSync(_In_ Backup* self, bool yes)
{
    ssdSet(self->ss->settings, SETTING_SYNC, true, stvar(bool, yes));
    if (yes)
        start(self, BACKUP_Start, NULL);
    else
        restoreQueue(self, closureCreate(dropTask, stvar(ptr, self)));
}

bool Backup_syncWanted(_In_ Backup* self, int32 what)
{
    return ssdVal(bool,
                  self->ss->settings,
                  what == SYNCWHAT_RunFiles ? SETTING_RUNFILES : SETTING_PICTURES,
                  false);
}

bool Backup_syncsWhat(_In_ Backup* self, int32 what)
{
    return backupSyncEnabled(self) && backupSyncWanted(self, what);
}

void Backup_setSyncsWhat(_In_ Backup* self, int32 what, bool yes)
{
    ssdSet(self->ss->settings,
           what == SYNCWHAT_RunFiles ? SETTING_RUNFILES : SETTING_PICTURES,
           true,
           stvar(bool, yes));
    if (yes && backupSyncEnabled(self))
        start(self, BACKUP_Start, NULL);
}

static bool measureTask(stvlist* cvars, stvlist* args)
{
    Backup* self = stvlNextPtr(cvars);
    sqlite3* db  = bkStopping(self) ? NULL : recordOpenDb(self->ss);
    if (db) {
        syncMeasure(self, db);
        ssuiUpdateSettings(self->ss->ui, _S"backup");
    }
    sqlite3_close(db);
    return true;
}

void Backup_measure(_In_ Backup* self)
{
    restoreQueue(self, closureCreate(measureTask, stvar(ptr, self)));
}

bool Backup_getSize(_In_ Backup* self, int32 what, _Out_ SyncSize* out)
{
    bool ret = false;
    withReadLock (&self->lock) {
        ret  = self->measured;
        *out = what == SYNCWHAT_RunFiles ? self->runfiles : self->pictures;
    }
    return ret;
}

void Backup_getComputers(_In_ Backup* self, _Inout_ sa_SyncComputer* out)
{
    saInit(out, object, 4);
    withReadLock (&self->lock) {
        foreach (sarray, idx, SyncComputer*, computer, self->computers) {
            saPush(out, object, computer);
        }
    }
}

static bool forgetTask(stvlist* cvars, stvlist* args)
{
    Backup* self   = stvlNextPtr(cvars);
    string install = 0;   // belongs to the closure
    stvlNext(cvars, string, &install);
    bool ok = bkOpenFolder(self) && syncForget(self, install);
    setResult(self, ok ? BACKUPRES_Good : BACKUPRES_Failed);
    return true;
}

void Backup_forget(_In_ Backup* self, _In_opt_ strref install)
{
    setResult(self, BACKUPRES_Running);
    restoreQueue(self, closureCreate(forgetTask, stvar(ptr, self), stvar(strref, install)));
}

void Backup_gameStarted(_In_ Backup* self)
{
    if (backupSyncEnabled(self))
        start(self, BACKUP_Playing, NULL);
}

void Backup_setFolder(_In_ Backup* self, _In_opt_ strref path)
{
    string def = 0;
    strConcat(&def, self->ss->basedir, DEFAULT_DIR);
    if (strEmpty(path) || pathIsSame(path, def))
        ssdRemove(self->ss->settings, SETTING_FOLDER);
    else
        ssdSet(self->ss->settings, SETTING_FOLDER, true, stvar(strref, path));
    strDestroy(&def);
    if (backupEnabled(self))
        backupNow(self);
}

void Backup_getStatus(_In_ Backup* self, _Out_ BackupStatus* out)
{
    SaveFiles files;
    *out         = (BackupStatus) { 0 };
    out->nosaves = !bkFindSaves(self, &files);
    saveFilesDestroy(&files);
    withReadLock (&self->lock) {
        out->result = self->result;
        out->last   = self->last;
    }
}

void Backup_now(_In_ Backup* self)
{
    GameInst* inst = subspaceGame(self->ss);
    setResult(self, BACKUPRES_Running);
    start(self, BACKUP_Asked, inst);
    objRelease(&inst);
}

void Backup_tick(_In_ Backup* self)
{
    if (!self->started) {
        self->started = true;
        start(self, BACKUP_Start, NULL);
    }

    GameInst* inst = NULL;
    bool due       = false;
    bool edited    = false;
    withWriteLock (&self->lock) {
        if (self->editdue > 0 && clockTimer() >= self->editdue) {
            edited        = true;
            self->editdue = 0;
        }
        if (self->due > 0 && clockTimer() >= self->due) {
            due           = true;
            inst          = self->dueinst;
            self->dueinst = NULL;
            self->due     = 0;
            self->next    = clockTimer() + SAVE_INTERVAL;
        }
    }
    if (due)
        start(self, BACKUP_Saved, inst);
    else if (edited)
        start(self, BACKUP_Deleted, NULL);
    objRelease(&inst);

    if (clockTimer() >= self->nextlook) {
        if (self->nextlook > 0 && atomicLoad(int32, &self->waiting, Acquire) == 0 && backupSyncEnabled(self))
            start(self, BACKUP_Look, NULL);
        self->nextlook = clockTimer() + LOOK_INTERVAL;
    }
}

// FTL is at a point where the run isn't being played
static void gameEvent(Backup* self, GameInst* inst, int32 reason)
{
    GameInst* dropped = NULL;
    withWriteLock (&self->lock) {
        dropped       = self->dueinst;
        self->dueinst = NULL;
        self->due     = 0;
    }
    objRelease(&dropped);
    if (backupEnabled(self))
        start(self, reason, inst);
}

void Backup_saveFiles(_In_ Backup* self, GameInst* inst, _In_opt_ strref save, _In_opt_ strref folder, bool menu)
{
    if (!strEmpty(save) && !strEmpty(folder)) {
        SSDNode* settings = self->ss->settings;
        string key = 0, path = 0, before = 0;
        ssdStringOut(settings, SETTING_SAVES "/folder", &before);
        savesKey(self, &key);
        ssdSet(settings, SETTING_SAVES "/for", true, stvar(string, key));
        pathFromPlatform(&path, save);
        ssdSet(settings, SETTING_SAVES "/save", true, stvar(string, path));
        pathFromPlatform(&path, folder);
        pathNormalize(&path);
        ssdSet(settings, SETTING_SAVES "/folder", true, stvar(string, path));
        // there may be something to say about it
        if (!pathIsSame(path, before))
            subspaceUpdateUI(self->ss);
        strDestroy(&key);
        strDestroy(&path);
        strDestroy(&before);
    }

    if (menu) {
        gameEvent(self, inst, BACKUP_Menu);
        return;
    }

    bool now      = false;
    GameInst* old = NULL;
    withWriteLock (&self->lock) {
        now = clockTimer() >= self->next;
        if (now) {
            self->next = clockTimer() + SAVE_INTERVAL;
        } else {
            old           = self->dueinst;
            self->dueinst = objAcquire(inst);
            self->due     = self->next;
        }
    }
    objRelease(&old);
    if (now && backupEnabled(self))
        start(self, BACKUP_Saved, inst);
}

void Backup_gameExited(_In_ Backup* self, GameInst* inst)
{
    gameEvent(self, inst, BACKUP_Exit);
}

void Backup_runsEdited(_In_ Backup* self)
{
    withWriteLock (&self->lock) {
        self->editdue = clockTimer() + EDIT_DELAY;
    }
}

void Backup_runDeleted(_In_ Backup* self, _In_opt_ strref uid)
{
    int64 now  = clockWall();
    bool there = false;
    withReadLock (&self->lock) {
        there = self->last > 0;
    }
    if (strEmpty(uid) || !(there || backupEnabled(self)))
        return;

    // they are noted until the folder can be written to, but not forever
    SSDNode* marks = ssdSubtree(self->ss->settings, SETTING_DELETED, SSD_Create_Hashtable);
    if (!marks)
        return;
    sa_string old;
    saInit(&old, string, 4);
    foreach (ssd, iter, idx, key, val, marks) {
        int64 time = 0;
        if (stvarIs(val, int64))
            time = val->data.st_int64;
        if (now - time > DELETED_KEPT)
            saPush(&old, strref, key);
    }
    foreach (sarray, idx, string, key, old) {
        ssdRemove(marks, key);
    }
    saDestroy(&old);
    ssdSet(marks, uid, true, stvar(int64, now));
    objRelease(&marks);

    if (backupEnabled(self))
        start(self, BACKUP_Deleted, NULL);
}

_Ret_opt_valid_ BackupState* Backup_lost(_In_ Backup* self, _Out_ bool* crashed)
{
    BackupState* ret = NULL;
    withReadLock (&self->lock) {
        ret      = objAcquire(self->offer);
        *crashed = self->crashed;
    }
    return ret;
}

void Backup_forgetLost(_In_ Backup* self)
{
    BackupState* state = NULL;
    withWriteLock (&self->lock) {
        state       = self->offer;
        self->offer = NULL;
    }
    if (state)
        ssdSet(self->ss->settings, SETTING_FORGOTTEN, true, stvar(string, state->id));
    objRelease(&state);
    ssuiUpdateMain(self->ss->ui, NULL);
}

void Backup_stop(_In_ Backup* self)
{
    if (!self->queue)
        return;

    atomicStore(bool, &self->stopping, true, Release);
    eventSignal(&self->wake);

    GameInst* inst = NULL;
    withWriteLock (&self->lock) {
        inst          = self->dueinst;
        self->dueinst = NULL;
        self->due     = 0;
    }
    if (inst)
        start(self, BACKUP_Saved, inst);
    objRelease(&inst);

    // stopping the queue drops what is left in it
    if (start(self, BACKUP_Stop, NULL))
        eventWaitTimeout(&self->stopped, STOP_WAIT);
    tqShutdown(self->queue, STOP_WAIT);
}

void Backup_destroy(_In_ Backup* self)
{
    // Autogen begins -----
    objRelease(&self->queue);
    eventDestroy(&self->wake);
    eventDestroy(&self->stopped);
    rwlockDestroy(&self->lock);
    objRelease(&self->dueinst);
    objRelease(&self->offer);
    saDestroy(&self->computers);
    strDestroy(&self->install);
    strDestroy(&self->root);
    objRelease(&self->index);
    strDestroy(&self->laststate);
    strDestroy(&self->lastcontent);
    strDestroy(&self->lastprofile);
    strDestroy(&self->lastover);
    strDestroy(&self->set);
    strDestroy(&self->livecontent);
    strDestroy(&self->liveprofile);
    objRelease(&self->known);
    strDestroy(&self->knowncontent);
    strDestroy(&self->knownprofile);
    objRelease(&self->note);
    strDestroy(&self->notetext);
    // Autogen ends -------
}








void Backup_look(_In_ Backup* self)
{
    if (backupSyncEnabled(self))
        start(self, BACKUP_Look, NULL);
}

void Backup_getName(_In_ Backup* self, _Inout_ string* out)
{
    string path = 0;
    strConcat(&path, SETTING_NAME, self->install);
    if (!ssdStringOut(self->ss->settings, path, out))
        strClear(out);
    strDestroy(&path);
}

void Backup_setName(_In_ Backup* self, _In_opt_ strref name)
{
    string path = 0, was = 0;
    backupGetName(self, &was);
    if (!strEq(was, name)) {
        strConcat(&path, SETTING_NAME, self->install);
        if (strEmpty(name))
            ssdRemove(self->ss->settings, path);
        else
            ssdSet(self->ss->settings, path, true, stvar(strref, name));
        // the others get it with the note
        backupLook(self);
    }
    strDestroy(&path);
    strDestroy(&was);
}

// Autogen begins -----
// clang-format off
#include "backup/backup.auto.inc"
// clang-format on
// Autogen ends -------
