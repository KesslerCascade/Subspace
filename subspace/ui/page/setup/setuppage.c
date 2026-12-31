// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/page/setup/setuppage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "feature/featureregistry.h"
#include "gamemgr/gamefinder.h"
#include "gamemgr/gamemgr.h"
#include "menuentry.h"
#include "ui/subspaceui.h"
#include "ui/util/msgbox.h"
#include "ui/widget/bars.h"
#include "ui/win/settingswin.h"
#include "update/updater.h"

// The choices for where the save files are, in the order of their radio buttons
enum SaveOverrideKind {
    SAVEKIND_Subspace,
    SAVEKIND_User,
    SAVEKIND_Custom,
};

_objfactory_guaranteed SetupPage* SetupPage_create(SubspaceUI* ui)
{
    SetupPage* self;
    self = objInstCreate(SetupPage);

    self->ui = ui;
    self->ss = ui->ss;

    self->name = _S"setup";
    strDup(&self->title, langGet(self->ss, _S"settings_setup"));
    strDup(&self->imgname, _S"wrench-small-black");
    objInstInit(self);
    return self;
}

static void setCompatState(SetupPage* self, strref state)
{
    string key = 0;

    strDup(&self->compat, state);
    strConcat(&key, _S"settings_ftl_compat_", state);
    cxuiLabelSetText(self->ftlcompatlabel, langGet(self->ss, key));
    strAppend(&key, _S"_tip");
    cxuiWidgetSetTip(self->ftlcompatimg, langGet(self->ss, key));
    cxuiWidgetSetTip(self->ftlcompatlabel, langGet(self->ss, key));
    cxuiCanvasInvalidateAll(self->ftlcompatimg);

    strDestroy(&key);
}

static CxUiResult onCompatPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    CxUiSize sz     = cxuiDrawSize(ev->draw);
    string name     = 0;

    cxuiDrawFill(ev->draw,
                 0,
                 0,
                 sz.w,
                 sz.h,
                 cxuiPaletteColor(cxuiWidgetPalette(self->ftlcompatimg), CXUI_PAL_Panel));
    strConcat(&name, _S"compat-", self->compat);
    CxUiImage* img = ssuiImage(self->ui, name, cxuiDrawScale(ev->draw));
    if (img)
        cxuiDrawImage(ev->draw, img, NULL, (CxUiRect){ 0, 0, sz.w, sz.h });

    strDestroy(&name);
    return CXUI_Handled;
}

static CxUiResult onLanguage(stvlist* cvars, CxUiChangeEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    int32 item      = cxuiDropdownValue(self->langselect);

    if (item < 0 || item >= saSize(self->langids) ||
        strEq(self->langids.a[item], self->ss->langid))
        return CXUI_Handled;

    ssdSet(self->ss->settings, _S"ui/lang", true, stvar(string, self->langids.a[item]));

    int32 answer = msgBox(self->ss, &(CxUiMessageBoxDesc){ .parent  = self->ui->settingsw->win,
                                                           .title   = langGet(self->ss, _S"langconfirm_title"),
                                                           .text    = langGet(self->ss, _S"langconfirm"),
                                                           .kind    = CXUI_MB_Question,
                                                           .buttons = CXUI_MB_YesNo });
    if (answer == 1) {
        self->ss->reloadui = true;
        eventSignal(&self->ss->notify);
    }

    return CXUI_Handled;
}

static CxUiResult onColorBlind(stvlist* cvars, CxUiChangeEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    ssdSet(self->ss->settings,
           SETTING_COLORBLIND,
           true,
           stvar(bool, cxuiCheckValue(self->colorblindcheck)));
    ssuiUpdateMain(self->ui, _S"scrapgraph");
    ssuiUpdateMain(self->ui, _S"hullgraph");
    return CXUI_Handled;
}

static CxUiResult onBrowseFTL(stvlist* cvars, CxUiActivateEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    string dir = 0, path = 0;

    if (ssdStringOut(self->ss->settings, _S"ftl/exe", &dir))
        pathParent(&dir, dir);

    CxUiFileFilter filter = { langGet(self->ss, _S"exe_files"), FTL_FILTER };
    if (cxuiFileDialog(&(CxUiFileDialogDesc){ .parent = self->ui->settingsw->win,
                                              .title  = langGet(self->ss, _S"ftl_browse_title"),
                                              .filters    = &filter,
                                              .nfilters   = 1,
                                              .initialDir = dir },
                       &path) != CXUI_FILE_Cancelled) {
        pathToPlatform(&dir, path);
        cxuiTextFieldSetText(self->ftlloctext, dir);
        pathNormalize(&path);
        gmgrValidate(self->ss->gmgr, path, NULL);
    }

    strDestroy(&dir);
    strDestroy(&path);
    return CXUI_Handled;
}

