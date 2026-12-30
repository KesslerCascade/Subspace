#include "feature/seededruns.h"
#include "ftl/storebox.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_Store_OnInit_pre(Store* self, ShipManager* ship, Equipment* equip, int sectorLevel)
{
    seededRunInitStore(self);
    return 1;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, Store_OnInit, subspace_Store_OnInit_pre, NULL);
}

Patch patch_Store_OnInit = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(Store_OnInit), 0 }
};
