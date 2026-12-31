// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/screenshot/screenshotpage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <math.h>
#include "feature/featureregistry.h"
#include "kbmgr/kbmgr.h"
#include "kbmgr/keymap.h"
#include "ui/win/settingswin.h"
#include "ui/subspaceui.h"

typedef struct ScreenshotToggle {
    strref setting;
    bool def;
    bool hastip;
} ScreenshotToggle;

typedef struct ScreenshotEventInfo {
    strref name;
    uint32 bit;
} ScreenshotEventInfo;

static const ScreenshotToggle toggles[] = {
    { _S"sound", true, false },          { _S"hidemouse", true, true },
    { _S"hidepause", false, true },      { _S"hideinfoblock", false, true },
    { _S"metadata", true, true },
};

// in two columns
static const ScreenshotEventInfo events[] = {
    { _S"ach", SSEvent_Ach },             { _S"rfs1", SSEvent_RFS1 },
    { _S"winfight", SSEvent_WinFight },   { _S"rfs2", SSEvent_RFS2 },
    { _S"destroyed", SSEvent_Destroyed }, { _S"rfs3", SSEvent_RFS3 },
    { _S"victory", SSEvent_Victory },     { _S"gameover", SSEvent_GameOver },
    { _S"credits", SSEvent_Credits },
};

