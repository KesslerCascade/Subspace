#include "combat/combat.h"
#include "control/runlog.h"
#include "feature/runtracker.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

static EventSource areasrc;

bool ShipManager_DamageArea_pre(ShipManager* self, Pointf location, Damage damage, bool forceHit)
{
    if (RunTracker_feature.enabled) {
        WorldManager* world            = CApp_world(theApp);
        CompleteShip* playerShip       = world ? WorldManager_playerShip(world) : NULL;
        ShipManager* playerShipManager = playerShip ? CompleteShip_shipManager(playerShip) : NULL;
        if (damage.iDamage > 0 && self == playerShipManager) {
            strref src = shotDamageSource();
            if (src)
                eventSourceSet(Damage, &areasrc, src);
            // Without the projectile, all there is to go by is the damage. This may not be accurate if
            // there are mods in place.
            else if (damage.selfId == -1 && damage.iDamage == 3 && damage.iShieldPiercing == 5 &&
                     damage.breachChance == 10 && damage.fireChance == 0)
                eventSourceSet(Damage, &areasrc, _S"ASB");
            else if (damage.iDamage == 1 && damage.iShieldPiercing == 0 && damage.fireChance == 2 &&
                     damage.breachChance == 1)
                eventSourceSet(Damage, &areasrc, _S"Asteroid");
            else if (damage.iShieldPiercing >= 5)
                eventSourceSet(Damage, &areasrc, _S"Missile");
            else
                eventSourceSet(Damage, &areasrc, _S"Projectile");   // something else
        }
    }

    shotDamagesArea(ShipManager_ship(self), location);
    damageBegin(ShipManager_ship(self));
    return 1;
}

bool ShipManager_DamageArea_post(bool ret, ShipManager* self, Pointf location, Damage damage,
                                 bool forceHit)
{
    shotDamaged(ret);
    damageEnd();
    eventSourceFinish(Damage, &areasrc);
    return ret;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        ShipManager_DamageArea,
                        ShipManager_DamageArea_pre,
                        ShipManager_DamageArea_post);
}

Patch patch_ShipManager_DamageArea = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipManager_DamageArea),
                        &SYM(CApp_world_offset),
                        &SYM(WorldManager_playerShip_offset),
                        &SYM(CompleteShip_shipManager_offset),
                        &SYM(ShipManager_ship_offset),
                        0 }
};
