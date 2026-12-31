#include <cx/format.h>
#include <cx/log.h>
#include <cx/time.h>
#include <sqlite3.h>
#include "backup/backup_private.h"
#include "backup/record.h"
#include "backup/restore.h"

// What is in the folders of the runs, except for screenshots: saved games and logs. Each computer has a
// file for each run with what the files of others don't have, folders/<run>/<installation>-<n>.zip.
//
// The index has these under folders/<run>:
//   print         what was there when nothing was left to do
//   had           the run has had a folder here
//   seen/<file>   which of the others' files were looked at, as FileSeen

#define MAX_HELD (1024 * 1024)   // files up to this size aren't read twice

enum FileSeen {
    SEEN_Taken   = 1,
    SEEN_Waiting = 2,   // for the run, or for the rest of the file
};

typedef struct FolderFile {
    string name;
    string hash;
    int64 size;
    int64 time;
    Buffer data;    // of one that was just read, unless it's large
} FolderFile;
saDeclare(FolderFile);

typedef struct RunPack {
    string name;
    bool own;
    SSDNode* info;   // NULL if it can't be read
} RunPack;
saDeclare(RunPack);

/* ---------- Lists ---------- */

void bkListRuns(sa_RunRef* out, sqlite3* db)
{
    sqlite3_stmt* s = NULL;
    saInit(out, opaque(RunRef), 256);
    if (sqlite3_prepare_v2(db, "SELECT runid, uid, rundir FROM runs WHERE uid <> '' ORDER BY start DESC", -1, &s, NULL) ==
        SQLITE_OK) {
        while (sqlite3_step(s) == SQLITE_ROW) {
            RunRef run = { .runid = sqlite3_column_int64(s, 0) };
            strCopy(&run.uid, (strref)sqlite3_column_text(s, 1));
            if (sqlite3_column_type(s, 2) == SQLITE_TEXT)
                strCopy(&run.folder, (strref)sqlite3_column_text(s, 2));
            saPush(out, opaque, run);
        }
    }
    sqlite3_finalize(s);
}

void bkListRunsDestroy(sa_RunRef* list)
{
    for (int32 i = 0; i < saSize(*list); i++) {
        strDestroy(&list->a[i].uid);
        strDestroy(&list->a[i].folder);
    }
    saDestroy(list);
}

bool bkRunFolder(Backup* self, string* out, const RunRef* run)
{
    strClear(out);
    if (!bkSafeName(run->folder))
        return false;
    strNConcat(out, self->ss->basedir, RUNDIR_FILENAME, _S"/", run->folder);
    return true;
}

// Whether something in the folder of a run is a file of ours. Whatever else is there stays where it is,
// and nothing else is taken from other computers.
static bool isRunFile(strref name)
{
    static const char* exts[] = { ".sav", ".sav.subspace", ".csv", ".jsonl", ".json", ".txt" };
    bool ret                  = false;
    string lower              = 0;
    strDup(&lower, name);
    strLower(&lower);
    for (int i = 0; i < sizeof(exts) / sizeof(exts[0]); i++)
        ret = ret || strEndsWith(lower, (strref)exts[i]);
    strDestroy(&lower);
    return ret && bkSafeName(name);
}

static void listFolder(sa_FolderFile* out, strref dir)
{
    FSSearchIter iter;
    saInit(out, opaque(FolderFile), 32);
    if (strEmpty(dir) || !fsIsDir(dir))
        return;
    if (fsSearchInit(&iter, dir, NULL, true)) {
        while (fsSearchValid(&iter)) {
            if (iter.type == FS_File && isRunFile(iter.name) && iter.stat.size <= MAX_HASHED) {
                FolderFile file = { .size = iter.stat.size, .time = iter.stat.modified };
                strDup(&file.name, iter.name);
                saPush(out, opaque, file);
            }
            fsSearchNext(&iter);
        }
    }
    fsSearchFinish(&iter);
}

