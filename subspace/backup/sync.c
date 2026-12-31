// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "backup/sync.h"
// clang-format on
// ==================== Auto-generated section ends ======================

_objfactory_guaranteed SyncComputer* SyncComputer_create()
{
    SyncComputer* self;
    self = objInstCreate(SyncComputer);

    objInstInit(self);

    return self;
}

void SyncComputer_destroy(_In_ SyncComputer* self)
{
    // Autogen begins -----
    strDestroy(&self->install);
    strDestroy(&self->name);
    objRelease(&self->note);
    // Autogen ends -------
}

_objfactory_guaranteed SyncLook* SyncLook_create()
{
    SyncLook* self;
    self = objInstCreate(SyncLook);

    self->current = -1;

    objInstInit(self);

    return self;
}

_objinit_guaranteed bool SyncLook_init(_In_ SyncLook* self)
{
    // Autogen begins -----
    saInit(&self->states, object, 1);
    return true;
    // Autogen ends -------
}

bool SyncLook_cancel(_In_ SyncLook* self)
{
    int32 stage = SYNCSTAGE_Looking;
    return atomicCompareExchange(int32, strong, &self->stage, &stage, SYNCSTAGE_Cancelled, AcqRel, Acquire) ||
        stage == SYNCSTAGE_Cancelled;
}

void SyncLook_destroy(_In_ SyncLook* self)
{
    // Autogen begins -----
    strDestroy(&self->name);
    saDestroy(&self->states);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "backup/sync.auto.inc"
// clang-format on
// Autogen ends -------