static void updateSaveOverride(SetupPage* self)
{
    bool custom = cxuiRadioGroupIndex(self->saveoverridekind) == SAVEKIND_Custom;

    cxuiWidgetSetVisible(self->saveoverridekind, cxuiCheckValue(self->saveoverridecheck));
    cxuiWidgetSetEnabled(self->saveoverridetext, custom);
    cxuiWidgetSetEnabled(self->saveoverridebrowse, custom);
}

// Any of the save file location's widgets
static CxUiResult onSaveOverride(stvlist* cvars, CxUiChangeEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    string dir      = 0;

    if (cxuiCheckValue(self->saveoverridecheck)) {
        switch (cxuiRadioGroupIndex(self->saveoverridekind)) {
        case SAVEKIND_Subspace:
            strDup(&dir, SAVEOVERRIDE_SUBSPACE);
            break;
        case SAVEKIND_User:
            strDup(&dir, SAVEOVERRIDE_USER);
            break;
        case SAVEKIND_Custom:
            pathFromPlatform(&dir, cxuiTextFieldText(self->saveoverridetext));
            pathNormalize(&dir);
            break;
        }
    }

    // a custom location that isn't filled in yet is none
    if (strEmpty(dir))
        ssdRemove(self->ss->settings, _S"ftl/saveoverride");
    else
        ssdSet(self->ss->settings, _S"ftl/saveoverride", true, stvar(string, dir));

    updateSaveOverride(self);
    strDestroy(&dir);
    return CXUI_Handled;
}

static CxUiResult onBrowseSaveOverride(stvlist* cvars, CxUiActivateEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    string dir      = 0;

    if (ssdStringOut(self->ss->settings, _S"ftl/exe", &dir))
        pathParent(&dir, dir);

    if (pageBrowseFolder(self->ui->settingsw->win,
                         langGet(self->ss, _S"settings_saveoverride_browse_title"),
                         &dir)) {
        ssdSet(self->ss->settings, _S"ftl/saveoverride", true, stvar(string, dir));
        pathToPlatform(&dir, dir);
        cxuiTextFieldSetText(self->saveoverridetext, dir);
    }

    strDestroy(&dir);
    return CXUI_Handled;
}

static CxUiResult onMenu(stvlist* cvars, CxUiChangeEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    menuEntrySet(self->ss, cxuiCheckValue(self->menucheck));
    subspaceUpdateUI(self->ss);
    return CXUI_Handled;
}

static CxUiResult onUpdateCheck(stvlist* cvars, CxUiChangeEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    updaterAllow(self->ss->updater, cxuiCheckValue(self->updatecheck));
    return CXUI_Handled;
}

static CxUiResult onUpdateNow(stvlist* cvars, CxUiActivateEvent* ev)
{
    SetupPage* self = stvlNextPtr(cvars);
    updaterCheck(self->ss->updater);
    return CXUI_Handled;
}

void SetupPage_onValidateStart(_In_ SetupPage* self, _In_opt_ strref event, stvlist* params)
{
    if (!self->h)
        return;

    cxuiLabelSetText(self->ftlver, langGet(self->ss, _S"settings_ftl_ver_unknown"));
    setCompatState(self, _S"unknown");
}

void SetupPage_onValidateFinish(_In_ SetupPage* self, _In_opt_ strref event, stvlist* params)
{
    GameInst* inst = stvlNextObj(params, GameInst);
    if (!inst || !self->h)
        return;

    GameInstState state = ginstGetState(inst);
    // for failed and exited state, we want the dialog to show the results even though the settings
    // weren't updated
    if (state == GI_Failed) {
        cxuiLabelSetText(self->ftlver, langGet(self->ss, _S"settings_ftl_ver_unknown"));
        setCompatState(self, _S"incompat");
    } else if (state == GI_Exited) {
        cxuiLabelSetText(self->ftlver, langGet(self->ss, _S"settings_ftl_ver_unknown"));
        setCompatState(self, _S"unknown");
    } else {
        // otherwise just read the results from settings to avoid duplicating code
        setuppageUpdateCompatState(self);
    }
}