static void listFolderDestroy(sa_FolderFile* list)
{
    for (int32 i = 0; i < saSize(*list); i++) {
        strDestroy(&list->a[i].name);
        strDestroy(&list->a[i].hash);
        bufDestroy(&list->a[i].data);
    }
    saDestroy(list);
}

static void packsDir(Backup* self, string* out, strref uid)
{
    strNConcat(out, self->root, _S"/folders/", uid);
}

static void indexPath(string* out, strref uid, strref what)
{
    strNConcat(out, _S"folders/", uid, strEmpty(what) ? _S"" : _S"/", what);
}

static void seenPath(string* out, strref uid, strref name)
{
    strNConcat(out, _S"folders/", uid, _S"/seen/", name);
}

// What the files here and in the backup folder are, as far as that shows without reading them. How far the
// run has come is part of it, as it decides on what is taken.
static void printOf(string* out, strref dir, sa_string packs, SSDNode* parts)
{
    string text = 0;
    strFromInt64(&text, partsSum(parts), 10);
    sa_FolderFile files;
    listFolder(&files, dir);
    foreach (sarray, idx, FolderFile, file, files) {
        strFormat(out, _S"|${int}|${int}|", stvar(int64, file.size), stvar(int64, file.time));
        strNConcat(&text, text, file.name, *out);
    }
    foreach (sarray, pidx, string, name, packs) {
        strNConcat(&text, text, name, _S"|");
    }
    packHash(out, (const uint8*)strC(text), strLen(text));
    listFolderDestroy(&files);
    strDestroy(&text);
}

/* ---------- What a file says ---------- */

static void readPacks(Backup* self, sa_RunPack* out, strref dir, sa_string names)
{
    string path = 0, own = 0;
    strConcat(&own, self->install, _S"-");
    saInit(out, opaque(RunPack), 4);
    foreach (sarray, idx, string, name, names) {
        RunPack pack = { .own = strBeginsWith(name, own) };
        strDup(&pack.name, name);
        pathJoin(&path, dir, name);
        pack.info = packInfo(path);
        saPush(out, opaque, pack);
    }
    strDestroy(&path);
    strDestroy(&own);
}

static void readPacksDestroy(sa_RunPack* list)
{
    for (int32 i = 0; i < saSize(*list); i++) {
        strDestroy(&list->a[i].name);
        objRelease(&list->a[i].info);
    }
    saDestroy(list);
}

static void listed(SSDNode* info, int32 idx, FolderFile* out)
{
    string path = 0;
    strFormat(&path, _S"files[${int}]/name", stvar(int32, idx));
    ssdStringOut(info, path, &out->name);
    strFormat(&path, _S"files[${int}]/sha256", stvar(int32, idx));
    ssdStringOut(info, path, &out->hash);
    strFormat(&path, _S"files[${int}]/time", stvar(int32, idx));
    out->time = ssdVal(int64, info, path, 0);
    strDestroy(&path);
}

// Adds what is in some of them to a table: the hash and the name
static void addKnown(hashtable* out, sa_RunPack packs, bool own)
{
    string key      = 0;
    FolderFile file = { 0 };
    foreach (sarray, idx, RunPack, pack, packs) {
        int32 count = pack.info && pack.own == own ? ssdCount(pack.info, _S"files", false) : 0;
        for (int32 i = 0; i < count; i++) {
            listed(pack.info, i, &file);
            strNConcat(&key, file.hash, _S"|", file.name);
            htInsert(out, string, key, none, NULL);
        }
    }
    strDestroy(&key);
    strDestroy(&file.name);
    strDestroy(&file.hash);
}

/* ---------- One run ---------- */

