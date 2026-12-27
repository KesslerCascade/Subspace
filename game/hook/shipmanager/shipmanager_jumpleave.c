#include "combat/combat.h"
#include "control/runlog.h"
#include "feature/feature.h"
#include "feature/runtracker.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/completeship.h"
#include "ftl/shipmanager.h"
#include "ftl/worldmanager.h"
#include "hook/hook.h"
#include "inventory/resources.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

static EventSource jumpsrc;

static bool isPlayer(ShipManager* mgr)
{
    CompleteShip* player = WorldManager_playerShip(CApp_world(theApp));
    return player && CompleteShip_shipManager(player) == mgr;
}

// ---- Hooks ----------------

int ShipManager_JumpLeave_pre(ShipManager* self)
{
    if (!isPlayer(self)) {
        if (RunTracker_feature.enabled) {
            combatJump(false);
            runLogSend(&Log_Escape, ShipBlueprint_blueprintName(ShipManager_myBlueprint(self))->buf);
        }
        return 1;
    }

    if (RunTracker_feature.enabled) {
        combatJump(true);
        runLogSend(&Log_Jump);
        resourceScan();
    }

    eventSourceSet(Resource, &jumpsrc, _S"Jump");

    return 1;
}

void ShipManager_JumpLeave_post(ShipManager* self)
{
    if (!isPlayer(self))
        return;

    if (RunTracker_feature.enabled) {
        resourceScan();
    }

    eventSourceFinish(Resource, &jumpsrc);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        ShipManager_JumpLeave,
                        ShipManager_JumpLeave_pre,
                        ShipManager_JumpLeave_post);
}

Patch patch_ShipManager_JumpLeave = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipManager_JumpLeave),
                        &SYM(CApp_world_offset),
                        &SYM(WorldManager_playerShip_offset),
                        &SYM(CompleteShip_shipManager_offset),
                        &SYM(ShipManager_myBlueprint_offset),
                        &SYM(ShipBlueprint_blueprintName_offset),
                        0 }
};
