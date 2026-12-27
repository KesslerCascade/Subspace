// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/combatlog/combatlog.h"
// clang-format on
// ==================== Auto-generated section ends ======================

_objfactory_guaranteed CombatLog* CombatLog_create(Subspace* ss)
{
    CombatLog* self;
    self = objInstCreate(CombatLog);

    self->ss = ss;
    strDup(&self->name, _S"CombatLog");

    objInstInit(self);
    return self;
}

// Autogen begins -----
// clang-format off
#include "feature/combatlog/combatlog.auto.inc"
// clang-format on
// Autogen ends -------