// Puts what is new in a file of another computer in the folder of the run
static bool takePack(Backup* self, strref path, SSDNode* info, strref dir)
{
    string dest = 0, hash = 0;
    int32 count  = ssdCount(info, _S"files", false);
    int32 wanted = 0;
    bool ret     = true;
    if (count == 0)
        return true;

    FolderFile* files = xaAlloc(count * sizeof(FolderFile), XA_Zero);
    PackFile* data    = xaAlloc(count * sizeof(PackFile), XA_Zero);
    for (int32 i = 0; i < count; i++) {
        FSStat stat      = { 0 };
        FolderFile* file = &files[wanted];
        listed(info, i, file);
        if (!isRunFile(file->name))
            continue;
        pathJoin(&dest, dir, file->name);
        if (fsStat(dest, &stat) == FS_File) {
            // all of it belongs to the same course of the run, so the newer one is the one to have
            if (stat.modified >= file->time || (bkHashFile(&hash, NULL, dest, NULL) && strEq(hash, file->hash)))
                continue;
        }
        data[wanted].name = file->name;
        wanted++;
    }

    if (wanted > 0) {
        SSDNode* read = packRead(path, data, wanted);
        ret           = read && (fsIsDir(dir) || fsCreateAll(dir));
        for (int32 i = 0; ret && i < wanted; i++) {
            pathJoin(&dest, dir, data[i].name);
            ret = data[i].data && bkPutFile(dest, &data[i]);
        }
        if (ret)
            logFmt(Info,
                   _S"Backup: Took ${int} files of a run from another computer to ${string}",
                   stvar(int32, wanted),
                   stvar(strref, dir));
        packFilesDestroy(data, wanted);
        objRelease(&read);
    }

    for (int32 i = 0; i < count; i++) {
        strDestroy(&files[i].name);
        strDestroy(&files[i].hash);
    }
    xaFree(files);
    xaFree(data);
    strDestroy(&dest);
    strDestroy(&hash);
    return ret;
}

// Adds files that were in one of ours, but that aren't in the folder of the run anymore
static void carryOver(Pack* pack, strref packs, const RunPack* old, hashtable* have)
{
    string path = 0;
    FolderFile file = { 0 };
    pathJoin(&path, packs, old->name);
    int32 count = old->info ? ssdCount(old->info, _S"files", false) : 0;
    for (int32 i = 0; i < count; i++) {
        listed(old->info, i, &file);
        if (htHasKey(*have, string, file.name))
            continue;
        PackFile data = { .name = file.name };
        SSDNode* info = packRead(path, &data, 1);
        if (info) {
            packAdd(pack, file.name, data.data, data.time);
            htInsert(have, string, file.name, none, NULL);
        }
        packFilesDestroy(&data, 1);
        objRelease(&info);
    }
    strDestroy(&path);
    strDestroy(&file.name);
    strDestroy(&file.hash);
}

