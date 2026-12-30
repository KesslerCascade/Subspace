#include "combat/combat.h"
#include "ftl/projectile.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int SpaceDrone_GetNextProjectile_pre(SpaceDrone* self)
{
    shotFrom(SHOT_FROM_DRONE, NULL);
    return 1;
}

Projectile* SpaceDrone_GetNextProjectile_post(Projectile* ret, SpaceDrone* self)
{
    shotFrom(SHOT_FROM_NONE, NULL);
    return ret;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, SpaceDrone_GetNextProjectile, SpaceDrone_GetNextProjectile_pre, SpaceDrone_GetNextProjectile_post);
}

Patch patch_SpaceDrone_GetNextProjectile = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(SpaceDrone_GetNextProjectile),
                        0 }
};
