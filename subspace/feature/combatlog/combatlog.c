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

extern void SubspaceFeature_applyDefaultSettings(_In_ SubspaceFeature* self);   // parent
#define parent_applyDefaultSettings() SubspaceFeature_applyDefaultSettings((SubspaceFeature*)(self))
void CombatLog_applyDefaultSettings(_In_ CombatLog* self)
{
    // feature registry isn't available yet, so grab this from settings
    bool tracking = ssdVal(bool, self->ss->settings, _S"feature/RunTracker/enabled", false);
    if (tracking && ssdVal(bool, self->ss->settings, _S"feature/RunTracker/available", false))
        return;

    // if the run tracker was turned off, this stays off when it's turned on again
    if (!tracking && self->enabled)
        ssdSet(self->ss->settings, _S"feature/CombatLog/enabled", true, stvar(bool, false));
    self->enabled = false;
    self->locked  = true;
}

// Autogen begins -----
// clang-format off
#include "feature/combatlog/combatlog.auto.inc"
// clang-format on
// Autogen ends -------