// Writes the file of this computer for a run, if there is anything that no file has
static bool writePack(Backup* self, const RunRef* run, strref dir, strref packs, sa_RunPack list)
{
    string path = 0, key = 0;
    bool ret  = true;
    bool need = false;
    int32 own = 0;
    hashtable ours, others, have;
    sa_FolderFile files;
    SSDNode* parts = partsCreate();

    foreach (sarray, pidx, RunPack, pack, list) {
        own += pack.own;
    }
    need = own > 1;
    htInit(&ours, string, none, 64);
    htInit(&others, string, none, 64);
    htInit(&have, string, none, 64);
    addKnown(&ours, list, true);
    addKnown(&others, list, false);

    // what is only in a file of another computer doesn't have to be there twice
    listFolder(&files, dir);
    for (int32 i = 0; i < saSize(files); i++) {
        FolderFile* file = &files.a[i];
        pathJoin(&path, dir, file->name);
        ret = bkHashFile(&file->hash, &file->data, path, &file->time) && ret;
        if (bufLen(file->data) > MAX_HELD)
            bufDestroy(&file->data);
        strNConcat(&key, file->hash, _S"|", file->name);
        htInsert(&have, string, file->name, none, NULL);
        if (htHasKey(ours, string, key))
            continue;
        if (htHasKey(others, string, key))
            strClear(&file->hash);
        else
            need = true;
    }

    // others can only tell from these whether they have the same run
    bkRunPath(&path, run->uid, _S"parts");
    partsMerge(parts, self->index, path);
    if (need && ret)
        ret = partsCount(parts) > 0;
    if (need && ret) {
        Pack pack;
        SSDNode* info = bkMakeInfo(self, _S"files", run->uid, clockWall());
        partsStore(info, _S"parts", parts);
        ssdSet(info, _S"folder", true, stvar(string, run->folder));
        strFormat(&path,
                  _S"${string}/${string}-${0int(8)}.zip",
                  stvar(strref, packs),
                  stvar(string, self->install),
                  stvar(int64, ssdVal(int64, info, _S"counter", 0)));
        ret = fsIsDir(packs) || fsCreateAll(packs);
        packBegin(&pack, path);
        foreach (sarray, idx, FolderFile, file, files) {
            if (strEmpty(file.hash))
                continue;
            pathJoin(&key, dir, file.name);
            if (file.data)
                packAdd(&pack, file.name, file.data, file.time);
            else
                packAddFile(&pack, file.name, key);
        }
        for (int32 i = saSize(list) - 1; i >= 0; i--) {
            if (list.a[i].own)
                carryOver(&pack, packs, &list.a[i], &have);
        }
        ret = packEnd(&pack, info) && ret;
        objRelease(&info);
        if (!ret)
            logFmt(Error, _S"Backup: Can't write ${string}", stvar(string, path));
        for (int32 i = 0; ret && i < saSize(list); i++) {
            if (list.a[i].own)
                bkDeleteFile(packs, list.a[i].name);
        }
    }

    listFolderDestroy(&files);
    htDestroy(&ours);
    htDestroy(&others);
    htDestroy(&have);
    objRelease(&parts);
    strDestroy(&path);
    strDestroy(&key);
    return ret;
}

