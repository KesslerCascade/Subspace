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

_objfactory_guaranteed AnimSheet* AnimSheet_create()
{
    AnimSheet* self;
    self = objInstCreate(AnimSheet);

    objInstInit(self);
    return self;
}

_objfactory_guaranteed AnimFrame* AnimFrame_create(AnimSheet* sheet)
{
    AnimFrame* self;
    self        = objInstCreate(AnimFrame);
    self->sheet = objAcquire(sheet);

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
    strDestroy(&self->kind);
    strDestroy(&self->image);
    // Autogen ends -------
}

void AnimSheet_destroy(_In_ AnimSheet* self)
{
    // Autogen begins -----
    strDestroy(&self->path);
    // Autogen ends -------
}

void AnimFrame_destroy(_In_ AnimFrame* self)
{
    // Autogen begins -----
    objRelease(&self->sheet);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "gamedata/blueprint.auto.inc"
// clang-format on
// Autogen ends -------
