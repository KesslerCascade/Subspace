// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "gamemgr/gamemgr.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "backup/backup.h"
#include "feature/featureregistry.h"
#include <cx/format.h>
#include "gamemgr/gamefinder.h"
#include "feature/quantumslipstream/quantumslipstream.h"
#include "ui/subspaceui.h"
#include "version.h"

_objfactory_guaranteed GameMgr* GameMgr_create(Subspace* subspace)
{
    GameMgr* self;
    self = objInstCreate(GameMgr);

    self->ss = subspace;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool GameMgr_init(_In_ GameMgr* self)
{
    pcgAutoSeed(&self->pcg);
    self->pws = procStartWatchThread();
    // Autogen begins -----
    rwlockInit(&self->gmgrlock);
    htInit(&self->insts, uint32, object, 16);
    return true;
    // Autogen ends -------
}

void GameMgr_destroy(_In_ GameMgr* self)
{
    procStopWatchThread(self->pws);
    // Autogen begins -----
    rwlockDestroy(&self->gmgrlock);
    htDestroy(&self->insts);
    // Autogen ends -------
}

void GameMgr_reg(_In_ GameMgr* self, GameInst* inst)
{
    withWriteLock (&self->gmgrlock) {
        htInsert(&self->insts, uint32, inst->cookie, object, inst);
    }
}

void GameMgr_unreg(_In_ GameMgr* self, GameInst* inst)
{
    withWriteLock (&self->gmgrlock) {
        htRemove(&self->insts, uint32, inst->cookie);
    }
}

GameInst* GameMgr_acquireByCookie(_In_ GameMgr* self, uint32 cookie)
{
    GameInst* ret = NULL;
    withReadLock (&self->gmgrlock) {
        htFind(self->insts, uint32, cookie, object, &ret);
    }
    return ret;
}

uint32 GameMgr_genCookie(_In_ GameMgr* self)
{
    uint32 ret = 0;
    withReadLock (&self->gmgrlock) {
        for (;;) {
            ret = pcgRandom(&self->pcg);
            // verify it isn't already in use
            if (!htHasKey(self->insts, uint32, ret))
                break;
        }
    }
    return ret;
}

bool GameMgr_play(_In_ GameMgr* self, GameInst** out)
{
    Subspace* ss = self->ss;

    string exepath = 0, overlay = 0;
    if (out)
        *out = NULL;
    QuantumSlipstream* qs = fregGet(QuantumSlipstream, ss->freg);
    if (qs && !quantumslipstreamLaunch(qs, &overlay))
        return false;

    ssdStringOut(ss->settings, _S"ftl/exe", &exepath);
    GameInst* ninst = ginstCreate(self, exepath, LAUNCH_PLAY);
    strDup(&ninst->overlay, overlay);
    strDestroy(&exepath);
    strDestroy(&overlay);
    gmgrReg(self, ninst);
    bool ret = ginstLaunch(ninst);

    // failed to launch, don't track it in gamemgr
    if (!ret)
        gmgrUnreg(self, ninst);

    // if we're launching to play, set this as the focused instance
    if (ret) {
        subspaceSetGame(ss, ninst);
        backupGameStarted(ss->backup);
    }

    if (out)
        *out = objAcquire(ninst);
    objRelease(&ninst);
    return ret;
}

bool GameMgr_isPlaying(_In_ GameMgr* self)
{
    bool ret = false;
    withReadLock (&self->gmgrlock) {
        foreach (hashtable, hti, self->insts) {
            GameInst* inst = (GameInst*)htiVal(object, hti);
            // it's in the list for as long as its process runs
            if (inst->mode == LAUNCH_PLAY)
                ret = true;
        }
    }
    return ret;
}

static bool launchValidate(GameMgr* self, strref exepath, bool probe, GameInst** out)
{
    GameInst* ninst = ginstCreate(self, exepath, LAUNCH_VALIDATE);
    ninst->probe    = probe;

    gmgrReg(self, ninst);
    bool ret = ginstLaunch(ninst);

    if (ret) {
        if (!probe)
            ssuiNotify(self->ss->ui, _S"Validate_Start", stvar(object, ninst));
    } else {
        // failed to launch, don't track it in gamemgr
        gmgrUnreg(self, ninst);
    }

    if (out)
        *out = objAcquire(ninst);
    objRelease(&ninst);
    return ret;
}

bool GameMgr_validate(_In_ GameMgr* self, _In_opt_ strref ftlexe, GameInst** out)
{
    string exepath = 0;
    if (!strEmpty(ftlexe))
        strDup(&exepath, ftlexe);
    else
        ssdStringOut(self->ss->settings, _S"ftl/exe", &exepath);

    bool ret = launchValidate(self, exepath, false, out);
    strDestroy(&exepath);
    return ret;
}

bool GameMgr_probe(_In_ GameMgr* self, _In_opt_ strref ftlexe, GameInst** out)
{
    return launchValidate(self, ftlexe, true, out);
}

bool GameMgr_findGame(_In_ GameMgr* self)
{
    string exepath = 0;
    ssdStringOut(self->ss->settings, _S"ftl/exe", &exepath);

    bool ret = fsIsFile(exepath);
    if (!ret && !strEmpty(exepath)) {
        logFmt(Warn, _S"FTL is missing: ${string}", stvar(string, exepath));
        gmgrSetProblem(self, GP_Missing);
    }

    strDestroy(&exepath);
    return ret;
}

void GameMgr_checkGame(_In_ GameMgr* self)
{
    SSDNode* settings = self->ss->settings;
    if (!gmgrFindGame(self))
        return;

    string exepath = 0, stamp = 0, lastcheck = 0, laststamp = 0;
    ssdStringOut(settings, _S"ftl/exe", &exepath);
    ssdStringOut(settings, _S"ftl/compatcheck", &lastcheck);
    ssdStringOut(settings, _S"ftl/exestamp", &laststamp);
    gameStamp(&stamp, exepath);

    // a build without this feature may have had the same version
    bool available;
    bool unknown = !ssdCopyOut(settings, _S"feature/Streaks/available", bool, &available);
    if (unknown || !strEq(lastcheck, (strref)subspace_version_str) || !strEq(laststamp, stamp))
        gmgrValidate(self, NULL, NULL);

    strDestroy(&exepath);
    strDestroy(&stamp);
    strDestroy(&lastcheck);
    strDestroy(&laststamp);
}

void GameMgr_setProblem(_In_ GameMgr* self, GameProblem problem)
{
    if (atomicExchange(int32, &self->problem, problem, AcqRel) != problem)
        subspaceUpdateUI(self->ss);
}

void gameStamp(_Inout_ string* out, _In_opt_ strref exe)
{
    FSStat st = { 0 };
    fsStat(exe, &st);
    strFormat(out, _S"${uint} ${int}", stvar(uint64, st.size), stvar(int64, st.modified));
}

// Autogen begins -----
// clang-format off
#include "gamemgr/gamemgr.auto.inc"
// clang-format on
// Autogen ends -------
