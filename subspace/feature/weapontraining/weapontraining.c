// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/weapontraining/weapontraining.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cxui/keys.h>
#include "kbmgr/kbmgr.h"

_objfactory_guaranteed WeaponTraining* WeaponTraining_create(Subspace* ss)
{
    WeaponTraining* self;
    self = objInstCreate(WeaponTraining);

    self->ss = ss;
    strDup(&self->name, _S"WeaponTraining");

    kbmgrReg(ss->kbmgr, self, _S"weapontraining_toggle", CXUI_KEY_Quote);

    objInstInit(self);
    return self;
}

// Autogen begins -----
// clang-format off
#include "feature/weapontraining/weapontraining.auto.inc"
// clang-format on
// Autogen ends -------
