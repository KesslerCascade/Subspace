// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "gamedata/blueprint.h"
// clang-format on
// ==================== Auto-generated section ends ======================

_objfactory_guaranteed Blueprint* Blueprint_create()
{
    Blueprint* self;
    self = objInstCreate(Blueprint);

    objInstInit(self);
    return self;
}

void Blueprint_destroy(_In_ Blueprint* self)
{
    // Autogen begins -----
    strDestroy(&self->title);
    strDestroy(&self->titleid);
    strDestroy(&self->shorttitle);
    strDestroy(&self->shortid);
    strDestroy(&self->icon);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "gamedata/blueprint.auto.inc"
// clang-format on
// Autogen ends -------
