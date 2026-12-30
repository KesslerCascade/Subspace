// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/savemanager/savemanagerpage.h"
// clang-format on
// ==================== Auto-generated section ends ======================

#include "feature/savemanager/savemanager.h"
#include "ui/subspaceui.h"

_objfactory_guaranteed SaveManagerPage* SaveManagerPage_create(SaveManager* feature, SubspaceUI* ui)
{
    SaveManagerPage* self;
    self = objInstCreate(SaveManagerPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"savemanager";
    strDup(&self->title, langGet(self->ss, _S"feature_savemanager"));
    strDup(&self->imgname, _S"save");

    objInstInit(self);
    return self;
}

static CxUiResult onText(stvlist* cvars, CxUiChangeEvent* ev)
{
    SaveManagerPage* self = stvlNextPtr(cvars);
    strref text = cxuiTextFieldText(self->savenametext);

    ssdSet(self->feature->settings,
           _S"savename",
           true,
           stvar(strref, strEmpty(text) ? SAVENAME_DEFAULT : text));
    return CXUI_Handled;
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool SaveManagerPage_make(_In_ SaveManagerPage* self)
{
    CxUiBox* box = pageColumn();

    pageTitle(box, langGet(self->ss, _S"settings_savenamefmt"));
    pageText(box, langGet(self->ss, _S"settings_savenamefmt_long"), 41);
    self->savenametext = pageTextField(box, 0, onText, self);
    pageText(box, langGet(self->ss, _S"settings_savenamevar_list"), 0);

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool SaveManagerPage_update(_In_ SaveManagerPage* self)
{
    string temp = 0;
    ssdStringOutD(self->feature->settings, _S"savename", &temp, SAVENAME_DEFAULT);
    pageSetText(self->savenametext, temp);

    strDestroy(&temp);
    return true;
}

// Autogen begins -----
// clang-format off
#include "feature/savemanager/savemanagerpage.auto.inc"
// clang-format on
// Autogen ends -------
