#include "feature/seededruns.h"
#include "ftl/misc.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int32_t subspace_random32(void)
{
    return seededRunActive() ? seededRunRandom() : random32();
}

void subspace_srandom32(uint32_t seed)
{
    if (seededRunActive())
        seededRunSetSeed(seed);
    else
        srandom32(seed);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return replaceFunction(base, random32, subspace_random32) &&
        replaceFunction(base, srandom32, subspace_srandom32);
}

Patch patch_Misc_random32 = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(random32), &SYM(srandom32), 0 }
};
