#include "feature/numerichull.h"
#include "feature/timewarp.h"
#include "feature/weapontraining.h"
#include "ftl/shipmanager.h"
#include "ftl/shipstatus.h"
#include "hook/hook.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

// ---- Hooks ----------------

#ifndef WIN32
// RenderHealth is inlined in it
int subspace_ShipStatus_OnRender_pre(ShipStatus* self)
{
    if (NumericHull_feature.enabled) {
        ShipManager* sm = ShipStatus_ship(self);
        if (sm)
            numericHullBeforeRenderHealth(sm, true);
    }
    return 1;
}
#endif

void subspace_ShipStatus_OnRender_post(ShipStatus* self)
{
#ifndef WIN32
    if (NumericHull_feature.enabled)
        numericHullAfterRenderHealth(true);
#endif
    if (TimeWarp_feature.enabled)
        timeWarpRender();
    if (WeaponTraining_feature.enabled)
        weaponTrainingRender();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
#ifdef WIN32
    return hookFunction(base, ShipStatus_OnRender, NULL, subspace_ShipStatus_OnRender_post);
#else
    return hookFunction(base,
                        ShipStatus_OnRender,
                        subspace_ShipStatus_OnRender_pre,
                        subspace_ShipStatus_OnRender_post);
#endif
}

Patch patch_ShipStatus_OnRender = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipStatus_OnRender), 0 }
};
