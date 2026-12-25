// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/gameinfo/statlayoutinfo.h"
// clang-format on
// ==================== Auto-generated section ends ======================

_objfactory_guaranteed StatLayoutInfo* StatLayoutInfo_create(_In_opt_ strref title, _In_opt_ strref value, bool span)
{
    StatLayoutInfo* self;
    self = objInstCreate(StatLayoutInfo);

    strDup(&self->title, title);
    strDup(&self->value, value);
    self->span = span;

    objInstInit(self);

    return self;
}

void StatLayoutInfo_destroy(_In_ StatLayoutInfo* self)
{
    // Autogen begins -----
    strDestroy(&self->title);
    strDestroy(&self->value);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/gameinfo/statlayoutinfo.auto.inc"
// clang-format on
// Autogen ends -------
