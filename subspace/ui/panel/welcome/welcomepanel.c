// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/welcome/welcomepanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/subspaceui.h"
#include "ui/win/settingswin.h"

_objfactory_guaranteed WelcomePanel* WelcomePanel_create(SubspaceUI* ui)
{
    WelcomePanel* self;
    self = objInstCreate(WelcomePanel);
    self->ss = ui->ss;
    self->ui   = ui;
    self->name = _S"welcome";
    objInstInit(self);
    return self;
}

static void showSettings(SubspaceUI* ui)
{
    settingswinShow(ui->settingsw);
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool WelcomePanel_make(_In_ WelcomePanel* self)
{
    Subspace* ss = self->ss;

    self->text = flowtextCreate(self->ui, false);
    flowtextAdd(self->text, langGet(ss, _S"welcome"), 14, true, 0);
    flowtextAdd(self->text, langGet(ss, _S"welcomesubheader"), 10, false, 19);
    flowtextAdd(self->text, langGet(ss, _S"welcomefirst"), 12, false, 19);
    flowtextAddButton(self->text,
                      langGet(ss, _S"welcomeopt1"),
                      langGet(ss, _S"settings"),
                      _S"wrench-small",
                      langGet(ss, _S"welcomeopt2"),
                      12,
                      0,
                      showSettings);
    self->h = objAcquire(CxUiWidget(self->text->canvas));

    return parent_make();
}

void WelcomePanel_destroy(_In_ WelcomePanel* self)
{
    // Autogen begins -----
    objRelease(&self->text);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/welcome/welcomepanel.auto.inc"
// clang-format on
// Autogen ends -------
