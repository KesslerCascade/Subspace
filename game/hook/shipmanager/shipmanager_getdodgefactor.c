#include "combat/combat.h"
#include "ftl/shipmanager.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

// While a projectile is being checked, only ShipManager::GetDodged calls this, to roll. There are two
// copies of that in most versions, so this is hooked instead.
int ShipManager_GetDodgeFactor_pre(ShipManager* self)
{
    static bool asking;   // GetNetDodgeFactor calls this too

    if (shotCurrent() > 0 && !asking) {
        asking = true;
        shotRoll(self, ShipManager_GetNetDodgeFactor(self));
        asking = false;
    }
    return 1;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    shotSeesRolls = hookFunction(base, ShipManager_GetDodgeFactor, ShipManager_GetDodgeFactor_pre, NULL);
    return shotSeesRolls;
}

// Without it the combat log only lacks the chance to hit
Patch patch_ShipManager_GetDodgeFactor = {
    .relevant        = AlwaysOptional,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipManager_GetDodgeFactor),
                        &SYM(ShipManager_GetNetDodgeFactor),
                        &SYM(ShipManager_ship_offset),
                        0 }
};
