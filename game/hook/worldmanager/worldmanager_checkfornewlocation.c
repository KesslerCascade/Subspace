#include "combat/combat.h"
#include "feature/feature.h"
#include "feature/runtracker.h"
#include "ftl/worldmanager.h"
#include "hook/hook.h"
#include "inventory/crew.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

static bool checking;

// ---- Hooks ----------------

// Called every frame of a run, paused or not, and if the ship has jumped it clears the old location
// and creates the new one
int subspace_WorldManager_CheckForNewLocation_pre(WorldManager* self, bool savingGame)
{
    if (RunTracker_feature.enabled)
        crewScan();

    checking = true;
    return 1;
}

bool subspace_WorldManager_CheckForNewLocation_post(bool ret, WorldManager* self, bool savingGame)
{
    checking = false;
    return ret;
}

// Crew left behind on the enemy ship are deleted here, and someone at the new location could be created
// at the same address. When a run restarts or FTL exits the location is cleared too, but nobody is
// left behind.
void subspace_WorldManager_ClearLocation_post(WorldManager* self)
{
    if (checking && RunTracker_feature.enabled)
        crewScan();

    combatClearLocation();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        WorldManager_CheckForNewLocation,
                        subspace_WorldManager_CheckForNewLocation_pre,
                        subspace_WorldManager_CheckForNewLocation_post) &&
        hookFunction(base,
                     WorldManager_ClearLocation,
                     NULL,
                     subspace_WorldManager_ClearLocation_post);
}

Patch patch_WorldManager_CheckForNewLocation = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(WorldManager_CheckForNewLocation),
                        &SYM(WorldManager_ClearLocation),
                        0 }
};
