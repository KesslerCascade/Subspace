#include "combat/combat.h"
#include "control/controlclient.h"
#include "feature/seededruns.h"
#include "feature/tweaks.h"
#include "feature/weapontraining.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/completeship.h"
#include "ftl/globals.h"
#include "ftl/scorekeeper.h"
#include "ftl/settings.h"
#include "ftl/shipmanager.h"
#include "ftl/starmap.h"
#include "ftl/worldmanager.h"
#include "inventory/crew.h"
#include "inventory/inventory.h"
#include "inventory/resources.h"
#include "inventory/systems.h"
#include "inventory/upgrades.h"
#include "proto.h"

#include "hook/hook.h"
#include "patch/patchlist.h"

#include <cx/fs.h>

// ---- Hooks ----------------

// When the saved game was written, 0 if not known
static int64 saveTime;

static int64 fileTime(basic_string* file)
{
    string path = 0;
    FSStat stat = { 0 };

    if (file)
        pathFromPlatform(&path, (strref)file->buf);
    if (!file || fsStat(path, &stat) != FS_File)
        stat.modified = 0;
    strDestroy(&path);
    return stat.modified;
}

int subspace_WorldManager_LoadGame_pre(WorldManager* self, basic_string* file)
{
    gc.loadingGame   = true;
    gc.replacingShip = true;
    saveTime         = fileTime(file);   // FTL deletes it

    if (Tweaks_feature.enabled && tweaksPreserveLoad())
        gs.ignoreFileDeletion = true;

    seededRunBeginLoad(file ? (strref)file->buf : NULL);

    return 1;
}

void subspace_WorldManager_LoadGame_post(WorldManager* self, basic_string* file)
{
    gc.replacingShip = false;
    seededRunEndLoad();

    if (Tweaks_feature.enabled && tweaksPreserveLoad())
        gs.ignoreFileDeletion = false;

    CompleteShip* playerShip = WorldManager_playerShip(self);
    StarMap* map             = WorldManager_starMap(self);
    ShipManager* smgr        = playerShip ? CompleteShip_shipManager(playerShip) : NULL;
    ShipBlueprint* sbp       = smgr ? ShipManager_myBlueprint(smgr) : NULL;
    basic_string* shipType   = sbp ? ShipBlueprint_blueprintName(sbp) : NULL;
    TextString* shipName     = sbp ? ShipBlueprint_name(sbp) : NULL;
    int seed                 = map ? StarMap_sectorMapSeed(map) : 0;
    StatTracker* stats       = ScoreKeeper_stats(SKeeper);

    if (shipType && shipName && seed) {
        ControlMsg* msg = controlMsgCreate(_S"LoadGame");
        cfieldSet(msg, _S"ship", strref, (strref)shipType->buf);
        cfieldSet(msg, _S"name", strref, (strref)shipName->data.buf);
        cfieldSet(msg, _S"seed", int32, seed);
        cfieldSet(msg, _S"difficulty", int32, g_Settings_difficulty);
        seededRunDescribe(msg);
        cfieldSet(msg, _S"beacons", int32, stats[1].current);
        cfieldSet(msg, _S"savetime", int64, saveTime);
        controlClientQueue(msg);

        msg = controlMsgCreate(_S"GameState");
        cfieldSet(msg, _S"state", int32, GAME_RUN);
        controlClientQueue(msg);
    }

    if (RunTracker_feature.enabled) {
        invReset();
        invScan();
        resourceReset();
        resourceScan();
        systemReset();
        systemScan();
        crewReset();
        crewScan();
        upgradeReset();
    }

    weaponTrainingReset();
    combatReset();

    gs.sendAllStats = true;
    gc.loadingGame  = false;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        WorldManager_LoadGame,
                        subspace_WorldManager_LoadGame_pre,
                        subspace_WorldManager_LoadGame_post);
}

Patch patch_WorldManager_LoadGame = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(WorldManager_LoadGame),
                        &SYM(WorldManager_playerShip_offset),
                        &SYM(WorldManager_starMap_offset),
                        &SYM(StarMap_sectorMapSeed_offset),
                        &SYM(CompleteShip_shipManager_offset),
                        &SYM(ShipManager_myBlueprint_offset),
                        &SYM(ShipBlueprint_blueprintName_offset),
                        &SYM(ShipBlueprint_name_offset),
                        &SYM(Settings_difficulty),
                        &SYM(Settings_GetDlcEnabled),
                        &SYM(ScoreKeeper_Keeper),
                        0 }
};