// @return Whether the index is different now
static bool oneRun(Backup* self, const RunRef* run, bool haspacks, bool take)
{
    string dir = 0, packs = 0, path = 0, print = 0, was = 0, folder = 0;
    bool ret = false;
    sa_string names;
    SSDNode* parts = partsCreate();
    packsDir(self, &packs, run->uid);
    bkRunFolder(self, &dir, run);
    if (haspacks)
        bkListFiles(&names, packs, _S"", _S".zip");
    else
        saInit(&names, string, 1);
    bkRunPath(&path, run->uid, _S"parts");
    partsMerge(parts, self->index, path);
    printOf(&print, dir, names, parts);
    indexPath(&path, run->uid, _S"print");
    ssdStringOut(self->index, path, &was);
    if (strEq(print, was))
        goto out;

    ret          = true;
    bool there   = !strEmpty(dir) && fsIsDir(dir);
    bool waiting = false;
    indexPath(&path, run->uid, _S"had");
    bool had       = ssdVal(bool, self->index, path, false);
    RunRef now     = *run;   // its strings are still those of run
    SSDNode* seen  = ssdCreateHashtable();
    sa_RunPack list;
    readPacks(self, &list, packs, names);

    foreach (sarray, idx, RunPack, pack, list) {
        if (pack.own)
            continue;
        seenPath(&path, run->uid, pack.name);
        int32 state = ssdVal(int32, self->index, path, 0);
        if (state != SEEN_Taken && !take) {
            waiting = true;
        } else if (state != SEEN_Taken) {
            SSDNode* theirs = partsCreate();
            partsMerge(theirs, pack.info, _S"parts");
            state = SEEN_Waiting;
            if (had && !there) {
                state = SEEN_Taken;   // the user has deleted the folder
            } else if (!pack.info) {
                waiting = true;       // it isn't complete
            } else if (partsCount(theirs) > 0 && partsCovers(parts, theirs) &&
                       ssdVal(int32, pack.info, _S"format", 0) <= BACKUP_FORMAT) {
                if (strEmpty(dir) && ssdStringOut(pack.info, _S"folder", &folder) &&
                    recordFolder(&folder, self->ss, run->runid, folder)) {
                    now.folder = folder;
                    bkRunFolder(self, &dir, &now);
                }
                pathJoin(&path, packs, pack.name);
                if (!strEmpty(dir) && takePack(self, path, pack.info, dir))
                    state = SEEN_Taken;
                else
                    waiting = true;
            }
            objRelease(&theirs);
        }
        if (state != 0)
            ssdSet(seen, pack.name, true, stvar(int32, state));
    }

    bool ok = strEmpty(dir) || !fsIsDir(dir) || writePack(self, &now, dir, packs, list);

    indexPath(&path, run->uid, NULL);
    ssdRemove(self->index, path);
    if (ok && !waiting) {
        saDestroy(&names);
        bkListFiles(&names, packs, _S"", _S".zip");
        printOf(&print, dir, names, parts);
        indexPath(&path, run->uid, _S"print");
        ssdSet(self->index, path, true, stvar(string, print));
    }
    if (had || (!strEmpty(dir) && fsIsDir(dir))) {
        indexPath(&path, run->uid, _S"had");
        ssdSet(self->index, path, true, stvar(bool, true));
    }
    if (ssdCount(seen, NULL, false) > 0) {
        indexPath(&path, run->uid, _S"seen");
        ssdGraft(self->index, path, seen, NULL);
    }
    readPacksDestroy(&list);
    objRelease(&seen);

out:
    objRelease(&parts);
    saDestroy(&names);
    strDestroy(&dir);
    strDestroy(&packs);
    strDestroy(&path);
    strDestroy(&print);
    strDestroy(&was);
    strDestroy(&folder);
    return ret;
}

/* ---------- All of them ---------- */

// Those for runs that aren't here. They may come later, or were deleted.
static bool noteUnknown(Backup* self, sa_string dirs, hashtable here)
{
    string packs = 0, path = 0;
    bool ret = false;
    sa_string names, gone;
    foreach (sarray, didx, string, uid, dirs) {
        if (htHasKey(here, string, uid))
            continue;
        packsDir(self, &packs, uid);
        bkListFiles(&names, packs, _S"", _S".zip");
        foreach (sarray, idx, string, name, names) {
            seenPath(&path, uid, name);
            if (ssdVal(int32, self->index, path, 0) == 0) {
                ssdSet(self->index, path, true, stvar(int32, SEEN_Waiting));
                ret = true;
            }
        }
        saDestroy(&names);
    }

    // nothing has to be remembered about those that are gone from both
    SSDNode* known = ssdSubtree(self->index, _S"folders", SSD_Create_None);
    if (known) {
        saInit(&gone, string, 4);
        foreach (ssd, iter, kidx, key, val, known) {
            if (!htHasKey(here, strref, key) && saFind(dirs, strref, key) < 0)
                saPush(&gone, strref, key);
        }
        foreach (sarray, gidx, string, uid, gone) {
            ssdRemove(known, uid);
            ret = true;
        }
        saDestroy(&gone);
        objRelease(&known);
    }
    strDestroy(&packs);
    strDestroy(&path);
    return ret;
}

