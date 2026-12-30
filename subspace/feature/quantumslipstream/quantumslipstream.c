// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/quantumslipstream/quantumslipstream.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cxui.h>
#include "feature/featureregistry.h"
#include "feature/quantumslipstream/quantumslipstreampage.h"
#include "feature/tweaks/tweaks.h"
#include "gamedata/gamedata.h"
#include "gamemgr/gamemgr.h"
#include "lang/lang.h"
#include "ui/subspaceui.h"
#include "ui/win/mainwin.h"

#define MODS_FILENAME _S"/mods"

_objfactory_guaranteed QuantumSlipstream* QuantumSlipstream_create(Subspace* ss)
{
    QuantumSlipstream* self;
    self = objInstCreate(QuantumSlipstream);

    self->ss = ss;
    strDup(&self->name, _S"QuantumSlipstream");

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool QuantumSlipstream_init(_In_ QuantumSlipstream* self)
{
    // Autogen begins -----
    mutexInit(&self->buildlock);
    return true;
    // Autogen ends -------
}

extern void SubspaceFeature_applyDefaultSettings(_In_ SubspaceFeature* self);   // parent
#define parent_applyDefaultSettings() SubspaceFeature_applyDefaultSettings((SubspaceFeature*)(self))
void QuantumSlipstream_applyDefaultSettings(_In_ QuantumSlipstream* self)
{
    ssdLockedTransaction(self->settings)
    {
        int32 loc = ssdVal(int32, self->settings, _S"loc", 0);
        if (loc != QSLOC_Default && loc != QSLOC_Custom)
            ssdSet(self->settings, _S"loc", true, stvar(int32, QSLOC_Default));
    }
}

extern SettingsPage*
SubspaceFeature_createSettingsPage(_In_ SubspaceFeature* self, SubspaceUI* ui);   // parent
#define parent_createSettingsPage(ui) \
    SubspaceFeature_createSettingsPage((SubspaceFeature*)(self), ui)
SettingsPage* QuantumSlipstream_createSettingsPage(_In_ QuantumSlipstream* self, SubspaceUI* ui)
{
    return SettingsPage(quantumslipstreampageCreate(self, ui));
}

void QuantumSlipstream_modDir(_In_ QuantumSlipstream* self, _Inout_ string* out)
{
    strClear(out);
    if (ssdVal(int32, self->settings, _S"loc", QSLOC_Default) == QSLOC_Custom)
        ssdStringOut(self->settings, _S"custom", out);
    if (strEmpty(*out))
        vfsGetFSPath(out, self->ss->fs, MODS_FILENAME);
}

void QuantumSlipstream_enabledMods(_In_ QuantumSlipstream* self, _Inout_ sa_string* out)
{
    saClear(out);
    ssdExportTypedArray(self->settings, _S"mods", string, out, false);
}

void QuantumSlipstream_creditsFile(_In_ QuantumSlipstream* self, _Inout_ string* out)
{
    Tweaks* tweaks = fregGet(Tweaks, self->ss->freg);
    strClear(out);
    if (tweaks && featureIsEnabled(tweaks) &&
        ssdVal(bool, tweaks->settings, _S"creditsmusic", false))
        ssdStringOut(tweaks->settings, _S"creditsfile", out);
}

static ModBuild* newBuild(QuantumSlipstream* self)
{
    string ftldat = 0, dir = 0, credits = 0;
    sa_string mods;
    saInit(&mods, string, 16);

    ssdStringOut(self->ss->settings, _S"ftl/exe", &ftldat);
    pathParent(&ftldat, ftldat);
    pathJoin(&ftldat, ftldat, FTLDAT_FILENAME);

    bool enabled = featureIsEnabled(self);
    if (enabled) {
        quantumslipstreamModDir(self, &dir);
        quantumslipstreamEnabledMods(self, &mods);
        quantumslipstreamCreditsFile(self, &credits);
    }

    ModBuild* ret = modbuildCreate(self->ss, ftldat, dir, mods, credits, enabled);
    saDestroy(&mods);
    strDestroy(&ftldat);
    strDestroy(&dir);
    strDestroy(&credits);
    return ret;
}

ModBuild* QuantumSlipstream_current(_In_ QuantumSlipstream* self)
{
    ModBuild* ret = NULL;
    withReadLock (&self->lock) {
        ret = objAcquire(self->build);
    }
    return ret;
}

bool QuantumSlipstream_prepare(_In_ QuantumSlipstream* self, bool cached)
{
    bool ret = false;
    withMutex (&self->buildlock) {
        ModBuild* build = newBuild(self);
        ModBuild* cur   = quantumslipstreamCurrent(self);

        ret = cur && cur->ok && strEq(cur->key, build->key) &&
            (strEmpty(cur->file) || vfsIsFile(self->ss->rootfs, cur->file));
        if (!ret) {
            ret = modbuildReuse(build);
            if (!ret && !cached) {
                modbuildRun(build);
                ret = true;
            }
            if (ret) {
                withWriteLock (&self->lock) {
                    objRelease(&self->build);
                    self->build = objAcquire(build);
                }
            }
        }
        objRelease(&cur);
        objRelease(&build);
    }
    return ret;
}

bool QuantumSlipstream_overlayFor(_In_ QuantumSlipstream* self, _Inout_ string* out,
                                  _In_opt_ strref ftldat)
{
    strClear(out);
    ModBuild* cur = quantumslipstreamCurrent(self);
    if (cur && cur->ok && strEqi(cur->ftldat, ftldat))
        strDup(out, cur->file);
    objRelease(&cur);
    return !strEmpty(*out);
}

void QuantumSlipstream_changed(_In_ QuantumSlipstream* self)
{
    ModBuildTask* task = modbuildtaskCreate(self);
    tqRun(self->ss->workq, &task);
}

extern void SubspaceFeature_enable(_In_ SubspaceFeature* self, bool enabled);   // parent
#define parent_enable(enabled) SubspaceFeature_enable((SubspaceFeature*)(self), enabled)
void QuantumSlipstream_enable(_In_ QuantumSlipstream* self, bool enabled)
{
    if (featureIsLocked(self))
        return;

    if (enabled)
        vfsCreateDir(self->ss->fs, MODS_FILENAME);
    parent_enable(enabled);
    quantumslipstreamChanged(self);
}

// The names and pictures of what is in a run are from the mods too
static void updateData(Subspace* ss, ModBuild* build)
{
    GameData* data = subspaceData(ss);
    if (!data || !strEqi(data->overlay, build->file)) {
        string dir = 0;
        pathParent(&dir, build->ftldat);
        if (subspaceLoadData(ss, dir))
            subspaceUpdateUI(ss);
        strDestroy(&dir);
    }
    objRelease(&data);
}

static void appendProblem(string* text, strref name, strref err)
{
    strNConcat(text, *text, _S"\n\n", name, name ? _S"\n" : NULL, err);
}

bool QuantumSlipstream_launch(_In_ QuantumSlipstream* self, _Inout_ string* overlay)
{
    Subspace* ss = self->ss;
    bool ret     = true;

    strClear(overlay);
    if (!featureIsEnabled(self))
        return true;

    quantumslipstreamPrepare(self, false);
    ModBuild* cur = quantumslipstreamCurrent(self);
    if (!cur)
        return true;
    updateData(ss, cur);   // a mod may have changed since the last time

    string text = 0;
    if (!cur->ok) {
        appendProblem(&text, NULL, langGet(ss, cur->err));
    } else {
        foreach (sarray, idx, string, mod, cur->mods) {
            string err = 0;
            if (htFind(cur->errors, string, mod, string, &err))
                appendProblem(&text, mod, langGet(ss, err));
            strDestroy(&err);
        }
        if (!strEmpty(cur->creditserr))
            appendProblem(&text, langGet(ss, _S"tweaks_creditsmusic"), langGet(ss, cur->creditserr));
    }

    if (!strEmpty(text)) {
        strPrepend(langGet(ss,
                           cur->ok ? _S"quantumslipstream_failed" :
                                     _S"quantumslipstream_failed_all"),
                   &text);
        ret = cxuiMessageBox(&(CxUiMessageBoxDesc){
                  .parent       = ss->ui->mainw->win,
                  .title        = langGet(ss, _S"feature_quantumslipstream"),
                  .text         = text,
                  .kind         = CXUI_MB_Warning,
                  .buttons      = CXUI_MB_Custom,
                  .custom       = { langGet(ss, _S"quantumslipstream_play"),
                                    langGet(ss, _S"quantumslipstream_cancel") },
                  .cancelButton = 2,
              }) == 1;
    }
    if (ret && cur->ok) {
        withMutex (&self->buildlock) {
            strDup(&self->launched, cur->file);
        }
        strDup(overlay, cur->file);
    }

    strDestroy(&text);
    objRelease(&cur);
    return ret;
}

void QuantumSlipstream_updateLockState(_In_ QuantumSlipstream* self, GameInst* inst)
{
    // NOTE: the GameInst lock may be held already
    bool locked = inst && inst->state != GI_Exited && inst->state != GI_Failed;

    bool oldlocked;
    withWriteLock (&self->lock) {
        oldlocked    = self->locked;
        self->locked = locked;
    }

    if (oldlocked != locked) {
        ssuiUpdateSettings(self->ss->ui, _S"features");
        ssuiUpdateSettings(self->ss->ui, _S"quantumslipstream");
        ssuiUpdateSettings(self->ss->ui, _S"tweaks");
    }
}

void QuantumSlipstream_destroy(_In_ QuantumSlipstream* self)
{
    // Autogen begins -----
    mutexDestroy(&self->buildlock);
    strDestroy(&self->launched);
    objRelease(&self->build);
    // Autogen ends -------
}

_objfactory_guaranteed ModBuildTask* ModBuildTask_create(QuantumSlipstream* feature)
{
    ModBuildTask* self;
    self = objInstCreate(ModBuildTask);

    self->feature = feature;
    self->name    = _S"ModBuildTask";

    objInstInit(self);
    return self;
}

uint32 ModBuildTask_run(_In_ ModBuildTask* self, _In_ TaskQueue* tq, _In_ TQWorker* worker,
                        _Inout_ TaskControl* tcon)
{
    QuantumSlipstream* feature = self->feature;
    Subspace* ss               = feature->ss;

    quantumslipstreamPrepare(feature, false);
    ModBuild* build = quantumslipstreamCurrent(feature);
    if (!build)
        return TASK_Result_Failure;

    updateData(ss, build);
    ssuiUpdateSettings(ss->ui, _S"quantumslipstream");
    ssuiUpdateSettings(ss->ui, _S"tweaks");
    modbuildCleanup(build);
    withMutex (&feature->buildlock) {
        // FTL can't open it while it's open for writing
        if (!strEq(build->file, feature->launched))
            modbuildFlush(build);
    }
    objRelease(&build);
    return TASK_Result_Success;
}
// Autogen begins -----
// clang-format off
#include "feature/quantumslipstream/quantumslipstream.auto.inc"
// clang-format on
// Autogen ends -------
