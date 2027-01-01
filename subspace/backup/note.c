#include <cx/format.h>
#include <cx/log.h>
#include <cx/serialize/jsonout.h>
#include <cx/time.h>
#include "backup/backup_private.h"
#include "backup/record.h"
#include "backup/restore.h"
#include <sqlite3.h>
#include "ui/subspaceui.h"

static void notePath(Backup* self, string* out)
{
    strNConcat(out, self->root, _S"/computers/", self->install, _S".json");
}

// Gets what this one has said before, unless that is known
static void loadNote(Backup* self)
{
    string folder = 0, path = 0;
    if (self->note)
        ssdStringOut(self->note, _S"folder", &folder);
    if (!self->note || !strEq(folder, self->root)) {
        objRelease(&self->note);
        strClear(&self->notetext);
        notePath(self, &path);
        self->note = bkReadJson(path);
        if (!self->note)
            self->note = ssdCreateHashtable();
        ssdSet(self->note, _S"folder", true, stvar(string, self->root));
    }
    strDestroy(&folder);
    strDestroy(&path);
}

void syncNoteState(Backup* self, SSDNode* info, strref name)
{
    string path = 0, run = 0;
    SSDNode* parts = partsCreate();
    loadNote(self);
    strConcat(&path, _S"states/", self->set);
    ssdRemove(self->note, path);
    strNConcat(&path, _S"states/", self->set, _S"/file");
    ssdSet(self->note, path, true, stvar(strref, name));
    strNConcat(&path, _S"states/", self->set, _S"/counter");
    ssdSet(self->note, path, true, stvar(int64, ssdVal(int64, info, _S"counter", 0)));
    if (ssdStringOut(info, _S"run/id", &run)) {
        strNConcat(&path, _S"states/", self->set, _S"/run");
        ssdSet(self->note, path, true, stvar(string, run));
    }
    partsMerge(parts, info, _S"parts");
    strNConcat(&path, _S"states/", self->set, _S"/parts");
    partsStore(self->note, path, parts);
    objRelease(&parts);
    strDestroy(&path);
    strDestroy(&run);
}

void syncDropNote(Backup* self)
{
    string dir = 0, name = 0, path = 0;
    strConcat(&dir, self->root, _S"/computers");
    strConcat(&name, self->install, _S".json");
    pathJoin(&path, dir, name);
    if (fsExist(path))
        bkDeleteFile(dir, name);
    objRelease(&self->note);
    withWriteLock (&self->lock) {
        saClear(&self->computers);
    }
    strDestroy(&dir);
    strDestroy(&name);
    strDestroy(&path);
}

// How far the marks for deleted runs were read, for those who wait to remove theirs. One number is only
// enough if none of the marks is still on its way.
static void noteRead(Backup* self, SyncComputer* other)
{
    string dir = 0, path = 0;
    sa_string names;
    int64 counter = ssdVal(int64, other->note, _S"counter", 0);
    int32 marks   = 0;
    strNConcat(&dir, self->root, _S"/deleted/", other->install);
    bkListFiles(&names, dir, _S"", _S".json");
    foreach (sarray, idx, string, name, names) {
        pathJoin(&path, dir, name);
        SSDNode* mark = bkReadJson(path);
        if (mark && ssdVal(int64, mark, _S"counter", 0) <= counter)
            marks++;
        objRelease(&mark);
    }
    if (marks >= ssdVal(int32, other->note, _S"marks", 0)) {
        strConcat(&path, _S"read/", other->install);
        ssdSet(self->note, path, true, stvar(int64, counter));
    }
    saDestroy(&names);
    strDestroy(&dir);
    strDestroy(&path);
}

// The counters of the run in the last state, so that others can tell whether they have all of it
static void noteRuns(Backup* self)
{
    string path = 0, run = 0;
    strNConcat(&path, _S"states/", self->set, _S"/run");
    if (self->index && !strEmpty(self->set) && ssdStringOut(self->note, path, &run)) {
        SSDNode* parts = partsCreate();
        bkRunPath(&path, run, _S"parts");
        partsMerge(parts, self->index, path);
        strNConcat(&path, _S"states/", self->set, _S"/runparts");
        partsStore(self->note, path, parts);
        objRelease(&parts);
    }
    strDestroy(&path);
    strDestroy(&run);
}

// Whether something of it is different where the user can see it
static bool looksDifferent(SyncComputer* a, SyncComputer* b)
{
    return !strEq(a->install, b->install) || !strEq(a->name, b->name) || a->time != b->time ||
        a->playing != b->playing;
}

