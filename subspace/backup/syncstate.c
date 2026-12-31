#include "syncstate.h"
#include <cx/fs.h>
#include <cx/log.h>
#include <sqlite3.h>
#include "backup/backup_private.h"
#include "backup/record.h"
#include "backup/restore.h"
#include "backup/syncrule.h"
#include "util/uniqueid.h"

// The newest state of each computer
typedef struct Candidates {
    sa_BackupState states;
    bool late;          // one of them has a newer one that isn't here
    string name;        // whose, and when it was noted
    int64 time;
} Candidates;

static void setLate(Candidates* out, SyncComputer* from)
{
    if (out->late)
        return;
    out->late = true;
    out->time = from->time;
    strDup(&out->name, from->name);
}

static int64 fileCounter(strref dir, strref name)
{
    string path = 0;
    pathJoin(&path, dir, name);
    SSDNode* info = packInfo(path);
    int64 ret     = info ? ssdVal(int64, info, _S"counter", 0) : -1;
    objRelease(&info);
    strDestroy(&path);
    return ret;
}

// If its run lost the saved game, the last one before is the one to continue from
static void findSave(BackupState* state, strref dir, sa_string names, int32 before)
{
    string path = 0;
    for (int32 i = before - 1; i >= 0 && strEmpty(state->savepath); i--) {
        pathJoin(&path, dir, names.a[i]);
        SSDNode* info = packInfo(path);
        int32 status  = info ? ssdVal(int32, info, _S"run/status", RUNSTATUS_None) : RUNSTATUS_Missing;
        if (status == RUNSTATUS_Saved)
            strDup(&state->savepath, path);
        objRelease(&info);
        if (status == RUNSTATUS_None)
            break;
    }
    strDestroy(&path);
}

static void addCandidate(Backup* self, Candidates* out, SyncComputer* from)
{
    string dir = 0, path = 0, want = 0;
    sa_string names;
    sa_int64 times;
    SSDNode* parts = partsCreate();

    strNConcat(&dir, self->root, _S"/states/", from->install, _S"/", self->set);
    bkListDated(&names, &times, dir);
    int32 idx = saSize(names) - 1;

    // the name tells the time, but the clock may have been changed
    strNConcat(&path, _S"states/", self->set, _S"/file");
    ssdStringOut(from->note, path, &want);
    strNConcat(&path, _S"states/", self->set, _S"/parts");
    partsMerge(parts, from->note, path);
    bool wanted = !strEmpty(want) && !partsCovers(self->known, parts);
    int32 noted = strEmpty(want) ? -1 : saFind(names, string, want);
    if (noted >= 0 && noted != idx && fileCounter(dir, names.a[noted]) > fileCounter(dir, names.a[idx]))
        idx = noted;
    if (wanted && noted < 0) {
        strNConcat(&path, _S"states/", self->set, _S"/counter");
        if (idx < 0 || fileCounter(dir, names.a[idx]) < ssdVal(int64, from->note, path, 0))
            setLate(out, from);
    }

    if (idx >= 0) {
        pathJoin(&path, dir, names.a[idx]);
        BackupState* state = bkReadState(self, path);
        if (state) {
            strDup(&state->computer, from->name);
            if (state->status == RUNSTATUS_Missing)
                findSave(state, dir, names, idx);
            saPushC(&out->states, object, &state);
        } else if (wanted) {
            setLate(out, from);
        }
    }
    saDestroy(&names);
    saDestroy(&times);
    objRelease(&parts);
    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&want);
}

// Whether the history has all of this in a run
static bool hasParts(Backup* self, strref uid, SSDNode* want, sqlite3* db)
{
    string path = 0;
    SSDNode* have = partsCreate();
    bkRunPath(&path, uid, _S"parts");
    partsMerge(have, self->index, path);
    bool ret = recordExists(db, uid) && partsCovers(have, want);
    objRelease(&have);
    strDestroy(&path);
    return ret;
}

