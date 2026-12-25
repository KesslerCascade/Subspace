#include "feature/seededruns.h"
#include "ftl/starmap.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_StarMap_TurnIntoFleetLocation_pre(StarMap* self, Location* loc)
{
    seededRunBeginFleetBeacon(self, loc);
    return 1;
}

void subspace_StarMap_TurnIntoFleetLocation_post(StarMap* self, Location* loc)
{
    seededRunEndScope();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        StarMap_TurnIntoFleetLocation,
                        subspace_StarMap_TurnIntoFleetLocation_pre,
                        subspace_StarMap_TurnIntoFleetLocation_post);
}

Patch patch_StarMap_TurnIntoFleetLocation = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(StarMap_TurnIntoFleetLocation), 0 }
};
