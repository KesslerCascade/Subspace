#include "feature/seededruns.h"
#include "ftl/starmap.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

void subspace_StarMap_AdvanceWorldLevel_post(StarMap* self)
{
    seededRunLeaveSector(self);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        StarMap_AdvanceWorldLevel,
                        NULL,
                        subspace_StarMap_AdvanceWorldLevel_post);
}

Patch patch_StarMap_AdvanceWorldLevel = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(StarMap_AdvanceWorldLevel), 0 }
};
