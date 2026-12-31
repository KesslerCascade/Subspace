#include "feature/runtracker.h"
#include "ftl/hackingsystem.h"
#include "hook/hook.h"
#include "inventory/resources.h"
#include "patch/patchlist.h"

EventSource hackingDroneSrc;

int subspace_HackingSystem_GetSpendDrone_post(int ret, HackingSystem* self)
{
    if (ret) {
        // only if we're using a hacking drone right now
        if (RunTracker_feature.enabled)
            resourceScan();

        eventSourceSet(Resource, &hackingDroneSrc, _S"Hacking");
    }

    return ret;
}

#ifndef WIN32
// GetSpendDrone is called from here, and ModifyDroneCount is inlined after it
void subspace_ShipManager_OnLoop_post(ShipManager* self)
{
    if (!hackingDroneSrc.set)
        return;

    if (RunTracker_feature.enabled)
        resourceScan();
    eventSourceFinish(Resource, &hackingDroneSrc);
}
#endif

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
#ifndef WIN32
    if (!hookFunction(base, ShipManager_OnLoop, NULL, subspace_ShipManager_OnLoop_post))
        return false;
#endif
    return hookFunction(base,
                        HackingSystem_GetSpendDrone,
                        NULL,
                        subspace_HackingSystem_GetSpendDrone_post);
}

Patch patch_HackingSystem_GetSpendDrone = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(HackingSystem_GetSpendDrone),
#ifndef WIN32
                        &SYM(ShipManager_OnLoop),
#endif
                        0 }
};
