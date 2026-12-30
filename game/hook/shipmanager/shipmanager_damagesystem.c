#include "combat/combat.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int ShipManager_DamageSystem_pre(ShipManager* self, int roomId, Damage damage)
{
    damageSystemBegin(self, roomId);
    return 1;
}

void ShipManager_DamageSystem_post(ShipManager* self, int roomId, Damage damage)
{
    damageSystemEnd();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, ShipManager_DamageSystem, ShipManager_DamageSystem_pre, ShipManager_DamageSystem_post);
}

Patch patch_ShipManager_DamageSystem = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipManager_DamageSystem),
                        &SYM(ShipManager_vSystemList_offset),
                        &SYM(ShipManager_ship_offset),
                        &SYM(ShipSystem_iSystemType_offset),
                        &SYM(ShipSystem_roomId_offset),
                        &SYM(ShipSystem_healthState_offset),
                        &SYM(ShipSystem_iLockCount_offset),
                        0 }
};
