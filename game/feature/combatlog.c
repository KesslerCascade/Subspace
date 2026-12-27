#include "combat/combat.h"
#include "feature/feature.h"
#include "ftl/blueprintmanager.h"
#include "ftl/bossship.h"
#include "ftl/completeship.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "ftl/spacemanager.h"
#include "ftl/weaponsystem.h"
#include "ftl/worldmanager.h"
#include "patch/patchlist.h"

// ---- Patching ----------------

static bool combatLog_Enable(SubspaceFeature* feat, void* settings, bool enabled)
{
    if (!enabled) {
        // the hooks have nothing to do from now on
        combatFlush();
        combatLogging = false;
        combatReset();
    }
    return enabled;
}

Patch* CombatLog_patches[] = { &patch_GameOver_SetVictory,
                               &patch_Projectile_CollisionCheck,
                               &patch_Projectile_Initialize,
                               &patch_ProjectileFactory_Update,
                               &patch_Ship_DamageHull,
                               &patch_Ship_ProjectileStrike,
                               &patch_ShipManager_CheckCrystalAugment,
                               &patch_ShipManager_DamageArea,
                               &patch_ShipManager_DamageBeam,
                               &patch_ShipManager_DamageSystem,
                               &patch_ShipManager_JumpLeave,
                               &patch_ShipManager_SunDamage,
                               &patch_SpaceDrone_GetNextProjectile,
                               &patch_WorldManager_CheckForNewLocation,
                               &patch_WorldManager_CreateNewGame,
                               &patch_WorldManager_CreateShip,
                               &patch_WorldManager_LoadGame,
                               &patch_WorldManager_OnLoop,
                               0 };

SubspaceFeature CombatLog_feature = {
    .name            = _S"CombatLog",
    .enable          = combatLog_Enable,
    .requiredPatches = CombatLog_patches,
    .requiredSymbols = { &SYM(WorldManager_playerShip_offset),
                        &SYM(WorldManager_bossShip_offset),
                        &SYM(WorldManager_space_offset),
                        &SYM(CompleteShip_shipManager_offset),
                        &SYM(CompleteShip_enemyShip_offset),
                        &SYM(CompleteShip_DeadCrew),
                        &SYM(BossShip_currentStage_offset),
                        &SYM(ShipManager_ship_offset),
                        &SYM(ShipManager_myBlueprint_offset),
                        &SYM(ShipBlueprint_blueprintName_offset),
                        &SYM(ShipManager_bDestroyed_offset),
                        &SYM(ShipManager_bJumping_offset),
                        &SYM(ShipManager_hostile_offset),
                        &SYM(ShipManager_weaponSystem_offset),
                        &SYM(WeaponSystem_weapons_offset),
                        &SYM(Ship_hullIntegrity_offset),
                        &SYM(SpaceManager_sunLevel_offset),
                        &SYM(SpaceManager_pulsarLevel_offset),
                        &SYM(SpaceManager_bPDS_offset),
                        &SYM(SpaceManager_asteroidGenerator_bRunning_offset),
                        &SYM(SpaceManager_bNebula_offset),
                        &SYM(SpaceManager_bStorm_offset),
                        0 }
};
