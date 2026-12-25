// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/frameadv/frameadv.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cxui/keys.h>
#include "kbmgr/kbmgr.h"

_objfactory_guaranteed FrameAdv* FrameAdv_create(Subspace* ss)
{
    FrameAdv* self;
    self = objInstCreate(FrameAdv);

    self->ss = ss;
    strDup(&self->name, _S"FrameAdv");

    kbmgrReg(ss->kbmgr, self, _S"frameadv_advance", CXUI_KEY_Grave);

    objInstInit(self);
    return self;
}

// Autogen begins -----
// clang-format off
#include "feature/frameadv/frameadv.auto.inc"
// clang-format on
// Autogen ends -------
