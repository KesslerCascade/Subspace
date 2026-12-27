#include "feature/runtracker.h"
#include "ftl/powermanager.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "ftl/worldmanager.h"
#include "inventory/crew.h"
#include "inventory/inventory.h"
#include "inventory/resources.h"
#include "inventory/systems.h"
#include "inventory/upgrades.h"

#include "hook/hook.h"
#include "patch/patchlist.h"

static EventSource eventsrc_scrap;
static EventSource eventsrc_inv;
static EventSource eventsrc_resource;

// ---- Hooks ----------------

int subspace_WorldManager_ModifyResources_pre(WorldManager* self, LocationEvent* event)
{
    if (RunTracker_feature.enabled) {
        invScan();
        resourceScan();
        systemScan();
        crewScan();
        upgradeEventStart();
    }

    eventSourceSet(Scrap, &eventsrc_scrap, _S"Event");
    eventSourceSet(Inv, &eventsrc_inv, _S"Event");
    eventSourceSet(Resource, &eventsrc_resource, _S"Event");

    return 1;
}

LocationEvent* subspace_WorldManager_ModifyResources_post(LocationEvent* ret, WorldManager* self,
                                                          LocationEvent* event)
{
    if (RunTracker_feature.enabled) {
        invScan();
        resourceScan();
        systemScan();
        crewScan();
        upgradeEventFinish();
    }

    eventSourceFinish(Scrap, &eventsrc_scrap);
    eventSourceFinish(Inv, &eventsrc_inv);
    eventSourceFinish(Resource, &eventsrc_resource);

    return ret;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        WorldManager_ModifyResources,
                        subspace_WorldManager_ModifyResources_pre,
                        subspace_WorldManager_ModifyResources_post);
}

Patch patch_WorldManager_ModifyResources = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(WorldManager_ModifyResources),
                        &SYM(ShipManager_vSystemList_offset),
                        &SYM(ShipSystem_iSystemType_offset),
                        &SYM(ShipSystem_level_offset),
                        &SYM(PowerManager_GetPowerManager),
                        &SYM(PowerManager_maxPower_offset),
                        0 }
};