// Whether the history has all that the newest state's run had when it was made
static bool hasRun(Backup* self, BackupState* state, sa_SyncComputer computers, sqlite3* db)
{
    bool ret    = true;
    string path = 0, run = 0;
    foreach (sarray, idx, SyncComputer*, computer, computers) {
        if (!strEq(computer->install, state->install) || strEmpty(state->run))
            continue;
        strNConcat(&path, _S"states/", self->set, _S"/run");
        if (!ssdStringOut(computer->note, path, &run) || !strEq(run, state->run))
            continue;
        SSDNode* want = partsCreate();
        strNConcat(&path, _S"states/", self->set, _S"/runparts");
        partsMerge(want, computer->note, path);
        ret = partsCount(want) == 0 || hasParts(self, run, want, db);
        // it has another id if the run was continued on two computers
        foreach (ssd, iter, pidx, by, val, want) {
            if (!ret) {
                uniqueidForFork(&path, run, by);
                ret = hasParts(self, path, want, db);
            }
        }
        objRelease(&want);
    }
    strDestroy(&path);
    strDestroy(&run);
    return ret;
}

// Whether FTL has the mods and the data that a saved game is from. Other versions are fine.
static bool fits(Backup* self, BackupState* state)
{
    string mods = 0, ourmods = 0, ver = 0, ourver = 0;
    if (!state->hasrun)
        return true;
    SSDNode *theirs = packInfo(state->path), *ours = ssdCreateHashtable();
    bkDescribeGame(self, ours, NULL);
    ssdStringOut(theirs, _S"ftl/mods", &mods);
    ssdStringOut(ours, _S"ftl/mods", &ourmods);
    ssdStringOut(theirs, _S"ftl/version", &ver);
    ssdStringOut(ours, _S"ftl/version", &ourver);
    int64 size = ssdVal(int64, theirs, _S"ftl/datsize", 0), oursize = ssdVal(int64, ours, _S"ftl/datsize", 0);
    bool ret = strEq(mods, ourmods) && (!strEq(ver, ourver) || size == 0 || oursize == 0 || size == oursize);
    objRelease(&theirs);
    objRelease(&ours);
    strDestroy(&mods);
    strDestroy(&ourmods);
    strDestroy(&ver);
    strDestroy(&ourver);
    return ret;
}

// Puts a state in the place of what FTL has. All of that is in the backups already.
static bool takeFiles(Backup* self, const SaveFiles* where, BackupState* state)
{
    PackFile files[] = {
        { .name = _S"ae_prof.sav" },
        { .name = _S"prof.sav" },
        { .name = _S"continue.sav" },
        { .name = _S"continue.sav.subspace" },
    };
    PackFile saved[] = { files[2], files[3] };
    PackFile* save   = &files[2];
    SSDNode *info = packRead(state->path, files, 4), *saveinfo = NULL;
    bool ret      = info != NULL;
    if (ret && !strEmpty(state->savepath)) {
        saveinfo = packRead(state->savepath, saved, 2);
        save     = saved;
        ret      = saveinfo && saved[0].data;
    }
    ret = ret && !restorePlaying(self->ss) && (fsIsDir(where->folder) || fsCreateAll(where->folder));
    if (ret && (files[0].data || files[1].data))
        ret = bkPutProfile(where, &files[0], &files[1]);
    if (ret && save[0].data) {
        ret = bkPutSave(where, &save[0], &save[1]);
    } else if (ret) {
        // the run was finished there
        string path = 0;
        strConcat(&path, where->save, _S".subspace");
        ret = !fsExist(where->save) || fsDelete(where->save);
        if (fsExist(path))
            fsDelete(path);
        strDestroy(&path);
    }

    if (ret) {
        string profile = 0, hash = 0, content = 0;
        PackFile* prof = files[0].data ? &files[0] : &files[1];
        if (prof->data)
            packHash(&profile, prof->data->data, bufLen(prof->data));
        if (save[0].data)
            packHash(&hash, save[0].data->data, bufLen(save[0].data));
        bkContent(&content, profile, hash);
        bkSaveKnown(self, content, profile);
        // without a saved game, the run is over and not lost
        self->lastrun = save[0].data ? RUNSTATUS_Saved : RUNSTATUS_None;
        strDestroy(&profile);
        strDestroy(&hash);
        strDestroy(&content);
        logFmt(Notice,
               _S"Backup: Continued from the save of ${string}: ${string}",
               stvar(string, state->computer),
               stvar(string, state->path));
    }
    packFilesDestroy(files, 4);
    packFilesDestroy(saved, 2);
    objRelease(&info);
    objRelease(&saveinfo);
    return ret;
}

