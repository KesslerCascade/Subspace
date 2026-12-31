// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/widget/categorybox.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "lang/lang.h"
#include "run/categories.h"
#include "ui/win/categorydialog.h"

static void fill(CategoryBox* self)
{
    bool found = strEmpty(self->value);
    int32 skip = self->mixed ? 1 : 0;

    saDestroy(&self->names);
    categoriesList(&self->names, self->ss);
    foreach (sarray, idx, string, name, self->names) {
        found = found || strEqi(name, self->value);
    }
    if (!found)
        saPush(&self->names, string, self->value);

    cxuiDropdownClear(self->box);
    if (self->mixed)
        cxuiDropdownAppend(self->box, langGet(self->ss, _S"category_different"));
    cxuiDropdownAppend(self->box, langGet(self->ss, _S"category_none"));
    foreach (sarray, idx, string, name, self->names) {
        cxuiDropdownAppend(self->box, name);
    }
    cxuiDropdownAppend(self->box, langGet(self->ss, _S"category_new"));

    cxuiDropdownSetValue(self->box, self->different ? 0 : skip);
    foreach (sarray, idx, string, name, self->names) {
        if (!self->different && strEqi(name, self->value))
            cxuiDropdownSetValue(self->box, idx + 1 + skip);
    }
}

static void choose(CategoryBox* self, strref value)
{
    self->different = false;
    strDup(&self->value, value);
    if (self->changed)
        self->changed(self->ctx);
}

static bool askNew(stvlist* cvars, stvlist* args)
{
    CategoryBox* self = stvlNextObj(cvars, CategoryBox);
    string name       = 0;
    if (self->win && categoryNew(self->ss, self->win, &name))
        choose(self, name);
    fill(self);
    strDestroy(&name);
    return true;
}

static CxUiResult onChange(stvlist* cvars, CxUiChangeEvent* ev)
{
    CategoryBox* self = stvlNextPtr(cvars);
    int32 at          = cxuiDropdownValue(self->box) - (self->mixed ? 1 : 0);

    if (at < 0) {
        self->different = self->mixed;
        if (self->changed)
            self->changed(self->ctx);
    } else if (at == 0) {
        choose(self, NULL);
    } else if (at <= saSize(self->names)) {
        choose(self, self->names.a[at - 1]);
    } else {
        // once the list has closed
        cxuiPost(closureCreate(askNew, stvar(object, self)));
    }
    return CXUI_Handled;
}

_objfactory_guaranteed CategoryBox* CategoryBox_create(Subspace* ss, CategoryBoxFn changed, void* ctx)
{
    CategoryBox* self;
    self = objInstCreate(CategoryBox);

    self->ss      = ss;
    self->changed = changed;
    self->ctx     = ctx;
    self->box     = cxuiDropdownCreate(&(CxUiDropdownDesc){ .columns = 24 });
    cxuiOnChange(self->box, onChange, stvar(ptr, self));

    objInstInit(self);
    return self;
}

void CategoryBox_setValue(_In_ CategoryBox* self, _In_opt_ strref value)
{
    self->different = false;
    strDup(&self->value, value);
    fill(self);
}

void CategoryBox_setDifferent(_In_ CategoryBox* self)
{
    self->mixed     = true;
    self->different = true;
    strClear(&self->value);
    fill(self);
}
_objinit_guaranteed bool CategoryBox_init(_In_ CategoryBox* self)
{
    // Autogen begins -----
    saInit(&self->names, string, 1);
    return true;
    // Autogen ends -------
}

void CategoryBox_destroy(_In_ CategoryBox* self)
{
    // Autogen begins -----
    objRelease(&self->box);
    strDestroy(&self->value);
    saDestroy(&self->names);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/widget/categorybox.auto.inc"
// clang-format on
// Autogen ends -------
