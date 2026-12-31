#include <cx/format.h>
#include <cx/log.h>
#include <cx/time.h>
#include <sqlite3.h>
#include "backup/backup_private.h"
#include "backup/record.h"
#include "backup/restore.h"
#include "db/schema.h"
#include "run/rundb.h"
#include "run/runinfo.h"
#include "ui/subspaceui.h"
#include "util/uniqueid.h"

#define SLOW_READ timeS(5)   // the folder is there, but the files in it are not

// How a run stands somewhere: in the history, or in a file of another computer
typedef struct RunVer {
    SSDNode* parts;
    string by;        // who has changed it last
    string print;     // empty if it was made with other tables
    Buffer data;
    bool local;
    bool edited;      // data has a category or notes from another one
} RunVer;
saDeclare(RunVer);

typedef struct SyncRuns {
    Backup* self;
    sqlite3* db;
    SSDNode* marks;     // the counters of all marks, by run and installation
    sa_string taken;    // the runs whose print has to be noted
    sa_int64 changed;   // the runs that aren't what they were
    bool again;         // some have to be written
} SyncRuns;

static void verDestroy(RunVer* ver)
{
    objRelease(&ver->parts);
    strDestroy(&ver->by);
    strDestroy(&ver->print);
    bufDestroy(&ver->data);
}

static void dropVer(sa_RunVer* list, int32 idx)
{
    verDestroy(&list->a[idx]);
    saRemove(list, idx);
}

static void dropAll(sa_RunVer* list)
{
    while (saSize(*list) > 0) dropVer(list, saSize(*list) - 1);
    saDestroy(list);
}

/* ---------- Marks ---------- */

