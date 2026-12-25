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
#include "feature/tweaks/tweaks.h"
#include "ui/subspaceui.h"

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

static CxUiResult onCreditsMusic(stvlist* cvars, CxUiChangeEvent* ev)
{
    TweaksPage* self = stvlNextPtr(cvars);
    setToggle(self, _S"creditsmusic", self->creditsmusic);
    return CXUI_Handled;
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

    cxuiCheckSetValue(self->preserveload, ssdVal(bool, sets, _S"preserveload", false));
    cxuiCheckSetValue(self->savecompat, ssdVal(bool, sets, _S"savecompat", false));
    cxuiCheckSetValue(self->postgamesave, ssdVal(bool, sets, _S"postgamesave", false));
    cxuiCheckSetValue(self->creditsmusic, ssdVal(bool, sets, _S"creditsmusic", false));
    return true;
}

// Autogen begins -----
// clang-format off
#include "feature/tweaks/tweakspage.auto.inc"
// clang-format on
// Autogen ends -------
