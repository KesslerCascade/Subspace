// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/runtracker/runtrackerpage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "feature/featureregistry.h"
#include "feature/runtracker/runtracker.h"
#include "run/categories.h"
#include "run/logformat.h"
#include "ui/subspaceui.h"
#include "ui/widget/categorybox.h"
#include "ui/win/settingswin.h"

_objfactory_guaranteed RunTrackerPage* RunTrackerPage_create(RunTracker* feature, SubspaceUI* ui)
{
    RunTrackerPage* self;
    self = objInstCreate(RunTrackerPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"runtracker";
    strDup(&self->title, langGet(self->ss, _S"feature_runtracker"));
    strDup(&self->imgname, _S"runtracker");

    objInstInit(self);
    return self;
}

static CxUiResult onText(stvlist* cvars, CxUiChangeEvent* ev)
{
    RunTrackerPage* self = stvlNextPtr(cvars);
    strref text = cxuiTextFieldText(self->rundirtext);

    ssdSet(self->feature->settings,
           _S"rundirfmt",
           true,
           stvar(strref, strEmpty(text) ? RUNDIRFMT_DEFAULT : text));
    return CXUI_Handled;
}

static void onCategory(void* ctx)
{
    RunTrackerPage* self = ctx;
    categoriesSetDefault(self->ss, self->category->value);
}

static void updateLiveActive(RunTrackerPage* self)
{
    bool live = cxuiCheckValue(self->live);
    cxuiWidgetSetEnabled(self->liveformat, live);
    cxuiWidgetSetEnabled(self->livefile, live);
    cxuiWidgetSetEnabled(self->livename, live && cxuiRadioGroupIndex(self->livefile) == 1);
    cxuiWidgetSetEnabled(self->liverunlog, live);
    cxuiWidgetSetEnabled(self->livecombat,
                         live && fregIsEnabled(self->ss->freg, _S"CombatLog"));
}

// Saves everything about the live log file
static CxUiResult onLive(stvlist* cvars, CxUiChangeEvent* ev)
{
    RunTrackerPage* self = stvlNextPtr(cvars);
    SSDNode* sets        = self->feature->settings;
    bool csv             = cxuiRadioGroupIndex(self->liveformat) == 1;

    ssdLockedTransaction(sets)
    {
        ssdSet(sets, _S"livelog/enabled", true, stvar(bool, cxuiCheckValue(self->live)));
        ssdSet(sets, _S"livelog/format", true, stvar(strref, csv ? _S"csv" : _S"jsonl"));
        ssdSet(sets,
               _S"livelog/custom",
               true,
               stvar(bool, cxuiRadioGroupIndex(self->livefile) == 1));
        ssdSet(sets, _S"livelog/runlog", true, stvar(bool, cxuiCheckValue(self->liverunlog)));
        ssdSet(sets, _S"livelog/combatlog", true, stvar(bool, cxuiCheckValue(self->livecombat)));
    }

    updateLiveActive(self);
    return CXUI_Handled;
}

// Only once the name is complete, or there would be a file for every letter during a run
static CxUiResult onLiveName(stvlist* cvars, CxUiCommitEvent* ev)
{
    RunTrackerPage* self = stvlNextPtr(cvars);
    string name          = 0;
    logCustomName(&name, cxuiTextFieldText(self->livename));
    pageSetText(self->livename, name);
    ssdSet(self->feature->settings, _S"livelog/filename", true, stvar(string, name));
    strDestroy(&name);
    return CXUI_Handled;
}

// Choices beside each other, after a label
// @param choices Receives the row they are in
static CxUiRadioGroup* makeChoices(CxUiBox** choices, RunTrackerPage* self, CxUiBox* box,
                                   strref label, strref first, strref firsttip, strref second,
                                   strref secondtip)
{
    CxUiBox* row = pageRow(box, 5);
    pageLabel(row, langGet(self->ss, label));

    CxUiRadioGroup* group = pageRadioGroup(row, 0, onLive, self);
    cxuiWidgetSetExpand(group, CXUI_EXPAND_None);
    *choices = pageRow(group, 8);
    pageRadio(*choices, langGet(self->ss, first), langGet(self->ss, firsttip));
    pageRadio(*choices, langGet(self->ss, second), langGet(self->ss, secondtip));
    return group;
}

static void makeLive(RunTrackerPage* self, CxUiBox* box)
{
    pageSeparator(box);
    pageTitle(box, langGet(self->ss, _S"livelog_title"));
    pageText(box, langGet(self->ss, _S"livelog_long"), 45);
    self->live = pageCheck(box, langGet(self->ss, _S"livelog_enabled"), NULL, onLive, self);

    CxUiBox* choices;
    self->liveformat = makeChoices(&choices,
                                   self,
                                   box,
                                   _S"livelog_format",
                                   _S"livelog_jsonl",
                                   _S"livelog_jsonl_tip",
                                   _S"livelog_csv",
                                   _S"livelog_csv_tip");
    self->livefile   = makeChoices(&choices,
                                 self,
                                 box,
                                 _S"livelog_file",
                                 _S"livelog_perrun",
                                 _S"livelog_perrun_tip",
                                 _S"livelog_custom",
                                 _S"livelog_custom_tip");
    self->livename   = pageTextField(choices, 20, NULL, self);
    cxuiWidgetSetTip(self->livename, langGet(self->ss, _S"livelog_custom_tip"));
    cxuiOnCommit(self->livename, onLiveName, stvar(ptr, self));

    CxUiBox* row = pageRow(box, 8);
    pageLabel(row, langGet(self->ss, _S"livelog_contents"));
    self->liverunlog = pageCheck(row, langGet(self->ss, _S"export_runlog"), NULL, onLive, self);
    self->livecombat = pageCheck(row,
                                 langGet(self->ss, _S"export_combatlog"),
                                 langGet(self->ss, _S"livelog_combatlog_tip"),
                                 onLive,
                                 self);
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool RunTrackerPage_make(_In_ RunTrackerPage* self)
{
    CxUiBox* box = pageColumn();

    CxUiBox* row = pageRow(box, 5);
    pageLabel(row, langGet(self->ss, _S"settings_category"));
    self->category = categoryboxCreate(self->ss, onCategory, self);
    cxuiContainerAppend(row, self->category->box);
    pageSeparator(box);

    pageTitle(box, langGet(self->ss, _S"settings_rundirfmt"));
    pageText(box, langGet(self->ss, _S"settings_rundirfmt_long"), 79);
    self->rundirtext = pageTextField(box, 0, onText, self);
    pageText(box, langGet(self->ss, _S"settings_rundirvar_list"), 45);
    makeLive(self, box);

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool RunTrackerPage_update(_In_ RunTrackerPage* self)
{
    string temp = 0;
    categoriesDefault(&temp, self->ss);
    categoryboxSetValue(self->category, temp);
    self->category->win = self->ui->settingsw->win;

    ssdStringOutD(self->feature->settings, _S"rundirfmt", &temp, RUNDIRFMT_DEFAULT);
    pathToPlatform(&temp, temp);
    pageSetText(self->rundirtext, temp);

    SSDNode* sets = self->feature->settings;
    ssdStringOutD(sets, _S"livelog/format", &temp, _S"jsonl");
    cxuiRadioGroupSetIndex(self->liveformat, strEq(temp, _S"csv") ? 1 : 0);
    cxuiRadioGroupSetIndex(self->livefile, ssdVal(bool, sets, _S"livelog/custom", false) ? 1 : 0);
    cxuiCheckSetValue(self->live, ssdVal(bool, sets, _S"livelog/enabled", false));
    cxuiCheckSetValue(self->liverunlog, ssdVal(bool, sets, _S"livelog/runlog", true));
    cxuiCheckSetValue(self->livecombat, ssdVal(bool, sets, _S"livelog/combatlog", true));
    string name = 0;
    ssdStringOutD(sets, _S"livelog/filename", &temp, NULL);
    logCustomName(&name, temp);
    pageSetText(self->livename, name);
    updateLiveActive(self);

    strDestroy(&name);
    strDestroy(&temp);
    return true;
}

void RunTrackerPage_destroy(_In_ RunTrackerPage* self)
{
    // Autogen begins -----
    objRelease(&self->category);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "feature/runtracker/runtrackerpage.auto.inc"
// clang-format on
// Autogen ends -------