void syncReadNotes(Backup* self, sa_SyncComputer* out)
{
    string dir = 0, path = 0, install = 0;
    sa_string names;
    saInit(out, object, 4);
    strConcat(&dir, self->root, _S"/computers");
    bkListFiles(&names, dir, _S"", _S".json");
    foreach (sarray, idx, string, name, names) {
        pathJoin(&path, dir, name);
        pathRemoveExt(&install, name);
        SSDNode* note = bkReadJson(path);
        if (!note)
            continue;
        SyncComputer* computer = synccomputerCreate();
        strDup(&computer->install, install);
        ssdStringOut(note, _S"name", &computer->name);
        if (strEmpty(computer->name))
            strDup(&computer->name, install);
        computer->time    = ssdVal(int64, note, _S"time", 0);
        computer->playing = ssdVal(int64, note, _S"playing", 0);
        computer->self    = strEq(install, self->install);
        computer->note    = note;
        saPushC(out, object, &computer);
    }
    saDestroy(&names);

    bool changed = false;
    withWriteLock (&self->lock) {
        changed = saSize(self->computers) != saSize(*out);
        foreach (sarray, cidx, SyncComputer*, computer, *out) {
            changed = changed || looksDifferent(self->computers.a[cidx], computer);
        }
        saClear(&self->computers);
        foreach (sarray, cidx, SyncComputer*, computer, *out) {
            saPush(&self->computers, object, computer);
        }
    }
    if (changed && !bkStopping(self)) {
        ssuiUpdateSettings(self->ss->ui, _S"backup");
        ssuiUpdateMain(self->ss->ui, _S"gameinfo");
    }
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&install);
}

void syncWriteNote(Backup* self)
{
    if (!backupSyncEnabled(self))
        return;

    string path = 0, dir = 0, text = 0, name = 0;
    sa_SyncComputer computers;
    sa_string marks;
    loadNote(self);
    SSDNode* note = self->note;

    backupGetName(self, &name);
    if (strEmpty(name))
        computerName(&name);
    ssdSet(note, _S"format", true, stvar(int32, BACKUP_FORMAT));
    ssdSet(note, _S"name", true, stvar(string, name));
    int64 since = restorePlaying(self->ss) ? ssdVal(int64, note, _S"playing", 0) : 0;
    if (since == 0 && restorePlaying(self->ss))
        since = clockWall();
    ssdSet(note, _S"playing", true, stvar(int64, since));

    strNConcat(&dir, self->root, _S"/deleted/", self->install);
    bkListFiles(&marks, dir, _S"", _S".json");
    ssdSet(note, _S"marks", true, stvar(int32, saSize(marks)));
    saDestroy(&marks);
    strConcat(&path, _S"backup/counter/", self->install);
    ssdSet(note, _S"counter", true, stvar(int64, ssdVal(int64, self->ss->settings, path, 0)));

    ssdRemove(note, _S"read");
    backupGetComputers(self, &computers);
    foreach (sarray, idx, SyncComputer*, computer, computers) {
        if (!computer->self)
            noteRead(self, computer);
    }
    noteRuns(self);

    // the time alone is no reason to upload it again
    ssdRemove(note, _S"time");
    jsonTreeToString(&text, note, JSON_Pretty);
    ssdSet(note, _S"time", true, stvar(int64, clockWall()));
    bool changed = !strEq(text, self->notetext);
    if (changed) {
        strConcat(&dir, self->root, _S"/computers");
        notePath(self, &path);
        SSDNode* tree = ssdClone(note, NULL);
        ssdRemove(tree, _S"folder");   // that is nobody else's business
        if ((fsIsDir(dir) || fsCreateAll(dir)) && bkWriteJson(path, tree))
            strDup(&self->notetext, text);
        else
            logFmt(Warn, _S"Backup: Can't write ${string}", stvar(string, path));
        objRelease(&tree);
    }
    saDestroy(&computers);
    if (changed) {
        // with what has just been written about this one
        syncReadNotes(self, &computers);
        saDestroy(&computers);
    }
    strDestroy(&path);
    strDestroy(&dir);
    strDestroy(&text);
    strDestroy(&name);
}

/* ---------- Computers that are gone ---------- */

