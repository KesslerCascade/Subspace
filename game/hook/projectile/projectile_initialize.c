#include "combat/combat.h"
#include "ftl/projectile.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

void Projectile_Initialize_post(Projectile* self, WeaponBlueprint* blueprint)
{
    shotInit(self, blueprint);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, Projectile_Initialize, NULL, Projectile_Initialize_post);
}

Patch patch_Projectile_Initialize = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(Projectile_Initialize),
                        0 }
};