// Describes what is here, to choose from
static BackupState* describeCurrent(Backup* self, const SaveFiles* where)
{
    PackFile live[3];
    BackupState* ret = NULL;
    // what is here was just written, if it wasn't there yet
    sa_string names;
    sa_int64 times;
    bkListDated(&names, &times, self->laststate);
    if (saSize(names) > 0) {
        string path = 0;
        pathJoin(&path, self->laststate, names.a[saSize(names) - 1]);
        ret = bkReadState(self, path);
        strDestroy(&path);
    }
    saDestroy(&names);
    saDestroy(&times);
    if (!ret)
        ret = backupstateCreate();
    strClear(&ret->path);
    if (bkReadLive(live, where, false, false) && live[1].data)
        ret->saved = live[1].time;
    packFilesDestroy(live, 3);
    return ret;
}

// Which of the states to continue with. Raises self->known to those that are the same as what is here.
static SyncChoice choose(Backup* self, sa_BackupState states, bool* pick)
{
    int32 count = saSize(states) + 1;
    sa_string installs;
    saInit(&installs, string, 8, SA_Sorted);
    foreach (ssd, iter, idx, key, val, self->known) {
        saPush(&installs, strref, key, SA_Unique);
    }
    foreach (sarray, sidx, BackupState*, state, states) {
        foreach (ssd, iter2, idx2, key2, val2, state->parts) {
            saPush(&installs, strref, key2, SA_Unique);
        }
    }
    int32 n        = saSize(installs);
    int64_t* parts = xaAlloc(max(count * n, 1) * sizeof(int64_t), XA_Zero);
    bool* same     = xaAlloc(count * sizeof(bool), XA_Zero);
    for (int32 i = 0; i < count; i++) {
        SSDNode* from = i == 0 ? self->known : states.a[i - 1]->parts;
        for (int32 c = 0; c < n; c++) parts[i * n + c] = ssdVal(int64, from, installs.a[c], 0);
        same[i] = i > 0 && !strEmpty(self->livecontent) && strEq(states.a[i - 1]->content, self->livecontent);
    }
    // a saved game that has just disappeared is nothing that anyone has done
    bool changed = self->status == RUNSTATUS_Missing ? !strEq(self->liveprofile, self->knownprofile) :
                                                       !strEq(self->livecontent, self->knowncontent);

    SyncChoice ret = syncChoose(parts, count, n, same, changed, pick);
    bool merged    = false;
    for (int32 c = 0; c < n; c++) {
        if (parts[c] > ssdVal(int64, self->known, installs.a[c], 0)) {
            partsRaise(self->known, installs.a[c], parts[c]);
            merged = true;
        }
    }
    if (merged)
        bkSaveKnown(self, self->livecontent, self->liveprofile);
    xaFree(parts);
    xaFree(same);
    saDestroy(&installs);
    return ret;
}

// From now on the user has to wait for it. False if that isn't wanted anymore.
static bool commit(SyncLook* look)
{
    int32 stage = SYNCSTAGE_Looking;
    return atomicCompareExchange(int32, strong, &look->stage, &stage, SYNCSTAGE_Writing, AcqRel, Acquire);
}

static void setOutcome(SyncLook* look, int32 outcome, strref name, int64 time)
{
    look->outcome = outcome;
    strDup(&look->name, name);
    look->time = time;
}

