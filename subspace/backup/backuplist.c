// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "backup/backuplist.h"
// clang-format on
// ==================== Auto-generated section ends ======================

_objfactory_guaranteed BackupState* BackupState_create()
{
    BackupState* self;
    self = objInstCreate(BackupState);

    self->unlocked     = -1;
    self->achievements = -1;

    objInstInit(self);
    return self;
}

void BackupState_destroy(_In_ BackupState* self)
{
    // Autogen begins -----
    strDestroy(&self->path);
    strDestroy(&self->id);
    strDestroy(&self->install);
    strDestroy(&self->computer);
    strDestroy(&self->content);
    objRelease(&self->parts);
    strDestroy(&self->savepath);
    strDestroy(&self->run);
    strDestroy(&self->shiptype);
    strDestroy(&self->shipname);
    // Autogen ends -------
}

_objfactory_guaranteed BackupRun* BackupRun_create()
{
    BackupRun* self;
    self = objInstCreate(BackupRun);

    objInstInit(self);
    return self;
}

void BackupRun_destroy(_In_ BackupRun* self)
{
    // Autogen begins -----
    strDestroy(&self->path);
    strDestroy(&self->uid);
    strDestroy(&self->shiptype);
    strDestroy(&self->shipname);
    // Autogen ends -------
}

_objfactory_guaranteed BackupList* BackupList_create()
{
    BackupList* self;
    self = objInstCreate(BackupList);

    self->current = backupstateCreate();

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool BackupList_init(_In_ BackupList* self)
{
    // Autogen begins -----
    saInit(&self->states, object, 1);
    saInit(&self->runs, object, 1);
    return true;
    // Autogen ends -------
}

void BackupList_destroy(_In_ BackupList* self)
{
    // Autogen begins -----
    objRelease(&self->current);
    saDestroy(&self->states);
    saDestroy(&self->runs);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "backup/backuplist.auto.inc"
// clang-format on
// Autogen ends -------
