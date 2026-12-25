#include "feature/seededruns.h"
#include "ftl/eventgenerator.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

void subspace_EventGenerator_Clear_post(EventGenerator* self)
{
    seededRunSortTexts(self);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, EventGenerator_Clear, NULL, subspace_EventGenerator_Clear_post);
}

Patch patch_EventGenerator_Clear = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(EventGenerator_Clear), 0 }
};
