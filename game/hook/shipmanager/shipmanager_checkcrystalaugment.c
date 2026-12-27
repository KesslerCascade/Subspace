#include "combat/combat.h"
#include "ftl/shipmanager.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int ShipManager_CheckCrystalAugment_pre(ShipManager* self, Pointf location)
{
    shotFrom(SHOT_FROM_CRYSTAL, self);
    return 1;
}

void ShipManager_CheckCrystalAugment_post(ShipManager* self, Pointf location)
{
    shotFrom(SHOT_FROM_NONE, NULL);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        ShipManager_CheckCrystalAugment,
                        ShipManager_CheckCrystalAugment_pre,
                        ShipManager_CheckCrystalAugment_post);
}

Patch patch_ShipManager_CheckCrystalAugment = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipManager_CheckCrystalAugment), 0 }
};
