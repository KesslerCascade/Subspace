#include "feature/seededruns.h"
#include "ftl/storebox.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_Store_CreateStoreBoxes_pre(Store* self, int type, Equipment* equip)
{
    seededRunBeginStoreSection(type);
    return 1;
}

void subspace_Store_CreateStoreBoxes_post(Store* self, int type, Equipment* equip)
{
    seededRunEndScope();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        Store_CreateStoreBoxes,
                        subspace_Store_CreateStoreBoxes_pre,
                        subspace_Store_CreateStoreBoxes_post);
}

Patch patch_Store_CreateStoreBoxes = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(Store_CreateStoreBoxes), 0 }
};
