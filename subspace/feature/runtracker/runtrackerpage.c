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
#include "feature/runtracker/runtracker.h"
#include "ui/subspaceui.h"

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

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool RunTrackerPage_make(_In_ RunTrackerPage* self)
{
    CxUiBox* box = pageColumn();

    pageTitle(box, langGet(self->ss, _S"settings_rundirfmt"));
    pageText(box, langGet(self->ss, _S"settings_rundirfmt_long"), 79);
    self->rundirtext = pageTextField(box, 0, onText, self);
    pageText(box, langGet(self->ss, _S"settings_rundirvar_list"), 0);

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool RunTrackerPage_update(_In_ RunTrackerPage* self)
{
    string temp = 0;
    ssdStringOutD(self->feature->settings, _S"rundirfmt", &temp, RUNDIRFMT_DEFAULT);
    pathToPlatform(&temp, temp);
    pageSetText(self->rundirtext, temp);

    strDestroy(&temp);
    return true;
}

// Autogen begins -----
// clang-format off
#include "feature/runtracker/runtrackerpage.auto.inc"
// clang-format on
// Autogen ends -------
