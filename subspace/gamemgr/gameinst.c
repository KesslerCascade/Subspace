// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "gamemgr/gameinst.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "backup/backup.h"
#include "control/controlclient.h"
#include "control/controlserver.h"
#include "feature/featureregistry.h"
#include "feature/quantumslipstream/quantumslipstream.h"
#include "feature/runtracker/runtracker.h"
#include "gamemgr/gamefinder.h"
#include "gamemgr/gamemgr.h"
#include "kbmgr/kbmgr.h"
#include "lang/lang.h"
#include "ui/subspaceui.h"
#include "process.h"
#include "version.h"

_objfactory_guaranteed GameInst*
GameInst_create(GameMgr* mgr, _In_opt_ strref exepath, LaunchMode mode)
{
    GameInst* self;
    self = objInstCreate(GameInst);

    self->mgr = objGetWeak(GameMgr, mgr);
    self->ss  = mgr->ss;
    strDup(&self->exepath, exepath);
    self->mode   = mode;
    self->cookie = gmgrGenCookie(mgr);

    objInstInit(self);
    return self;
}

_objfactory_guaranteed GameInst*
GameInst_createForClient(GameMgr* mgr, ControlClient* client, uint32 cookie)
{
    GameInst* self;
    self = objInstCreate(GameInst);

    self->mgr    = objGetWeak(GameMgr, mgr);
    self->ss     = mgr->ss;
    self->client = objGetWeak(ControlClient, client);
    self->cookie = cookie;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool GameInst_init(_In_ GameInst* self)
{
    // Autogen begins -----
    rwlockInit(&self->lock);
    htInit(&self->features, string, object, 16);
    return true;
    // Autogen ends -------
}

static bool checkTask(stvlist* cvars, stvlist* args)
{
    GameMgr* gmgr = stvlNextObj(cvars, GameMgr);
    if (gmgr)
        gmgrCheckGame(gmgr);
    return true;
}

static void instCloseCb(ProcessHandle* h, uint32 pid, void* userdata)
{
    Weak(GameInst)* giw = (Weak(GameInst)*)userdata;
    GameInst* inst      = objAcquireFromWeak(GameInst, giw);

    if (inst) {
        Subspace* ss  = inst->ss;
        // unregister from game manager since it's not running anymore
        GameMgr* gmgr = objAcquireFromWeak(GameMgr, inst->mgr);
        if (gmgr) {
            gmgrUnreg(gmgr, inst);
            // FTL may have been updated since the last check, which can be why it ended
            if (inst->mode == LAUNCH_PLAY)
                tqCall(ss->workq, closureCreate(checkTask, stvar(object, gmgr)));
            objRelease(&gmgr);
        }

        // unlink run that is being recorded
        ginstClearRun(inst);

        subspaceClearGame(ss, inst);
        if (inst->mode == LAUNCH_PLAY)
            backupGameExited(ss->backup, inst);

        bool unanswered = false;
        withWriteLock (&inst->lock) {
            procCloseHandle(&inst->process);
            inst->process = NULL;
            if (inst->state != GI_Failed && inst->state != GI_Validated) {
                ginstSetStateLocked(inst, GI_Exited);
                unanswered = inst->mode == LAUNCH_VALIDATE;
            }
        }
        // it ended without a result, so nothing has said so yet
        if (unanswered)
            ginstOnValidate(inst, (ControlClient*)NULL);
        objRelease(&inst);
    }

    objDestroyWeak(&giw);
}

bool GameInst_launch(_In_ GameInst* self)
{
    bool ret = false;

    if (strEmpty(self->ss->gamepath))
        return false;

    GameMgr* mgr = objAcquireFromWeak(GameMgr, self->mgr);
    if (!mgr)
        return false;

    sa_string args;
    string tmp = 0;
    saInit(&args, string, 8);

    saPush(&args, string, _S"-port");
    strFromInt32(&tmp, self->ss->svr->port, 10);
    saPushC(&args, string, &tmp);

    saPush(&args, string, _S"-cookie");
    strFromInt32(&tmp, self->cookie >> 16, 16);
    saPushC(&args, string, &tmp);
    strFromInt32(&tmp, self->cookie & 0xffff, 16);
    saPushC(&args, string, &tmp);

    withWriteLock (&self->lock) {
        if (self->state == GI_Init) {
            self->process = procRun(self->ss->gamepath, args);
            if (self->process) {
                ret = true;
                ginstSetStateLocked(self, GI_Launching);
                procWatchAdd(mgr->pws, &self->process, instCloseCb, objGetWeak(GameInst, self));
            }
        }
    }

    strDestroy(&tmp);
    saDestroy(&args);
    objRelease(&mgr);

    return ret;
}

GameInstState GameInst_getState(_In_ GameInst* self)
{
    GameInstState ret;
    withReadLock (&self->lock) {
        ret = self->state;
    }

    return ret;
}

void GameInst_setState(_In_ GameInst* self, GameInstState state)
{
    withWriteLock (&self->lock) {
        ginstSetStateLocked(self, state);
    }
}

void GameInst_setStateLocked(_In_ GameInst* self, GameInstState state)
{
    if (self->state != state) {
        self->state = state;

        if (state == GI_Run) {
            self->played = true;
        } else {
            if (self->activeRun)
                runinfoSetRecording(self->activeRun, false);
            objRelease(&self->activeRun);
        }

        if (subspaceIsGame(self->ss, self)) {
            ssuiUpdateMain(self->ss->ui, NULL);
            ssuiUpdateMain(self->ss->ui, _S"gameinfo");
        }

        // update RunTracker feature lock state
        RunTracker* tracker = fregGet(RunTracker, self->ss->freg);
        if (tracker)
            runtrackerUpdateLockState(tracker);

        QuantumSlipstream* qs = fregGet(QuantumSlipstream, self->ss->freg);
        if (qs && self->mode == LAUNCH_PLAY)
            quantumslipstreamUpdateLockState(qs, self);
    }
}

void GameInst_onGameReady(_In_ GameInst* self, ControlClient* client)
{
    Subspace* ss = self->ss;
    // game has signaled that it's ready

    // reconcile feature state with the connected client
    foreach (hashtable, hti, ss->freg->features) {
        SubspaceFeature* feat = (SubspaceFeature*)htiVal(object, hti);

        // send settings for all features, whether they're enabled or not
        featureSendAllSettings(feat, client);

        // send all key bindings
        kbmgrSendAll(ss->kbmgr, client);

        ClientFeature* cfeat = NULL;
        if (htFind(self->features, string, feat->name, object, &cfeat)) {
            featureSetAvailable(feat, cfeat->available);

            if (featureIsEnabled(feat)) {
                ControlMsg* msg = controlMsgCreate(_S"EnableFeature");
                cfieldSet(msg, _S"feature", string, feat->name);
                cfieldSet(msg, _S"enabled", bool, true);
                cclientQueue(client, msg);
            }
            // cfeat->enabled will be set when the client sends a FeatureState update
            objRelease(&cfeat);
        } else {
            featureSetAvailable(feat, false);
        }

        // cache available state
        string epath = 0;
        strNConcat(&epath, _S"feature/", feat->name, _S"/available");
        ssdSet(self->ss->settings, epath, true, stvar(bool, feat->available));
        strDestroy(&epath);
    }

    langSend(ss, client);

    // give it the clear to start
    ControlMsg* msg = controlMsgCreate(_S"ClearToStart");
    cclientQueue(client, msg);

    // update UI because feature availabilty may have changed
    subspaceUpdateUI(ss);
}

RunInfo* GameInst_run(_In_ GameInst* self)
{
    RunInfo* ret;
    withReadLock (&self->lock) {
        ret = objAcquire(self->activeRun);
    }
    return ret;
}

void GameInst_setRun(_In_ GameInst* self, RunInfo* run)
{
    withWriteLock (&self->lock) {
        if (self->activeRun)
            runinfoSetRecording(self->activeRun, false);
        objRelease(&self->activeRun);
        self->activeRun = objAcquire(run);
        if (run) {
            objRelease(&self->lastRun);
            self->lastRun = objAcquire(run);
        }
    }
}

void GameInst_clearRun(_In_ GameInst* self)
{
    withWriteLock (&self->lock) {
        if (self->activeRun)
            runinfoSetRecording(self->activeRun, false);
        objRelease(&self->activeRun);
    }

    // do NOT update subspace focused run, because the user may want to gaze lovingly at it for a
    // while after finishing
}

void GameInst_destroy(_In_ GameInst* self)
{
    if (self->process)
        procCloseHandle(&self->process);
    // Autogen begins -----
    objDestroyWeak(&self->mgr);
    objDestroyWeak(&self->client);
    rwlockDestroy(&self->lock);
    strDestroy(&self->exepath);
    strDestroy(&self->overlay);
    htDestroy(&self->features);
    objRelease(&self->activeRun);
    objRelease(&self->lastRun);
    // Autogen ends -------
}

void GameInst_setVersion(_In_ GameInst* self, hashtable fields)
{
    stvar val;
    if (htFind(fields, strref, _S"ver", stvar, &val, HT_Borrow) && stvarIs(&val, sarray) &&
        saSize(val.data.st_sarray) == 3) {
        int32* ver = (int32*)val.data.st_sarray.a;
        for (int i = 0; i < 3; i++) self->ver[i] = ver[i];
    }
}

void GameInst_getVersion(_In_ GameInst* self, _Inout_ string* out)
{
    if (self->ver[0] == 0) {
        strClear(out);
        return;
    }
    strFormat(out,
              _S"${int}.${int}.${int}",
              stvar(int32, self->ver[0]),
              stvar(int32, self->ver[1]),
              stvar(int32, self->ver[2]));
}

void GameInst_getCompat(_In_ GameInst* self, _Inout_ string* out)
{
    // by whether all of the features that aren't optional were reported
    bool full = true;
    foreach (hashtable, hti, self->ss->freg->features) {
        SubspaceFeature* feat = (SubspaceFeature*)htiVal(object, hti);
        if (!feat->optional && !htHasKey(self->features, string, feat->name))
            full = false;
    }
    strDup(out, full ? _S"full" : _S"partial");
}

// Remembers which file was validated
static void saveStamp(GameInst* self)
{
    string stamp = 0;
    gameStamp(&stamp, self->exepath);
    ssdSet(self->ss->settings, _S"ftl/exestamp", true, stvar(string, stamp));
    strDestroy(&stamp);
}

static void setProblem(GameInst* self, GameProblem problem)
{
    GameMgr* mgr = objAcquireFromWeak(GameMgr, self->mgr);
    if (mgr)
        gmgrSetProblem(mgr, problem);
    objRelease(&mgr);
}

void GameInst_choose(_In_ GameInst* self)
{
    if (ginstGetState(self) != GI_Validated)
        return;

    string verstr = 0, compat = 0;
    withReadLock (&self->lock) {
        ginstGetVersion(self, &verstr);
        ginstGetCompat(self, &compat);

        // save to settings
        ssdSet(self->ss->settings, _S"ftl/exe", true, stvar(string, self->exepath));
        // cache validation status and version
        ssdSet(self->ss->settings, _S"ftl/compat", true, stvar(string, compat));
        ssdSet(self->ss->settings, _S"ftl/ver", true, stvar(string, verstr));
        ssdSet(self->ss->settings,
               _S"ftl/compatcheck",
               true,
               stvar(strref, (strref)subspace_version_str));
        saveStamp(self);

        // cache feature availability
        foreach (hashtable, hti, self->ss->freg->features) {
            SubspaceFeature* feat = (SubspaceFeature*)htiVal(object, hti);
            ClientFeature* cfeat  = NULL;
            bool avail            = false;
            if (htFind(self->features, string, feat->name, object, &cfeat)) {
                avail = cfeat->available;
                objRelease(&cfeat);
            }

            featureSetAvailable(feat, avail);

            string epath = 0;
            strNConcat(&epath, _S"feature/", feat->name, _S"/available");
            ssdSet(self->ss->settings, epath, true, stvar(bool, avail));
            strDestroy(&epath);
        }

        // load new game data for the selected exe
        string ftldir = 0;
        pathParent(&ftldir, self->exepath);
        subspaceLoadData(self->ss, ftldir);
        QuantumSlipstream* qs = fregGet(QuantumSlipstream, self->ss->freg);
        if (qs)
            quantumslipstreamChanged(qs);
        strDestroy(&ftldir);
    }
    strDestroy(&verstr);
    strDestroy(&compat);

    setProblem(self, GP_None);
    // update entire UI because feature availabilty may have changed
    subspaceUpdateUI(self->ss);
}

void GameInst_reject(_In_ GameInst* self)
{
    SSDNode* settings = self->ss->settings;
    string exe        = 0;
    ssdStringOut(settings, _S"ftl/exe", &exe);

    if (strEqi(exe, self->exepath) && fsIsFile(exe)) {
        logFmt(Warn, _S"FTL doesn't work anymore: ${string}", stvar(string, exe));
        ssdSet(settings, _S"ftl/compat", true, stvar(string, _S"incompat"));
        ssdRemove(settings, _S"ftl/ver");
        ssdSet(settings, _S"ftl/compatcheck", true, stvar(strref, (strref)subspace_version_str));
        saveStamp(self);
        setProblem(self, GP_Incompat);
    }
    strDestroy(&exe);
}

void GameInst_onValidate(_In_ GameInst* self, ControlClient* client)
{
    if (!self->probe) {
        if (ginstGetState(self) == GI_Failed)
            ginstReject(self);
        else
            ginstChoose(self);
    }

    // let UI know
    ssuiNotify(self->ss->ui,
               self->probe ? _S"Probe_Finish" : _S"Validate_Finish",
               stvar(object, self));
}

// Autogen begins -----
// clang-format off
#include "gamemgr/gameinst.auto.inc"
// clang-format on
// Autogen ends -------