static void fillLanguages(SetupPage* self)
{
    hashtable languages, languages_rev;
    htInit(&languages, string, string, 32);
    htInit(&languages_rev, string, string, 32);
    langList(self->ss, &languages);

    foreach (hashtable, hti, languages) {
        htInsert(&languages_rev, strref, htiVal(strref, hti), strref, htiKey(strref, hti));
        saPush(&self->langnames, strref, htiVal(strref, hti));
    }

    foreach (sarray, idx, string, langname, self->langnames) {
        htelem elem = htFind(languages_rev, string, langname, none, NULL);
        if (elem) {
            cxuiDropdownAppend(self->langselect, langname);
            saPush(&self->langids, strref, hteVal(languages_rev, strref, elem));
        }
    }

    htDestroy(&languages);
    htDestroy(&languages_rev);
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool SetupPage_make(_In_ SetupPage* self)
{
    Subspace* ss = self->ss;
    CxUiBox* box = pageColumn();

    CxUiBox* langrow = pageRow(box, 6);
    pageLabel(langrow, langGet(ss, _S"settings_lang"));
    CxUiDropdown* langselect = cxuiDropdownCreate(NULL);
    cxuiOnChange(langselect, onLanguage, stvar(ptr, self));
    cxuiContainerAppend(langrow, langselect);
    self->langselect = langselect;
    objRelease(&langselect);
    fillLanguages(self);

    self->colorblindcheck = pageCheck(box,
                                      langGet(ss, _S"settings_colorblind"),
                                      langGet(ss, _S"settings_colorblind_tip"),
                                      onColorBlind,
                                      self);

    if (menuEntryState(ss) != MENU_Unavailable) {
        self->menucheck = pageCheck(box,
                                    langGet(ss, _S"settings_menu"),
                                    langGet(ss, _S"settings_menu_tip"),
                                    onMenu,
                                    self);
    }

    pageSpace(box, 1, 5);
    pageSeparator(box);

    pageTitle(box, langGet(ss, _S"settings_ftl_loc"));
    string loctext = 0;
    strFormat(&loctext, langGet(ss, _S"settings_ftl_loc_long"), stvar(strref, FTL_FILENAME));
    pageText(box, loctext, 60);
    strDestroy(&loctext);

    CxUiBox* ftlrow  = pageRow(box, 10);
    self->ftlloctext = pageTextField(ftlrow, 0, NULL, self);
    cxuiWidgetSetEnabled(self->ftlloctext, false);
    CxUiBox* compatrow = pageRow(ftlrow, 2);
    cxuiWidgetSetExpand(compatrow, CXUI_EXPAND_None);
    CxUiCanvas* compatimg = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(compatimg, cxuiLen(16), cxuiLen(16));
    cxuiWidgetSetExpand(compatimg, CXUI_EXPAND_None);
    cxuiWidgetSetEnabled(compatimg, false);   // so that it can't get focus
    cxuiOnPaint(compatimg, onCompatPaint, stvar(ptr, self));
    cxuiContainerAppend(compatrow, compatimg);
    self->ftlcompatimg = compatimg;
    objRelease(&compatimg);
    self->ftlcompatlabel = pageLabel(compatrow, langGet(ss, _S"settings_ftl_compat_unknown"));
    pageButton(ftlrow, langGet(ss, _S"settings_ftl_browse"), onBrowseFTL, self);

    CxUiBox* verrow = pageRow(box, 6);
    pageLabel(verrow, langGet(ss, _S"settings_ftl_ver"));
    self->ftlver = pageLabel(verrow, langGet(ss, _S"settings_ftl_ver_unknown"));

    pageSpace(box, 1, 4);

    self->saveoverridecheck = pageCheck(box,
                                        langGet(ss, _S"settings_saveoverride"),
                                        langGet(ss, SAVEOVERRIDE_TIP),
                                        onSaveOverride,
                                        self);
    self->saveoverridekind = pageRadioGroup(box, 2, onSaveOverride, self);
    pageRadio(self->saveoverridekind,
              langGet(ss, _S"settings_saveoverride_subspace"),
              langGet(ss, _S"settings_saveoverride_subspace_tip"));
    pageRadio(self->saveoverridekind,
              langGet(ss, _S"settings_saveoverride_user"),
              langGet(ss, _S"settings_saveoverride_user_tip"));
    CxUiBox* saverow = pageRow(self->saveoverridekind, 9);
    pageRadio(saverow, langGet(ss, _S"settings_saveoverride_folder"), NULL);
    self->saveoverridetext   = pageTextField(saverow, 0, onSaveOverride, self);
    self->saveoverridebrowse = pageButton(saverow,
                                          langGet(ss, _S"settings_saveoverride_browse"),
                                          onBrowseSaveOverride,
                                          self);

    if (updaterAvailable(ss->updater)) {
        pageSpace(box, 1, 5);
        pageSeparator(box);
        pageTitle(box, langGet(ss, _S"settings_updates"));
        self->updatecheck = pageCheck(box,
                                      langGet(ss, _S"settings_updates_check"),
                                      langGet(ss, _S"settings_updates_check_tip"),
                                      onUpdateCheck,
                                      self);
        CxUiBox* updaterow = pageRow(box, 8);
        self->updatenow    = pageButton(updaterow,
                                     langGet(ss, _S"settings_updates_now"),
                                     onUpdateNow,
                                     self);
        self->updatestatus = pageLabel(updaterow, _S"");
    }

    pageSpace(box, 1, 12);
    pageSeparator(box);
    pageText(box, langGet(ss, _S"settings_features_explainer"), 0);

    self->h = CxUiWidget(box);

    ssuiListen(self->ui, self, (uiNotifyCallback)SetupPage_onValidateStart, _S"Validate_Start");
    ssuiListen(self->ui, self, (uiNotifyCallback)SetupPage_onValidateFinish, _S"Validate_Finish");
    return true;
}

void SetupPage_updateCompatState(_In_ SetupPage* self)
{
    string temp = 0;

    ssdStringOut(self->ss->settings, _S"ftl/exe", &temp);
    pathToPlatform(&temp, temp);
    pageSetText(self->ftlloctext, temp);

    ssdStringOutD(self->ss->settings,
                  _S"ftl/ver",
                  &temp,
                  langGet(self->ss, _S"settings_ftl_ver_unknown"));
    cxuiLabelSetText(self->ftlver, temp);

    ssdStringOutD(self->ss->settings, _S"ftl/compat", &temp, _S"unknown");
    setCompatState(self, temp);

    strDestroy(&temp);
}

void SetupPage_updateUpdates(_In_ SetupPage* self)
{
    static const strref results[] = {
        [UPCHECK_Checking] = _S"settings_updates_checking",
        [UPCHECK_Latest]   = _S"settings_updates_latest",
        [UPCHECK_Newer]    = _S"update_available",
        [UPCHECK_Failed]   = _S"settings_updates_failed",
    };
    string text = 0;
    UpdateStatus st;

    if (!self->updatecheck)
        return;

    updaterGetStatus(self->ss->updater, &st);
    cxuiCheckSetValue(self->updatecheck, ssdVal(bool, self->ss->settings, _S"updates/check", false));
    cxuiWidgetSetEnabled(self->updatenow, st.checked != UPCHECK_Checking);
    if (results[st.checked])
        strFormat(&text, langGet(self->ss, results[st.checked]), stvar(string, st.version));
    cxuiLabelSetText(self->updatestatus, text);
    strDestroy(&text);
    updateStatusDestroy(&st);
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool SetupPage_update(_In_ SetupPage* self)
{
    foreach (sarray, idx, string, langid, self->langids) {
        if (strEq(self->ss->langid, langid)) {
            cxuiDropdownSetValue(self->langselect, idx);
            break;
        }
    }

    cxuiCheckSetValue(self->colorblindcheck,
                      ssdVal(bool, self->ss->settings, SETTING_COLORBLIND, false));

    if (self->menucheck) {
        // one that something else made isn't ours to remove
        MenuEntry entry = menuEntryState(self->ss);
        cxuiCheckSetValue(self->menucheck, entry != MENU_None);
        cxuiWidgetSetEnabled(self->menucheck, entry != MENU_Other);
    }

    setuppageUpdateCompatState(self);
    setuppageUpdateUpdates(self);

    string dir    = 0;
    bool override = ssdStringOut(self->ss->settings, _S"ftl/saveoverride", &dir);
    int32 kind    = SAVEKIND_Subspace;   // what is chosen when it is turned on

    if (strEq(dir, SAVEOVERRIDE_USER)) {
        kind = SAVEKIND_User;
    } else if (override && !strEq(dir, SAVEOVERRIDE_SUBSPACE)) {
        kind = SAVEKIND_Custom;
        pathToPlatform(&dir, dir);
        pageSetText(self->saveoverridetext, dir);
    }

    cxuiCheckSetValue(self->saveoverridecheck, override);
    cxuiRadioGroupSetIndex(self->saveoverridekind, kind);
    updateSaveOverride(self);

    strDestroy(&dir);
    return true;
}

_objinit_guaranteed bool SetupPage_init(_In_ SetupPage* self)
{
    // Autogen begins -----
    saInit(&self->langids, string, 1);
    saInit(&self->langnames, string, 1, SA_Sorted);
    return true;
    // Autogen ends -------
}

void SetupPage_destroy(_In_ SetupPage* self)
{
    // Autogen begins -----
    saDestroy(&self->langids);
    saDestroy(&self->langnames);
    strDestroy(&self->compat);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/page/setup/setuppage.auto.inc"
// clang-format on
// Autogen ends -------
