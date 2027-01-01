// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/streaks/streakspage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "feature/streaks/streakspage.h"
#include "feature/streaks/streaks.h"
#include "feature/publish/publish.h"
#include "run/categories.h"
#include "run/streak.h"
#include "ui/subspaceui.h"
#include "ui/win/settingswin.h"

_objfactory_guaranteed StreaksPage* StreaksPage_create(Streaks* feature, SubspaceUI* ui)
{
    StreaksPage* self;
    self = objInstCreate(StreaksPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"streaks";
    strDup(&self->title, langGet(self->ss, _S"feature_streaks"));
    strDup(&self->imgname, _S"streaks");

    objInstInit(self);
    return self;
}

static CxUiResult onCategory(stvlist* cvars, CxUiCommitEvent* ev)
{
    StreaksPage* self = stvlNextPtr(cvars);
    string name = 0, was = 0;
    streakCategory(&was, self->ss);
    strDup(&name, cxuiTextFieldText(self->category));
    if (categoriesClean(&name) && !strEq(name, was)) {
        ssdSet(self->feature->settings, _S"category", true, stvar(string, name));
        streakChanged(self->ss);
    }
    streakCategory(&name, self->ss);
    pageSetText(self->category, name);
    strDestroy(&name);
    strDestroy(&was);
    return CXUI_Default;
}

static CxUiResult onFair(stvlist* cvars, CxUiChangeEvent* ev)
{
    StreaksPage* self = stvlNextPtr(cvars);
    ssdSet(self->feature->settings, _S"fair", true, stvar(bool, cxuiCheckValue(self->fair)));
    return CXUI_Handled;
}

static CxUiResult onTitle(stvlist* cvars, CxUiCommitEvent* ev)
{
    StreaksPage* self = stvlNextPtr(cvars);
    string title = 0, was = 0;
    streakSiteTitle(&was, self->ss);
    strTrim(&title, cxuiTextFieldText(self->sitetitle), NULL);
    if (!strEq(title, was))
        streakSetSiteTitle(self->ss, title);
    streakSiteTitle(&title, self->ss);
    pageSetText(self->sitetitle, title);
    strDestroy(&title);
    strDestroy(&was);
    return CXUI_Default;
}

static CxUiResult onBrowse(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreaksPage* self = stvlNextPtr(cvars);
    string dir        = 0;
    ssdStringOut(self->feature->settings, _S"publishdir", &dir);
    if (pageBrowseFolder(self->ui->settingsw->win, langGet(self->ss, _S"publish_browse_title"), &dir)) {
        ssdSet(self->feature->settings, _S"publishdir", true, stvar(string, dir));
        streakspageUpdate(self);
    }
    strDestroy(&dir);
    return CXUI_Handled;
}

static CxUiResult onAuto(stvlist* cvars, CxUiChangeEvent* ev)
{
    StreaksPage* self = stvlNextPtr(cvars);
    ssdSet(self->feature->settings, _S"publishauto", true, stvar(bool, cxuiCheckValue(self->publishauto)));
    return CXUI_Handled;
}

static CxUiResult onPublish(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreaksPage* self = stvlNextPtr(cvars);
    publisherStart(self->feature->publisher, true);
    return CXUI_Handled;
}

static CxUiResult onPreview(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreaksPage* self = stvlNextPtr(cvars);
    publisherStart(self->feature->publisher, false);
    return CXUI_Handled;
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool StreaksPage_make(_In_ StreaksPage* self)
{
    Subspace* ss = self->ss;
    CxUiBox* box = pageColumn();

    pageText(box, langGet(ss, _S"streaks_long"), 0);
    pageSpace(box, 1, 8);
    CxUiBox* row = pageRow(box, 6);
    pageLabel(row, langGet(ss, _S"streaks_category"));
    self->category = pageTextField(row, 24, NULL, self);
    cxuiOnCommit(self->category, onCategory, stvar(ptr, self));
    pageSpace(box, 1, 8);
    self->fair = pageCheck(box, langGet(ss, _S"streaks_fair"), langGet(ss, _S"streaks_fair_tip"), onFair, self);

    pageSpace(box, 1, 8);
    pageSeparator(box);
    pageText(box, langGet(ss, _S"publish_long"), 0);
    row = pageRow(box, 8);
    pageLabel(row, langGet(ss, _S"publish_title"));
    self->sitetitle = pageTextField(row, 32, NULL, self);
    cxuiOnCommit(self->sitetitle, onTitle, stvar(ptr, self));
    row = pageRow(box, 8);
    pageLabel(row, langGet(ss, _S"publish_folder"));
    self->folder = pageTextField(row, 0, NULL, self);
    cxuiWidgetSetEnabled(self->folder, false);
    pageButton(row, langGet(ss, _S"settings_backup_browse"), onBrowse, self);
    self->publishauto =
        pageCheck(box, langGet(ss, _S"publish_auto"), langGet(ss, _S"publish_auto_tip"), onAuto, self);
    row           = pageRow(box, 8);
    self->preview = pageButton(row, langGet(ss, _S"publish_preview"), onPreview, self);
    self->publish = pageButton(row, langGet(ss, _S"publish_now"), onPublish, self);
    self->status  = pageText(box, _S"", 48);

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool StreaksPage_update(_In_ StreaksPage* self)
{
    string name = 0, dir = 0, text = 0;
    streakCategory(&name, self->ss);
    pageSetText(self->category, name);
    cxuiCheckSetValue(self->fair, ssdVal(bool, self->feature->settings, _S"fair", true));

    streakSiteTitle(&name, self->ss);
    pageSetText(self->sitetitle, name);

    ssdStringOut(self->feature->settings, _S"publishdir", &dir);
    bool can     = featureIsEnabled(self->feature);
    bool running = publisherGetState(self->feature->publisher, &text) == PUBLISH_Running;
    cxuiCheckSetValue(self->publishauto, ssdVal(bool, self->feature->settings, _S"publishauto", false));
    cxuiWidgetSetEnabled(self->publishauto, can && !strEmpty(dir));
    cxuiWidgetSetEnabled(self->publish, can && !running && !strEmpty(dir));
    cxuiWidgetSetEnabled(self->preview, can && !running);
    if (!strEmpty(dir))
        pathToPlatform(&dir, dir);
    pageSetText(self->folder, dir);
    pageLiteral(&text);
    cxuiLabelSetText(self->status, text);
    strDestroy(&name);
    strDestroy(&dir);
    strDestroy(&text);
    return true;
}

// Autogen begins -----
// clang-format off
#include "feature/streaks/streakspage.auto.inc"
// clang-format on
// Autogen ends -------
