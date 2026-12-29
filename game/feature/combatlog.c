#include <cx/log.h>
#include "combat/combat.h"
#include "feature/feature.h"
#include "ftl/blueprintmanager.h"
#include "ftl/bossship.h"
#include "ftl/completeship.h"
#include "ftl/crewmember.h"
#include "ftl/drone.h"
#include "ftl/dronesystem.h"
#include "ftl/hackingsystem.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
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

// What the scan needs for each part of the state. One that can't be found leaves only that part out.
static struct {
    int scan;
    strref name;
    Symbol* symbols[20];
} scans[] = {
    { SCAN_SHIELDS,
     _S"shields",
     { &SYM(Shields_power_offset) } },
    { SCAN_POWER,
     _S"power",
     { &SYM(ShipSystem_GetEffectivePower) } },
    { SCAN_CLOAK,
     _S"cloak",
     { &SYM(CloakingSystem_bTurnedOn_offset) } },
    { SCAN_BATTERY,
     _S"battery",
     { &SYM(BatterySystem_bTurnedOn_offset) } },
    { SCAN_HACKING,
     _S"hacking",
     { &SYM(HackingDrone_arrived_offset),
       &SYM(HackingSystem_bHacking_offset),
       &SYM(HackingSystem_currentSystem_offset),
       &SYM(HackingSystem_drone_offset) } },
    { SCAN_DRONES,
     _S"drones",
     { &SYM(Drone_bDead_offset),
       &SYM(Drone_blueprint_offset),
       &SYM(Drone_deployed_offset),
       &SYM(Drone_powered_offset),
       &SYM(DroneSystem_drones_offset),
       &SYM(ShipManager_droneSystem_offset) } },
    { SCAN_FIRES,
     _S"fires",
     { &SYM(FireSpreader_roomCount_offset),
       &SYM(ShipManager_fireSpreader_offset) } },
    { SCAN_BREACHES,
     _S"breaches",
     { &SYM(Repairable_fDamage_offset),
       &SYM(Repairable_pLoc_offset),
       &SYM(Ship_GetSelectedRoomId),
       &SYM(Ship_vOuterWalls_offset) } },
    { SCAN_CREW,
     _S"crew",
     { &SYM(CrewMember_CountForVictory),
       &SYM(CrewMember_vtable_CountForVictory_offset),
       &SYM(CrewMember_bDead_offset),
       &SYM(CrewMember_bFighting_offset),
       &SYM(CrewMember_bMindControlled_offset),
       &SYM(CrewMember_bSuffocating_offset),
       &SYM(CrewMember_clone_ready_offset),
       &SYM(CrewMember_crewNameLong_offset),
       &SYM(CrewMember_currentShipId_offset),
       &SYM(CrewMember_health_offset),
       &SYM(CrewMember_iOnFire_offset),
       &SYM(CrewMember_iRoomId_offset),
       &SYM(CrewMember_species_offset),
       &SYM(CrewMemberFactory_Factory),
       &SYM(CrewMemberFactory_crewMembers_offset) } },
};

static bool combatLog_Validate(SubspaceFeature* feat, PatchState* ps)
{
    combatScans = 0;
    for (int i = 0; i < sizeof(scans) / sizeof(scans[0]); i++) {
        bool found = true;
        for (Symbol** s = scans[i].symbols; *s; s++) found &= _symResolve(ps->base, *s);

        if (found)
            combatScans |= scans[i].scan;
        else
            logFmt(Warn, _S"Combat log: no ${string}", stvar(strref, scans[i].name));
    }
    return true;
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
                               &patch_ShipManager_DamageCrew,
                               &patch_ShipManager_DamageSystem,
                               &patch_ShipManager_GetDodgeFactor,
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
    .validate        = combatLog_Validate,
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
