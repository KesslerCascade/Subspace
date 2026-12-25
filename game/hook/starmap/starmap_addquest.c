#include "feature/seededruns.h"
#include "ftl/starmap.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_StarMap_AddQuest_pre(StarMap* self, basic_string* name, bool force)
{
    seededRunBeginQuest(name);
    return 1;
}

void subspace_StarMap_AddQuest_post(StarMap* self, basic_string* name, bool force)
{
    seededRunEndScope();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        StarMap_AddQuest,
                        subspace_StarMap_AddQuest_pre,
                        subspace_StarMap_AddQuest_post);
}

Patch patch_StarMap_AddQuest = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(StarMap_AddQuest), 0 }
};