static void deleteAll(strref dir, bool dated)
{
    sa_string names;
    sa_int64 times;
    if (dated) {
        bkListDated(&names, &times, dir);
        saDestroy(&times);
    } else {
        bkListFiles(&names, dir, _S"", _S".json");
    }
    foreach (sarray, idx, string, name, names) {
        bkDeleteFile(dir, name);
    }
    saDestroy(&names);
    // unless there is something else in it
    if (fsIsDir(dir))
        fsRemoveDir(dir);
}

// The runs that it has deleted stay deleted, for those that don't know yet
static void takeMarks(Backup* self, strref dir, sqlite3* db)
{
    string path = 0, uid = 0;
    sa_string names;
    bkListFiles(&names, dir, _S"", _S".json");
    foreach (sarray, idx, string, name, names) {
        pathJoin(&path, dir, name);
        pathRemoveExt(&uid, name);
        SSDNode* mark = bkReadJson(path);
        if (mark && !recordExists(db, uid)) {
            strNConcat(&path, self->root, _S"/deleted/", self->install, _S"/", name);
            if (!fsExist(path))
                bkMarkDeleted(self, uid, ssdVal(int64, mark, _S"time", clockWall()));
        }
        objRelease(&mark);
    }
    saDestroy(&names);
    strDestroy(&path);
    strDestroy(&uid);
}

static void deleteRecords(Backup* self, strref install)
{
    string root = 0, dir = 0, path = 0, prefix = 0;
    sa_string uids, names;
    strConcat(&root, self->root, _S"/runs");
    strConcat(&prefix, install, _S"-");
    bkListDirs(&uids, root);
    foreach (sarray, uidx, string, uid, uids) {
        pathJoin(&dir, root, uid);
        bkListFiles(&names, dir, prefix, _S".zip");
        foreach (sarray, idx, string, name, names) {
            // one that couldn't be read may be the only copy of something
            strNConcat(&path, _S"seen/", uid, _S"/", name);
            if (ssdVal(int32, self->index, path, 0) == 0)
                continue;
            bkDeleteFile(dir, name);
            ssdRemove(self->index, path);
            bkRunPath(&path, uid, _S"parts");
            if (ssdCount(self->index, path, false) > 0) {
                bkRunPath(&path, uid, _S"gone");
                ssdSet(self->index, path, true, stvar(bool, true));
            }
        }
        if (saSize(names) > 0 && fsIsDir(dir))
            fsRemoveDir(dir);
        saDestroy(&names);
    }
    saDestroy(&uids);
    strDestroy(&root);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&prefix);
}

bool syncForget(Backup* self, strref install)
{
    string dir = 0, sub = 0, name = 0;
    sa_SyncComputer computers;
    sa_string sets;
    bool known = false;

    syncReadNotes(self, &computers);
    foreach (sarray, idx, SyncComputer*, computer, computers) {
        known = known || (!computer->self && strEq(computer->install, install));
    }
    sqlite3* db = known && !restorePlaying(self->ss) ? recordOpenDb(self->ss) : NULL;
    bool ret    = db && bkWriteRuns(self, BACKUP_Start, db);
    if (ret) {
        syncRuns(self, db, computers);
        syncRunFiles(self, db, true);
        syncPictures(self, db, true, true);

        strNConcat(&dir, self->root, _S"/deleted/", install);
        takeMarks(self, dir, db);
        bkDeletedRuns(self, db);
        deleteAll(dir, false);
        deleteRecords(self, install);
        syncForgetRunFiles(self, install);
        syncForgetPictures(self, install);
        kcSync(self, true);
        kcForget(self, install);
        bkSaveIndex(self);

        strNConcat(&dir, self->root, _S"/states/", install);
        bkListDirs(&sets, dir);
        foreach (sarray, sidx, string, set, sets) {
            pathJoin(&sub, dir, set);
            deleteAll(sub, true);
        }
        saDestroy(&sets);
        if (fsIsDir(dir))
            fsRemoveDir(dir);
        strNConcat(&dir, self->root, _S"/database/", install);
        deleteAll(dir, true);
        strConcat(&dir, self->root, _S"/computers");
        strConcat(&name, install, _S".json");
        bkDeleteFile(dir, name);

        // whatever only that one had a file of
        ret = bkWriteRuns(self, BACKUP_Start, db);
        syncRunFiles(self, db, true);
    }
    sqlite3_close(db);
    saDestroy(&computers);
    syncReadNotes(self, &computers);
    saDestroy(&computers);
    syncWriteNote(self);
    strDestroy(&dir);
    strDestroy(&sub);
    strDestroy(&name);
    return ret;
}