void syncRunFiles(Backup* self, sqlite3* db, bool take)
{
    // a file says what the run was, so the run has to be written first
    if (!backupSyncsWhat(self, SYNCWHAT_RunFiles) || self->unfinished || restorePlaying(self->ss))
        return;

    string root = 0;
    bool dirty = false, left = false;
    sa_RunRef runs;
    sa_string dirs;
    hashtable here;
    bkLoadIndex(self);
    bkListRuns(&runs, db);
    strConcat(&root, self->root, _S"/folders");
    bkListDirs(&dirs, root);
    htInit(&here, string, none, 512);
    foreach (sarray, idx, RunRef, run, runs) {
        htInsert(&here, string, run.uid, none, NULL);
        if (left || bkOutOfTime(self)) {
            left = true;
            continue;
        }
        dirty = oneRun(self, &runs.a[idx], saFind(dirs, string, run.uid) >= 0, take) || dirty;
    }
    if (saSize(runs) > 0 && take)
        dirty = noteUnknown(self, dirs, here) || dirty;
    if (dirty)
        bkSaveIndex(self);
    self->filesleft = self->filesleft || left;

    htDestroy(&here);
    saDestroy(&dirs);
    bkListRunsDestroy(&runs);
    strDestroy(&root);
}

bool syncHasRunFiles(Backup* self)
{
    if (!backupSyncsWhat(self, SYNCWHAT_RunFiles))
        return false;

    string root = 0, dir = 0, path = 0, own = 0;
    bool ret = false;
    sa_string dirs, names;
    bkLoadIndex(self);
    strConcat(&own, self->install, _S"-");
    strConcat(&root, self->root, _S"/folders");
    bkListDirs(&dirs, root);
    foreach (sarray, didx, string, uid, dirs) {
        packsDir(self, &dir, uid);
        bkListFiles(&names, dir, _S"", _S".zip");
        foreach (sarray, idx, string, name, names) {
            seenPath(&path, uid, name);
            ret = ret || (!strBeginsWith(name, own) && ssdVal(int32, self->index, path, 0) == 0);
        }
        saDestroy(&names);
        if (ret)
            break;
    }
    saDestroy(&dirs);
    strDestroy(&root);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&own);
    return ret;
}

void syncDropRunFiles(Backup* self, strref uid)
{
    string dir = 0;
    sa_string names;
    packsDir(self, &dir, uid);
    if (fsIsDir(dir)) {
        bkOwnRecords(self, &names, dir);
        foreach (sarray, idx, string, name, names) {
            bkDeleteFile(dir, name);
        }
        saDestroy(&names);
        fsRemoveDir(dir);   // unless another installation has something there
    }
    indexPath(&dir, uid, NULL);
    ssdRemove(self->index, dir);
    strDestroy(&dir);
}

void syncForgetRunFiles(Backup* self, strref install)
{
    string root = 0, dir = 0, path = 0, prefix = 0;
    sa_string dirs, names;
    strConcat(&root, self->root, _S"/folders");
    strConcat(&prefix, install, _S"-");
    bkListDirs(&dirs, root);
    foreach (sarray, didx, string, uid, dirs) {
        packsDir(self, &dir, uid);
        bkListFiles(&names, dir, prefix, _S".zip");
        foreach (sarray, idx, string, name, names) {
            // one that wasn't taken may be the only copy of something
            seenPath(&path, uid, name);
            if (ssdVal(int32, self->index, path, 0) != SEEN_Taken)
                continue;
            bkDeleteFile(dir, name);
            ssdRemove(self->index, path);
            // what only that one had goes to the file of this computer
            indexPath(&path, uid, _S"print");
            ssdRemove(self->index, path);
        }
        if (saSize(names) > 0 && fsIsDir(dir))
            fsRemoveDir(dir);
        saDestroy(&names);
    }
    saDestroy(&dirs);
    strDestroy(&root);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&prefix);
}

void syncMeasureRunFiles(Backup* self, const RunRef* run, SyncSize* out)
{
    string dir = 0;
    sa_FolderFile files;
    if (bkRunFolder(self, &dir, run)) {
        listFolder(&files, dir);
        foreach (sarray, idx, FolderFile, file, files) {
            out->count++;
            out->bytes += file.size;
        }
        listFolderDestroy(&files);
    }
    strDestroy(&dir);
}
