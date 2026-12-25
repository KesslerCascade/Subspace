#include "feature/seededruns.h"
#include "ftl/starmap.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_StarMap_GenerateSectorMap_pre(StarMap* self)
{
    seededRunSectorMap(self);
    return 1;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        StarMap_GenerateSectorMap,
                        subspace_StarMap_GenerateSectorMap_pre,
                        NULL);
}

Patch patch_StarMap_GenerateSectorMap = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(StarMap_GenerateSectorMap), 0 }
};
