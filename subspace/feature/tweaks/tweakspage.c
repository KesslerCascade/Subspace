// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/tweaks/tweakspage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "feature/featureregistry.h"
#include "feature/quantumslipstream/quantumslipstream.h"
#include "feature/tweaks/tweaks.h"
#include "ui/subspaceui.h"
#include "ui/win/settingswin.h"

#define FPS_LOWEST 30

// The choices of a frame rate, followed by one of the player's own
static const int32 fpschoices[] = { 30, 60, 120 };
static const int32 numfps       = sizeof(fpschoices) / sizeof(fpschoices[0]);

_objfactory_guaranteed TweaksPage* TweaksPage_create(Tweaks* feature, SubspaceUI* ui)
{
    TweaksPage* self;
    self = objInstCreate(TweaksPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"tweaks";
    strDup(&self->title, langGet(self->ss, _S"feature_tweaks"));
    strDup(&self->imgname, _S"tweaks");

    objInstInit(self);
    return self;
}

static void showCustomFps(TweaksPage* self)
{
    string text = 0;
    strFromInt32(&text, ssdVal(int32, self->feature->settings, _S"targetfps", 60), 10);
    pageSetText(self->fpscustom, text);
    strDestroy(&text);
}

static CxUiResult onFps(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    int32 choice     = cxuiRadioGroupIndex(self->fps);

    if (choice >= 0 && choice < numfps) {
        ssdSet(self->feature->settings, _S"targetfps", true, stvar(int32, fpschoices[choice]));
        cxuiTextFieldSetText(self->fpscustom, _S"");
        cxuiWidgetSetEnabled(self->fpscustom, false);
    } else {
        cxuiWidgetSetEnabled(self->fpscustom, true);
        showCustomFps(self);
    }

    featureSendSettingCur(self->feature, _S"targetfps");
    return CXUI_Handled;
}

static CxUiResult onCustomFps(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    int32 val        = 0;

    if (strToInt32(&val, cxuiTextFieldText(self->fpscustom), 10, true)) {
        ssdSet(self->feature->settings,
               _S"targetfps",
               true,
               stvar(int32, clamplow(val, FPS_LOWEST)));
        featureSendSettingCur(self->feature, _S"targetfps");
    }
    return CXUI_Handled;
}

static CxUiResult onCustomFpsDone(stvlist* cvars, CxUiCommitEvent* ev)
{
    showCustomFps(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static void setToggle(TweaksPage* self, strref setting, CxUiCheck* check)
{
    ssdSet(self->feature->settings, setting, true, stvar(bool, cxuiCheckValue(check)));
    featureSendSettingCur(self->feature, setting);
}

static CxUiResult onFixedStep(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    setToggle(self, _S"fixedstep", self->fixedstep);
    return CXUI_Handled;
}

static CxUiResult onPreserveLoad(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    setToggle(self, _S"preserveload", self->preserveload);
    return CXUI_Handled;
}

static CxUiResult onSaveCompat(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    setToggle(self, _S"savecompat", self->savecompat);
    return CXUI_Handled;
}

static CxUiResult onPostGameSave(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    setToggle(self, _S"postgamesave", self->postgamesave);
    return CXUI_Handled;
}

// The music is added to the game's files by Quantum Slipstream
static void creditsChanged(TweaksPage* self)
{
    QuantumSlipstream* qs = fregGet(QuantumSlipstream, self->ss->freg);
    if (qs)
        quantumslipstreamChanged(qs);
    tweakspageUpdateCredits(self);
}

static CxUiResult onCreditsMusic(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    setToggle(self, _S"creditsmusic", self->creditsmusic);
    creditsChanged(self);
    return CXUI_Handled;
}

static void setCreditsFile(TweaksPage* self, strref path)
{
    ssdSet(self->feature->settings, _S"creditsfile", true, stvar(strref, path));
    creditsChanged(self);
}

static CxUiResult onCreditsFile(stvlist* cvars, CxUiCommitEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    string path = 0, old = 0;

    pathFromPlatform(&path, cxuiTextFieldText(self->creditsfile));
    pathNormalize(&path);
    ssdStringOut(self->feature->settings, _S"creditsfile", &old);
    if (!strEq(path, old))
        setCreditsFile(self, path);

    strDestroy(&path);
    strDestroy(&old);
    return CXUI_Handled;
}

static CxUiResult onCreditsBrowse(stvlist* cvars, CxUiActivateEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    string dir = 0, path = 0;

    if (ssdStringOut(self->feature->settings, _S"creditsfile", &dir))
        pathParent(&dir, dir);

    CxUiFileFilter filter = { langGet(self->ss, _S"tweaks_creditsfile_type"), _S"*.ogg" };
    if (cxuiFileDialog(&(CxUiFileDialogDesc){ .parent     = self->ui->settingsw->win,
                                              .title      = langGet(self->ss, _S"tweaks_creditsfile_title"),
                                              .filters    = &filter,
                                              .nfilters   = 1,
                                              .initialDir = dir },
                       &path) != CXUI_FILE_Cancelled) {
        pathNormalize(&path);
        setCreditsFile(self, path);
    }

    strDestroy(&dir);
    strDestroy(&path);
    return CXUI_Handled;
}

void TweaksPage_updateCredits(_In_ TweaksPage* self)
{
    Subspace* ss          = self->ss;
    QuantumSlipstream* qs = fregGet(QuantumSlipstream, ss->freg);
    bool enabled          = qs && featureIsEnabled(qs);
    bool locked           = qs && featureIsLocked(qs);
    bool canchange        = enabled && !locked;
    bool canchoose        = canchange && cxuiCheckValue(self->creditsmusic);
    string path           = 0;
    ssdStringOut(self->feature->settings, _S"creditsfile", &path);

    strref note = NULL;
    if (!enabled)
        note = _S"tweaks_creditsfile_noqs";
    else if (locked)
        note = _S"quantumslipstream_locked";
    else if (canchoose && !strEmpty(path) && !ModBuild_isVorbis(ss->rootfs, path))
        note = _S"tweaks_creditsfile_bad";
    cxuiLabelSetText(self->creditsnote, note ? langGet(ss, note) : NULL);

    pathToPlatform(&path, path);
    pageSetText(self->creditsfile, path);
    cxuiWidgetSetEnabled(self->creditsmusic, canchange);
    cxuiWidgetSetEnabled(self->creditsfile, canchoose);
    cxuiWidgetSetEnabled(self->creditsbrowse, canchoose);
    strDestroy(&path);
}

static CxUiCheck* addToggle(TweaksPage* self, CxUiBox* box, strref name, CxUiChangeFn changed)
{
    string tip = 0;
    strConcat(&tip, name, _S"_tip");
    CxUiCheck* ret = pageCheck(box, langGet(self->ss, name), langGet(self->ss, tip), changed, self);
    strDestroy(&tip);
    return ret;
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool TweaksPage_make(_In_ TweaksPage* self)
{
    Subspace* ss = self->ss;
    CxUiBox* box = pageColumn();

    pageTitle(box, langGet(ss, _S"tweaks_targetfps"));
    pageText(box, langGet(ss, _S"tweaks_targetfps_desc"), 49);

    self->fps = pageRadioGroup(box, 4, onFps, self);
    pageRadio(self->fps, langGet(ss, _S"tweaks_30fps"), NULL);
    pageRadio(self->fps, langGet(ss, _S"tweaks_60fps"), NULL);
    pageRadio(self->fps, langGet(ss, _S"tweaks_120fps"), NULL);
    CxUiBox* customrow = pageRow(self->fps, 9);
    pageRadio(customrow, langGet(ss, _S"tweaks_custom"), NULL);
    self->fpscustom = pageTextField(customrow, 10, onCustomFps, self);
    cxuiTextFieldSetMaxLength(self->fpscustom, 4);
    cxuiOnCommit(self->fpscustom, onCustomFpsDone, stvar(ptr, self));
    self->fixedstep = addToggle(self, box, _S"tweaks_fixedstep", onFixedStep);

    pageSpace(box, 1, 10);
    pageSeparator(box);
    pageTitle(box, langGet(ss, _S"tweaks_savegame"));
    self->preserveload = addToggle(self, box, _S"tweaks_preserveload", onPreserveLoad);
    self->savecompat   = addToggle(self, box, _S"tweaks_savecompat", onSaveCompat);
    self->postgamesave = addToggle(self, box, _S"tweaks_postgamesave", onPostGameSave);

    pageSpace(box, 1, 10);
    pageSeparator(box);
    pageTitle(box, langGet(ss, _S"tweaks_audio"));
    self->creditsmusic = addToggle(self, box, _S"tweaks_creditsmusic", onCreditsMusic);
    CxUiBox* filerow   = pageRow(box, 9);
    pageLabel(filerow, langGet(ss, _S"tweaks_creditsfile"));
    self->creditsfile = pageTextField(filerow, 0, NULL, self);
    cxuiOnCommit(self->creditsfile, onCreditsFile, stvar(ptr, self));
    self->creditsbrowse = pageButton(filerow, langGet(ss, _S"settings_ftl_browse"), onCreditsBrowse, self);
    self->creditsnote   = pageText(box, NULL, 34);

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool TweaksPage_update(_In_ TweaksPage* self)
{
    SSDNode* sets = self->feature->settings;
    int32 val     = ssdVal(int32, sets, _S"targetfps", 60);
    int32 choice  = 0;

    while (choice < numfps && fpschoices[choice] != val) choice++;

    // a rate of the player's own can be typed a digit at a time, passing the other choices
    if (choice == numfps || cxuiRadioGroupIndex(self->fps) != numfps) {
        cxuiRadioGroupSetIndex(self->fps, choice);
        cxuiWidgetSetEnabled(self->fpscustom, choice == numfps);
        if (choice == numfps)
            showCustomFps(self);
    }

    cxuiCheckSetValue(self->fixedstep, ssdVal(bool, sets, _S"fixedstep", false));
    cxuiCheckSetValue(self->preserveload, ssdVal(bool, sets, _S"preserveload", false));
    cxuiCheckSetValue(self->savecompat, ssdVal(bool, sets, _S"savecompat", false));
    cxuiCheckSetValue(self->postgamesave, ssdVal(bool, sets, _S"postgamesave", false));
    cxuiCheckSetValue(self->creditsmusic, ssdVal(bool, sets, _S"creditsmusic", false));
    tweakspageUpdateCredits(self);
    return true;
}

// Autogen begins -----
// clang-format off
#include "feature/tweaks/tweakspage.auto.inc"
// clang-format on
// Autogen ends -------
