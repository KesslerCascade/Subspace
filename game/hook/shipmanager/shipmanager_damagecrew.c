#include "combat/combat.h"
#include "ftl/shipmanager.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int ShipManager_DamageCrew_pre(ShipManager* self, CrewMember* crew, Damage damage)
{
    crewHitBegin(crew);
    return 1;
}

bool ShipManager_DamageCrew_post(bool ret, ShipManager* self, CrewMember* crew, Damage damage)
{
    crewHitEnd();
    return ret;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        ShipManager_DamageCrew,
                        ShipManager_DamageCrew_pre,
                        ShipManager_DamageCrew_post);
}

Patch patch_ShipManager_DamageCrew = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipManager_DamageCrew), 0 }
};