_objfactory_guaranteed ScreenshotPage* ScreenshotPage_create(Screenshot* feature, SubspaceUI* ui)
{
    ScreenshotPage* self;
    self = objInstCreate(ScreenshotPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"screenshot";
    strDup(&self->title, langGet(self->ss, _S"feature_screenshot"));
    strDup(&self->imgname, _S"picture");

    objInstInit(self);

    self->mloc = ssloccontrolsCreate(self, false);
    self->aloc = ssloccontrolsCreate(self, true);

    return self;
}

// Gets the text of one of the feature's controls
static strref text(ScreenshotPage* self, strref name, strref suffix)
{
    string key = 0;
    strNConcat(&key, _S"screenshot_", name, suffix);
    strref ret = langGet(self->ss, key);
    if (ret == key)   // there is no such text
        ret = name;
    strDestroy(&key);
    return ret;
}

static CxUiResult onFormat(stvlist* cvars, CxUiChangeEvent* ev)
{
    ScreenshotPage* self = stvlNextPtr(cvars);
    strref fmt           = cxuiRadioGroupIndex(self->format) == 1 ? _S"jpeg" : _S"png";

    ssdSet(self->feature->settings, _S"format", true, stvar(strref, fmt));
    screenshotpageUpdateFormatActive(self, fmt);
    return CXUI_Handled;
}

static CxUiResult onToggle(stvlist* cvars, CxUiChangeEvent* ev)
{
    ScreenshotPage* self = stvlNextPtr(cvars);
    int32 i              = 0;
    if (!stvlNext(cvars, int32, &i))
        return CXUI_Default;

    ssdSet(self->feature->settings,
           toggles[i].setting,
           true,
           stvar(bool, cxuiCheckValue(self->toggles[i])));
    featureSendSettingCur(self->feature, toggles[i].setting);
    return CXUI_Handled;
}

static CxUiResult onEvent(stvlist* cvars, CxUiChangeEvent* ev)
{
    ScreenshotPage* self = stvlNextPtr(cvars);
    int32 i              = 0;
    if (!stvlNext(cvars, int32, &i))
        return CXUI_Default;

    SSDNode* sets = self->feature->settings;
    ssdLockedTransaction(sets)
    {
        uint32 bits = ssdVal(uint32, sets, _S"events", 0);
        if (cxuiCheckValue(self->events[i]))
            bits |= events[i].bit;
        else
            bits &= ~events[i].bit;
        ssdSet(sets, _S"events", true, stvar(uint32, bits));
    }

    featureSendSettingCur(self->feature, _S"events");
    return CXUI_Handled;
}

static void showQuality(ScreenshotPage* self, int32 quality)
{
    string num = 0;
    strFromInt32(&num, quality, 10);
    pageSetText(self->qualitynum, num);
    strDestroy(&num);
}

static CxUiResult onQuality(stvlist* cvars, CxUiChangeEvent* ev)
{
    ScreenshotPage* self = stvlNextPtr(cvars);
    int32 val            = (int32)round(cxuiSliderValue(self->quality));

    ssdSet(self->feature->settings, _S"jpegquality", true, stvar(int32, val));
    showQuality(self, val);
    return CXUI_Handled;
}

static CxUiResult onQualityNum(stvlist* cvars, CxUiChangeEvent* ev)
{
    ScreenshotPage* self = stvlNextPtr(cvars);
    int32 val            = 0;

    if (strToInt32(&val, cxuiTextFieldText(self->qualitynum), 10, true)) {
        val = clamp(val, 0, 100);
        ssdSet(self->feature->settings, _S"jpegquality", true, stvar(int32, val));
        cxuiSliderSetValue(self->quality, val);
    }
    return CXUI_Handled;
}

static CxUiResult onQualityNumDone(stvlist* cvars, CxUiCommitEvent* ev)
{
    ScreenshotPage* self = stvlNextPtr(cvars);
    showQuality(self, ssdVal(int32, self->feature->settings, _S"jpegquality", 95));
    return CXUI_Handled;
}

static CxUiResult onFilename(stvlist* cvars, CxUiChangeEvent* ev)
{
    ScreenshotPage* self = stvlNextPtr(cvars);
    string fname         = 0;

    strDup(&fname, cxuiTextFieldText(self->filename));
    if (strEmpty(fname))
        strDup(&fname, SCREENSHOTNAME_DEFAULT);
    ssdSet(self->feature->settings, _S"filename", true, stvar(string, fname));

    strDestroy(&fname);
    return CXUI_Handled;
}

static void updateHotkey(ScreenshotPage* self)
{
    string keyname = 0, title = 0;

    if (!keymapDisplay(&keyname, kbmgrGet(self->ss->kbmgr, _S"screenshot_take")))
        strDup(&keyname, langGet(self->ss, _S"screenshot_none"));
    strFormat(&title, langGet(self->ss, _S"screenshot_manual"), stvar(string, keyname));
    cxuiLabelSetText(self->manual, title);

    strDestroy(&keyname);
    strDestroy(&title);
}

static void makeFormat(ScreenshotPage* self, CxUiBox* box)
{
    CxUiBox* row = pageRow(box, 5);
    pageLabel(row, text(self, _S"filetype", NULL));

    self->format = pageRadioGroup(row, 0, onFormat, self);
    cxuiWidgetSetExpand(self->format, CXUI_EXPAND_None);
    CxUiBox* formats = pageRow(self->format, 8);
    pageRadio(formats, text(self, _S"png", NULL), NULL);
    pageRadio(formats, text(self, _S"jpg", NULL), NULL);

    pageSpace(row, 18, 1);
    pageLabel(row, text(self, _S"jpg_quality", NULL));
    CxUiSlider* quality = cxuiSliderCreate(
        &(CxUiSliderDesc){ .max = 100, .step = 1, .pageStep = 5, .ticks = 5, .length = 100 });
    cxuiWidgetSetExpand(quality, CXUI_EXPAND_H);
    cxuiOnChange(quality, onQuality, stvar(ptr, self));
    cxuiContainerAppend(row, quality);
    self->quality = quality;
    objRelease(&quality);

    self->qualitynum = pageTextField(row, 8, onQualityNum, self);
    cxuiTextFieldSetMaxLength(self->qualitynum, 3);
    cxuiOnCommit(self->qualitynum, onQualityNumDone, stvar(ptr, self));
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool ScreenshotPage_make(_In_ ScreenshotPage* self)
{
    CxUiBox* box = pageColumn();

    makeFormat(self, box);

    pageLabel(box, text(self, _S"filenamefmt", NULL));
    CxUiBox* namerow  = pageRow(box, 5);
    self->filename    = pageTextField(namerow, 0, onFilename, self);
    self->filenameext = pageLabel(namerow, _S".png");
    pageText(box, text(self, _S"filenamevar_list", NULL), 45);

    CxUiBox* togglebox = pageStack(box, 2);
    for (int32 i = 0; i < SCREENSHOT_NTOGGLES; i++) {
        strref name      = toggles[i].setting;
        self->toggles[i] = pageCheck(togglebox,
                                     text(self, name, NULL),
                                     toggles[i].hastip ? text(self, name, _S"_tip") : NULL,
                                     NULL,
                                     self);
        cxuiOnChange(self->toggles[i], onToggle, stvar(ptr, self), stvar(int32, i));
    }

    pageSeparator(box);
    self->manual = pageTitle(box, _S"");
    ssloccontrolsMake(self->mloc, box);

    pageSeparator(box);
    pageTitle(box, text(self, _S"auto", NULL));

    CxUiGridBox* grid = cxuiGridBoxCreate(&(CxUiGridBoxDesc){ .ncols = 2, .colGap = 8, .rowGap = 1 });
    cxuiContainerAppend(box, grid);
    for (int32 i = 0; i < SCREENSHOT_NEVENTS; i++) {
        self->events[i] = pageCheck(grid, text(self, events[i].name, NULL), NULL, NULL, self);
        cxuiOnChange(self->events[i], onEvent, stvar(ptr, self), stvar(int32, i));
    }
    objRelease(&grid);

    ssloccontrolsMake(self->aloc, box);

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool ScreenshotPage_update(_In_ ScreenshotPage* self)
{
    SSDNode* sets = self->feature->settings;
    string temp   = 0;

    updateHotkey(self);

    ssdStringOutD(sets, _S"filename", &temp, SCREENSHOTNAME_DEFAULT);
    pathToPlatform(&temp, temp);
    pageSetText(self->filename, temp);

    ssdStringOutD(sets, _S"format", &temp, _S"png");
    cxuiRadioGroupSetIndex(self->format, strEq(temp, _S"jpeg") ? 1 : 0);
    screenshotpageUpdateFormatActive(self, temp);

    for (int32 i = 0; i < SCREENSHOT_NTOGGLES; i++) {
        cxuiCheckSetValue(self->toggles[i],
                          ssdVal(bool, sets, toggles[i].setting, toggles[i].def));
    }

    int32 quality = ssdVal(int32, sets, _S"jpegquality", 95);
    cxuiSliderSetValue(self->quality, quality);
    showQuality(self, quality);

    uint32 bits = ssdVal(uint32, sets, _S"events", 0);
    for (int32 i = 0; i < SCREENSHOT_NEVENTS; i++) {
        cxuiCheckSetValue(self->events[i], (bits & events[i].bit) != 0);
    }

    ssloccontrolsUpdate(self->mloc);
    ssloccontrolsUpdate(self->aloc);
    strDestroy(&temp);
    return true;
}

void ScreenshotPage_updateFormatActive(_In_ ScreenshotPage* self, _In_opt_ strref fmt)
{
    bool jpeg = strEq(fmt, _S"jpeg");
    cxuiWidgetSetEnabled(self->quality, jpeg);
    cxuiWidgetSetEnabled(self->qualitynum, jpeg);
    cxuiLabelSetText(self->filenameext, jpeg ? _S".jpg" : _S".png");
}

extern bool SettingsPage_show(_In_ SettingsPage* self);   // parent
#define parent_show() SettingsPage_show((SettingsPage*)(self))
bool ScreenshotPage_show(_In_ ScreenshotPage* self)
{
    updateHotkey(self);
    return true;
}

void ScreenshotPage_destroy(_In_ ScreenshotPage* self)
{
    // Autogen begins -----
    objRelease(&self->mloc);
    objRelease(&self->aloc);
    // Autogen ends -------
}

_objfactory_guaranteed SSLocControls* SSLocControls_create(ScreenshotPage* page, bool isauto)
{
    SSLocControls* self;
    self = objInstCreate(SSLocControls);

    self->page   = page;
    self->ss     = page->ss;
    self->isauto = isauto;

    objInstInit(self);
    return self;
}

// Gets the settings for the location, as a reference the caller owns
static SSDNode* locSettings(SSLocControls* self)
{
    return ssdSubtree(self->page->feature->settings,
                      self->isauto ? _S"auto" : _S"manual",
                      SSD_Create_Hashtable);
}

static void setCustomDir(SSLocControls* self, strref dir)
{
    SSDNode* sets = locSettings(self);
    if (sets)
        ssdSet(sets, _S"custom", true, stvar(strref, dir));
    objRelease(&sets);
}

static CxUiResult onLocation(stvlist* cvars, CxUiChangeEvent* ev)
{
    SSLocControls* self = stvlNextPtr(cvars);
    int32 loc           = SSLOC_Global + cxuiRadioGroupIndex(self->group);

    SSDNode* sets = locSettings(self);
    if (sets)
        ssdSet(sets, _S"loc", true, stvar(int32, loc));
    objRelease(&sets);

    ssloccontrolsUpdateButtons(self, loc);
    return CXUI_Handled;
}

static CxUiResult onOpenGlobal(stvlist* cvars, CxUiActivateEvent* ev)
{
    SSLocControls* self = stvlNextPtr(cvars);
    string path         = 0;

    // it isn't there before the first screenshot
    vfsCreateAll(self->ss->fs, SCREENSHOTDIR_FILENAME);
    if (vfsGetFSPath(&path, self->ss->fs, SCREENSHOTDIR_FILENAME)) {
        pathToPlatform(&path, path);
        openFolder(path);
    }

    strDestroy(&path);
    return CXUI_Handled;
}

static CxUiResult onCustomDir(stvlist* cvars, CxUiChangeEvent* ev)
{
    SSLocControls* self = stvlNextPtr(cvars);
    string dir          = 0;

    pathFromPlatform(&dir, cxuiTextFieldText(self->ctext));
    pathNormalize(&dir);
    setCustomDir(self, dir);

    strDestroy(&dir);
    return CXUI_Handled;
}

static CxUiResult onBrowse(stvlist* cvars, CxUiActivateEvent* ev)
{
    SSLocControls* self = stvlNextPtr(cvars);
    string dir          = 0;

    SSDNode* sets = locSettings(self);
    if (sets && ssdStringOut(sets, _S"custom", &dir))
        pathParent(&dir, dir);
    objRelease(&sets);

    if (pageBrowseFolder(self->ss->ui->settingsw->win,
                         langGet(self->ss, _S"screenshot_custom_browse_title"),
                         &dir)) {
        setCustomDir(self, dir);
        pathToPlatform(&dir, dir);
        cxuiTextFieldSetText(self->ctext, dir);
    }

    strDestroy(&dir);
    return CXUI_Handled;
}

void SSLocControls_make(_In_ SSLocControls* self, CxUiBox* box)
{
    self->group = pageRadioGroup(box, 2, onLocation, self);

    CxUiBox* row = pageRow(self->group, 9);
    pageRadio(row,
              langGet(self->ss, _S"screenshot_global"),
              langGet(self->ss, _S"screenshot_global_tip"));
    self->globalopen = pageButton(row,
                                  langGet(self->ss, _S"screenshot_global_open"),
                                  onOpenGlobal,
                                  self);

    self->rundir = pageRadio(self->group,
                             langGet(self->ss, _S"screenshot_rundir"),
                             langGet(self->ss, _S"screenshot_rundir_tip"));

    row = pageRow(self->group, 9);
    pageRadio(row, langGet(self->ss, _S"screenshot_custom"), NULL);
    self->ctext   = pageTextField(row, 0, onCustomDir, self);
    self->cbrowse = pageButton(row, langGet(self->ss, _S"settings_ftl_browse"), onBrowse, self);
}

bool SSLocControls_update(_In_ SSLocControls* self)
{
    SSDNode* sets = locSettings(self);
    if (!sets)
        return false;

    int32 loc       = ssdVal(int32, sets, _S"loc", SSLOC_Global);
    bool runtracker = fregIsEnabled(self->ss->freg, _S"RunTracker");
    if (loc < SSLOC_Global || loc > SSLOC_Custom || (loc == SSLOC_Rundir && !runtracker))
        loc = SSLOC_Global;
    cxuiRadioGroupSetIndex(self->group, loc - SSLOC_Global);

    string dir = 0;
    ssdStringOut(sets, _S"custom", &dir);
    pathToPlatform(&dir, dir);
    pageSetText(self->ctext, dir);
    strDestroy(&dir);

    ssloccontrolsUpdateButtons(self, loc);
    cxuiWidgetSetEnabled(self->rundir, runtracker);

    objRelease(&sets);
    return true;
}

void SSLocControls_updateButtons(_In_ SSLocControls* self, int32 loc)
{
    cxuiWidgetSetEnabled(self->globalopen, loc == SSLOC_Global);
    cxuiWidgetSetEnabled(self->ctext, loc == SSLOC_Custom);
    cxuiWidgetSetEnabled(self->cbrowse, loc == SSLOC_Custom);
}

// Autogen begins -----
// clang-format off
#include "feature/screenshot/screenshotpage.auto.inc"
// clang-format on
// Autogen ends -------
