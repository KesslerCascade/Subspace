#include "combat/combat.h"
#include "ftl/projectilefactory.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int ProjectileFactory_Update_pre(ProjectileFactory* self)
{
    shotFrom(SHOT_FROM_WEAPON, self);
    return 1;
}

void ProjectileFactory_Update_post(ProjectileFactory* self)
{
    shotFrom(SHOT_FROM_NONE, NULL);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, ProjectileFactory_Update, ProjectileFactory_Update_pre, ProjectileFactory_Update_post);
}

Patch patch_ProjectileFactory_Update = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ProjectileFactory_Update),
                        0 }
};