static void lookForNewer(Backup* self, SyncLook* look, const SaveFiles* where, sa_SyncComputer computers)
{
    foreach (sarray, pidx, SyncComputer*, computer, computers) {
        if (!computer->self && computer->playing > 0 && !look->evenplaying) {
            setOutcome(look, SYNCED_Playing, computer->name, computer->playing);
            return;
        }
    }

    // the history of the runs first, which FTL adds to
    sqlite3* db = recordOpenDb(self->ss);
    if (db && bkWriteRuns(self, BACKUP_Start, db))
        syncRuns(self, db, computers);

    Candidates c = { 0 };
    saInit(&c.states, object, 4);
    foreach (sarray, cidx, SyncComputer*, computer, computers) {
        if (!computer->self)
            addCandidate(self, &c, computer);
    }

    bool* pick        = xaAlloc((saSize(c.states) + 1) * sizeof(bool), XA_Zero);
    SyncChoice choice = choose(self, c.states, pick);
    for (int32 i = 0; i < saSize(c.states) && !c.late && choice != SYNC_Keep; i++) {
        if (pick[i + 1] && !hasRun(self, c.states.a[i], computers, db)) {
            c.late = true;
            c.time = c.states.a[i]->time;
            strDup(&c.name, c.states.a[i]->computer);
        }
    }

    if (c.late && !look->evenlate) {
        setOutcome(look, SYNCED_Late, c.name, c.time);
    } else if (choice == SYNC_Ask) {
        if (pick[0] && !strEmpty(self->livecontent)) {
            BackupState* now = describeCurrent(self, where);
            saPushC(&look->states, object, &now);
            look->current = 0;
        }
        for (int32 i = 0; i < saSize(c.states); i++) {
            if (pick[i + 1])
                saPush(&look->states, object, c.states.a[i]);
        }
        setOutcome(look, SYNCED_Choose, NULL, 0);
    } else if (choice == SYNC_Take) {
        BackupState* state = NULL;
        for (int32 i = 0; i < saSize(c.states); i++) {
            if (pick[i + 1])
                state = c.states.a[i];
        }
        if (!look->evenmisfit && !fits(self, state)) {
            saPush(&look->states, object, state);
            setOutcome(look, SYNCED_Misfit, state->computer, state->time);
        } else if (commit(look)) {
            partsMerge(self->known, state->parts, NULL);
            bool ok = takeFiles(self, where, state);
            setOutcome(look, ok ? SYNCED_Took : SYNCED_Failed, state->computer, state->time);
            if (ok) {
                saPush(&look->states, object, state);
                bkWriteState(self, BACKUP_Start, NULL, false, state->run);
                restoreFindLost(self, NULL, false);
            } else {
                strClear(&self->laststate);   // reads again what is known
            }
        }
    }

    xaFree(pick);
    saDestroy(&c.states);
    strDestroy(&c.name);
    sqlite3_close(db);
}

void syncLook(Backup* self, SyncLook* look)
{
    SaveFiles where;
    sa_SyncComputer computers;
    look->outcome = SYNCED_Nothing;
    saClear(&look->states);
    look->current = -1;

    bool known = bkFindSaves(self, &where);
    if (!backupSyncEnabled(self) || restorePlaying(self->ss) ||
        atomicLoad(int32, &look->stage, Acquire) != SYNCSTAGE_Looking) {
        saveFilesDestroy(&where);
        return;
    }
    if (!bkOpenFolder(self)) {
        look->outcome = SYNCED_NoFolder;
        saveFilesDestroy(&where);
        return;
    }

    // whatever comes of this, what is here now has to be in the backups first
    if (!bkWriteState(self, BACKUP_Start, NULL, false, NULL)) {
        look->outcome = SYNCED_Failed;
    } else if (known) {
        syncReadNotes(self, &computers);
        lookForNewer(self, look, &where, computers);
        saDestroy(&computers);
    }
    syncWriteNote(self);
    saveFilesDestroy(&where);
}

int32 syncAnswer(Backup* self, SyncLook* look, int32 choice)
{
    SaveFiles where;
    int32 ret = SYNCED_Failed;
    if (choice < 0 || choice >= saSize(look->states) || !bkFindSaves(self, &where))
        return ret;

    BackupState* state = look->states.a[choice];
    bool ok            = bkOpenFolder(self);
    if (ok && choice != look->current) {
        // the others have to stay for a while, this one too
        if (!strEmpty(self->livecontent))
            ok = bkWriteState(self, BACKUP_Replaced, NULL, false, NULL);
        ok = ok && takeFiles(self, &where, state);
    }
    if (ok) {
        // it's newer than all of them, so nobody has to answer again
        foreach (sarray, idx, BackupState*, other, look->states) {
            partsMerge(self->known, other->parts, NULL);
        }
        ok = bkWriteState(self, BACKUP_Answered, NULL, false, state->run);
        restoreFindLost(self, NULL, false);
        ret = ok ? SYNCED_Nothing : SYNCED_Failed;
    }
    if (!ok)
        strClear(&self->laststate);
    syncWriteNote(self);
    saveFilesDestroy(&where);
    return ret;
}
