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
#include "run/categories.h"
#include "run/streak.h"
#include "ui/subspaceui.h"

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

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool StreaksPage_update(_In_ StreaksPage* self)
{
    string name = 0;
    streakCategory(&name, self->ss);
    pageSetText(self->category, name);
    cxuiCheckSetValue(self->fair, ssdVal(bool, self->feature->settings, _S"fair", true));
    strDestroy(&name);
    return true;
}

// Autogen begins -----
// clang-format off
#include "feature/streaks/streakspage.auto.inc"
// clang-format on
// Autogen ends -------