static SSDNode* readMarks(Backup* self)
{
    string root = 0, dir = 0, path = 0, uid = 0;
    SSDNode* ret = ssdCreateHashtable();
    sa_string installs, names;
    strConcat(&root, self->root, _S"/deleted");
    bkListDirs(&installs, root);
    foreach (sarray, iidx, string, install, installs) {
        pathJoin(&dir, root, install);
        bkListFiles(&names, dir, _S"", _S".json");
        foreach (sarray, nidx, string, name, names) {
            pathJoin(&path, dir, name);
            SSDNode* mark = bkReadJson(path);
            if (mark) {
                SSDNode* parts = partsCreate();
                partsMerge(parts, mark, _S"parts");
                pathRemoveExt(&uid, name);
                strNConcat(&path, uid, _S"/", install);
                partsStore(ret, path, parts);
                objRelease(&parts);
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
    return ret;
}

// Calls for each mark of a run: whether one of them has all of the counters, or what they have together
static bool lookAtMarks(SSDNode* marks, strref uid, SSDNode* covered, SSDNode* sum)
{
    bool ret = false;
    sa_string installs;
    SSDNode* mine = ssdSubtree(marks, uid, SSD_Create_None);
    if (!mine)
        return false;
    saInit(&installs, string, 2);
    foreach (ssd, iter, idx, key, val, mine) {
        saPush(&installs, strref, key);
    }
    foreach (sarray, iidx, string, install, installs) {
        SSDNode* parts = partsCreate();
        partsMerge(parts, mine, install);
        if (sum)
            partsMerge(sum, parts, NULL);
        // one without counters says nothing
        ret = ret || (covered && partsCount(parts) > 0 && partsCovers(parts, covered));
        objRelease(&parts);
    }
    saDestroy(&installs);
    objRelease(&mine);
    return ret;
}

void syncMarksOf(Backup* self, SSDNode* parts, strref uid)
{
    SSDNode* marks = readMarks(self);
    lookAtMarks(marks, uid, NULL, parts);
    objRelease(&marks);
}

static void followMarks(SyncRuns* s)
{
    string path = 0;
    sa_string uids;
    saInit(&uids, string, 8);
    foreach (ssd, iter, idx, key, val, s->marks) {
        saPush(&uids, strref, key);
    }
    foreach (sarray, uidx, string, uid, uids) {
        int64 runid = recordFind(s->db, uid);
        if (runid == 0)
            continue;
        SSDNode* parts = partsCreate();
        bkRunPath(&path, uid, _S"parts");
        partsMerge(parts, s->self->index, path);
        // if it was continued here in the meantime, it stays
        if (partsCount(parts) > 0 && lookAtMarks(s->marks, uid, parts, NULL) && rundbRemove(s->self->ss, runid)) {
            logFmt(Notice, _S"Backup: Run ${string} was deleted on another computer", stvar(string, uid));
            bkRunPath(&path, uid, NULL);
            ssdRemove(s->self->index, path);
            saPush(&s->changed, int64, runid);
        }
        objRelease(&parts);
    }
    saDestroy(&uids);
    strDestroy(&path);
}

/* ---------- One run ---------- */

static void localVer(SyncRuns* s, RunVer* out, strref uid)
{
    string path = 0;
    *out        = (RunVer) { .local = true, .parts = partsCreate() };
    bkRunPath(&path, uid, _S"parts");
    partsMerge(out->parts, s->self->index, path);
    bkRunPath(&path, uid, _S"by");
    ssdStringOut(s->self->index, path, &out->by);
    bkRunPath(&path, uid, _S"print");
    ssdStringOut(s->self->index, path, &out->print);
    strDestroy(&path);
}

static void setLocal(SyncRuns* s, strref uid, const RunVer* ver)
{
    string path = 0;
    bkRunPath(&path, uid, _S"by");
    ssdSet(s->self->index, path, true, stvar(string, ver->by));
    bkRunPath(&path, uid, _S"parts");
    partsStore(s->self->index, path, ver->parts);
    strDestroy(&path);
}

static bool put(SyncRuns* s, strref uid, const RunVer* ver, int64 runid)
{
    int64 now = recordImport(s->self->ss, ver->data, runid, uid, false);
    if (now == 0)
        return false;
    logFmt(Info,
           _S"Backup: ${string} run ${string} from another computer",
           stvar(strref, runid > 0 ? _S"Updated" : _S"Added"),
           stvar(strref, uid));
    setLocal(s, uid, ver);
    saPush(&s->taken, strref, uid);
    saPush(&s->changed, int64, now);
    return true;
}

// What this one has written about a run isn't what it is anymore
static void dropOwn(SyncRuns* s, strref uid)
{
    string dir = 0;
    sa_string names;
    strNConcat(&dir, s->self->root, _S"/runs/", uid);
    bkOwnRecords(s->self, &names, dir);
    foreach (sarray, idx, string, name, names) {
        bkDeleteFile(dir, name);
    }
    saDestroy(&names);
    strDestroy(&dir);
    syncDropRunFiles(s->self, uid);
}

// The run gets another id, as it was continued elsewhere too, and that one keeps it
static bool renameRun(SyncRuns* s, strref uid, int64 runid, strref fork)
{
    string path = 0;
    RunVer ver;
    localVer(s, &ver, uid);
    bool ret = recordRename(s->self->ss, runid, fork);
    if (ret) {
        logFmt(Notice,
               _S"Backup: Run ${string} was continued on two computers. This one is ${string} now.",
               stvar(strref, uid),
               stvar(strref, fork));
        setLocal(s, fork, &ver);
        saPush(&s->taken, strref, fork);
        bkRunPath(&path, uid, NULL);
        ssdRemove(s->self->index, path);
        dropOwn(s, uid);
        s->again = true;
    }
    verDestroy(&ver);
    strDestroy(&path);
    return ret;
}

static bool sameVer(const RunVer* a, const RunVer* b)
{
    return !strEmpty(a->print) && strEq(a->print, b->print);
}

static bool readLocal(SyncRuns* s, RunVer* ver, int64 runid)
{
    int64 rows;
    return ver->data || recordBuild(&ver->data, &rows, s->self->ss, runid);
}

// The user may have edited the same run on two computers
static void takeEdits(RunVer* ver, const RunVer* from)
{
    bool changed;
    if (sameVer(ver, from) || !recordMergeEdits(&ver->data, from->data, &changed) || !changed)
        return;
    ver->edited = true;
    strClear(&ver->print);
}

// Leaves those that nothing else has everything of
// @param was The one that has what is here, or -1
static void newestOnly(SyncRuns* s, sa_RunVer* list, int64 runid, int32* was)
{
    for (int32 i = 0; i < saSize(*list); i++) {
        for (int32 j = 0; j < saSize(*list); j++) {
            RunVer *a = &list->a[i], *b = &list->a[j];
            if (i == j)
                continue;
            bool covers = partsCovers(a->parts, b->parts);
            if (!covers && !partsCovers(b->parts, a->parts)) {
                // The counters may not tell all, as with copies of a database from before they were there.
                // If one continues where the other ends, it's the newer one.
                covers = sameVer(a, b);
                if (!covers && (!a->local || readLocal(s, a, runid)) && (!b->local || readLocal(s, b, runid)))
                    covers = recordContinues(a->data, b->data) &&
                        (!recordContinues(b->data, a->data) || strCmp(a->by, b->by) < 0);
                if (covers) {
                    takeEdits(a, b);
                    partsMerge(a->parts, b->parts, NULL);
                }
            }
            if (!covers)
                continue;
            if (*was == j)
                *was = i;
            if (*was > j)
                (*was)--;
            dropVer(list, j);
            if (i > j)
                i--;
            j--;
        }
    }
}

// Brings a run together with what others have of it
// @param in Theirs, which are used up
static bool mergeRun(SyncRuns* s, strref uid, sa_RunVer* in)
{
    bool ret     = true;
    int64 runid  = recordFind(s->db, uid);
    int32 was    = -1;
    RunVer local = { 0 };
    if (runid > 0)
        localVer(s, &local, uid);

    for (int32 i = saSize(*in) - 1; i >= 0; i--) {
        RunVer* ver = &in->a[i];
        if (runid > 0 && sameVer(ver, &local)) {
            // nothing but the counters is new
            partsMerge(local.parts, ver->parts, NULL);
            setLocal(s, uid, &local);
        }
        if (lookAtMarks(s->marks, uid, ver->parts, NULL) || (runid > 0 && partsCovers(local.parts, ver->parts)))
            dropVer(in, i);
    }
    if (saSize(*in) == 0) {
        verDestroy(&local);
        return true;
    }
    if (runid > 0)
        was = saPush(in, opaque, local);   // it owns that now
    newestOnly(s, in, runid, &was);

    // If there are several, they all have to agree on which one keeps the id
    int32 first = 0;
    for (int32 i = 1; i < saSize(*in); i++) {
        if (strCmp(in->a[i].by, in->a[first].by) < 0)
            first = i;
    }

    string fork  = 0;
    bool replace = false;
    if (runid > 0 && was != first) {
        RunVer* mine = &in->a[was];
        uniqueidForFork(&fork, uid, mine->by);
        if (!recordExists(s->db, fork)) {
            ret   = renameRun(s, uid, runid, fork);
            runid = 0;
        } else {
            // another computer has already given it that id, so it's brought together with that one
            ret         = readLocal(s, mine, runid);
            mine->local = false;
            replace     = true;
        }
    }

    // these first, as the last step may replace what is here
    for (int32 i = 0; ret && i < saSize(*in); i++) {
        if (i == first || in->a[i].local || (i == was && !replace))
            continue;
        sa_RunVer one;
        saInit(&one, opaque(RunVer), 1);
        saPush(&one, opaque, in->a[i]);
        in->a[i] = (RunVer) { 0 };
        uniqueidForFork(&fork, uid, one.a[0].by);
        ret      = mergeRun(s, fork, &one);
        s->again = true;
        dropAll(&one);
    }

    if (ret && !in->a[first].local)
        ret = put(s, uid, &in->a[first], runid);
    else if (ret)
        setLocal(s, uid, &in->a[first]);
    if (ret && in->a[first].local && in->a[first].edited) {
        // this one has both edits now, and writes that for everyone
        bool changed;
        ret      = recordTakeEdits(s->self->ss, runid, in->a[first].data, &changed);
        s->again = true;
        saPush(&s->changed, int64, runid);
    }
    if (ret && replace)
        dropOwn(s, uid);
    strDestroy(&fork);
    return ret;
}

/* ---------- The folder ---------- */

static void seenPath(string* out, strref uid, strref name)
{
    strNConcat(out, _S"seen/", uid, _S"/", name);
}

// The files of others for a run, and whether any of them wasn't read yet
static bool listOthers(Backup* self, sa_string* out, strref uid, sa_string* seen)
{
    string dir = 0, own = 0, path = 0;
    bool fresh = false;
    sa_string names;
    strNConcat(&dir, self->root, _S"/runs/", uid);
    strConcat(&own, self->install, _S"-");
    bkListFiles(&names, dir, _S"", _S".zip");
    saInit(out, string, 4);
    foreach (sarray, idx, string, name, names) {
        if (strBeginsWith(name, own))
            continue;
        saPush(out, string, name);
        seenPath(&path, uid, name);
        // it's worth another try with newer tables
        if (ssdVal(int32, self->index, path, 0) != DB_CURRENT_SCHEMA_VER)
            fresh = true;
        else if (seen)
            saPush(seen, string, path);
    }
    saDestroy(&names);
    strDestroy(&dir);
    strDestroy(&own);
    strDestroy(&path);
    return fresh;
}

static bool readVer(SyncRuns* s, RunVer* out, strref path, bool* newer)
{
    PackFile data = { .name = _S"run.db" };
    SSDNode* info = packRead(path, &data, 1);
    *out          = (RunVer) { 0 };
    *newer        = false;
    if (!info || !data.data) {
        packFilesDestroy(&data, 1);
        objRelease(&info);
        return false;
    }
    int32 schema = ssdVal(int32, info, _S"schema", 0);
    *newer       = schema > DB_CURRENT_SCHEMA_VER || ssdVal(int32, info, _S"format", 0) > BACKUP_FORMAT;
    out->parts   = partsCreate();
    partsMerge(out->parts, info, _S"parts");
    ssdStringOut(info, _S"by", &out->by);
    if (schema == DB_CURRENT_SCHEMA_VER)
        ssdStringOut(info, _S"print", &out->print);
    out->data = data.data;
    bool ret  = !*newer && partsCount(out->parts) > 0;
    if (!ret)
        verDestroy(out);
    objRelease(&info);
    return ret;
}

bool syncHasNew(Backup* self, sa_SyncComputer computers)
{
    bool ret   = false;
    string dir = 0;
    sa_string uids;
    bkLoadIndex(self);
    strConcat(&dir, self->root, _S"/runs");
    bkListDirs(&uids, dir);
    foreach (sarray, idx, string, uid, uids) {
        sa_string names;
        ret = listOthers(self, &names, uid, NULL);
        saDestroy(&names);
        if (ret)
            break;
    }
    saDestroy(&uids);

    // there are few marks, so it's enough that there is one for a run that is here
    sqlite3* db    = ret ? NULL : recordOpenDb(self->ss);
    SSDNode* marks = db ? readMarks(self) : NULL;
    if (marks) {
        sa_string marked;
        saInit(&marked, string, 4);
        foreach (ssd, iter, kidx, key, val, marks) {
            saPush(&marked, strref, key);
        }
        foreach (sarray, midx, string, uid, marked) {
            SSDNode* parts = partsCreate();
            bkRunPath(&dir, uid, _S"parts");
            partsMerge(parts, self->index, dir);
            ret = ret || (recordExists(db, uid) && lookAtMarks(marks, uid, parts, NULL));
            objRelease(&parts);
        }
        saDestroy(&marked);
    }
    objRelease(&marks);
    sqlite3_close(db);
    strDestroy(&dir);
    return ret;
}

static bool refresh(stvlist* cvars, stvlist* args)
{
    Subspace* ss = stvlNextPtr(cvars);
    if (!ss->ui->mainw || cvars->count < 2 || !stvarIs(&cvars->vars[1], sarray))
        return false;
    sa_int64 changed = *(sa_int64*)&cvars->vars[1].data.st_sarray;   // the closure has it

    // the one that is shown is read again
    RunInfo* run = subspaceRun(ss);
    if (run && saFind(changed, int64, run->runid) >= 0) {
        RunInfo* now = runinfoCreate(ss);
        if (runinfoLoadHistoric(now, run->runid)) {
            subspaceSetRun(ss, now);
            runinfoReplayLog(now, 0, 0);
        } else {
            subspaceClearRun(ss, run);
        }
        objRelease(&now);
    }
    objRelease(&run);
    return true;
}

void syncShowChanged(Backup* self, sa_int64 changed)
{
    cxuiPost(closureCreate(refresh, stvar(ptr, self->ss), stvar(sarray, changed)));
}

void syncRuns(Backup* self, sqlite3* db, sa_SyncComputer computers)
{
    // while FTL runs, the history is changed by it. And what was played here has to be written first, as
    // that is how it's known.
    if (self->unfinished || restorePlaying(self->ss))
        return;

    string dir = 0, path = 0;
    bool newer = false, dirty = false;
    SyncRuns s = { .self = self, .db = db, .marks = readMarks(self) };
    sa_string uids, seen;
    saInit(&s.taken, string, 8);
    saInit(&s.changed, int64, 8);
    saInit(&seen, string, 64);
    strConcat(&dir, self->root, _S"/runs");
    bkListDirs(&uids, dir);

    bool stopped = false;
    foreach (sarray, idx, string, uid, uids) {
        sa_string names;
        bool fresh = listOthers(self, &names, uid, &seen);
        if (fresh && !stopped && !bkOutOfTime(self)) {
            sa_RunVer in;
            sa_string read;
            saInit(&in, opaque(RunVer), 2);
            saInit(&read, string, 2);
            strNConcat(&dir, self->root, _S"/runs/", uid);
            foreach (sarray, nidx, string, name, names) {
                RunVer ver;
                bool newfile;
                int64 begin = clockTimer();
                pathJoin(&path, dir, name);
                bool ok = readVer(&s, &ver, path, &newfile);
                if (ok)
                    saPush(&in, opaque, ver);
                // one that can't be read may not be complete yet
                if (ok || newfile)
                    saPush(&read, string, name);
                newer = newer || newfile;
                if (clockTimer() - begin > SLOW_READ)
                    stopped = true;
            }
            if (mergeRun(&s, uid, &in)) {
                foreach (sarray, ridx, string, name, read) {
                    seenPath(&path, uid, name);
                    ssdSet(self->index, path, true, stvar(int32, DB_CURRENT_SCHEMA_VER));
                }
            }
            dirty = true;
            dropAll(&in);
            saDestroy(&read);
        }
        saDestroy(&names);
    }

    // those that are gone don't have to be remembered
    if (!dirty && saSize(uids) > 0) {
        SSDNode* now = ssdCreateHashtable();
        foreach (sarray, sidx, string, name, seen) {
            ssdSet(now, name, true, stvar(int32, DB_CURRENT_SCHEMA_VER));
        }
        ssdRemove(self->index, _S"seen");
        ssdGraft(self->index, _S"seen", now, _S"seen");
        objRelease(&now);
    }

    followMarks(&s);

    if (saSize(s.changed) > 0 || saSize(s.taken) > 0) {
        // what they are now is what was taken
        sa_RunPrint runs = saInitNone;
        if (recordList(&runs, db)) {
            foreach (sarray, ridx, RunPrint, run, runs) {
                if (saFind(s.taken, string, run.uid) < 0)
                    continue;
                bkRunPath(&path, run.uid, _S"print");
                ssdSet(self->index, path, true, stvar(string, run.print));
            }
        }
        recordListDestroy(&runs);
        dirty = true;
        syncShowChanged(self, s.changed);
    }
    if (dirty)
        bkSaveIndex(self);
    if (s.again)
        bkWriteRuns(self, BACKUP_Deleted, db);

    withWriteLock (&self->lock) {
        self->newer = newer;
    }
    objRelease(&s.marks);
    saDestroy(&s.taken);
    saDestroy(&s.changed);
    saDestroy(&uids);
    saDestroy(&seen);
    strDestroy(&dir);
    strDestroy(&path);
}
