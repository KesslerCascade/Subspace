#include "control/controlclient.h"
#include "control/runlog.h"
#include "feature/seededruns.h"
#include "ftl/starmap.h"
#include "ftl/worldmanager.h"
#include "hook/hook.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

// ---- Hooks ----------------

int subspace_StarMap_GenerateMap_pre(StarMap* self, bool bTutorial, bool useOldSeed)
{
    seededRunBeginSector(self);
    return 1;
}

static void sectorGenerated(StarMap* self)
{
    Sector* cur = self ? StarMap_currentSector(self) : NULL;
    gs.gameTime = 0;
    seededRunEndSector(self);

    if (cur) {
        ControlMsg* msg = controlMsgCreate(_S"Sector");
        cfieldSet(msg, _S"num", int32, StarMap_worldLevel(self) + 1);
        cfieldSet(msg, _S"seed", int32, StarMap_currentSectorSeed(self));
        cfieldSet(msg, _S"type", strref, (strref)Sector_description_type(cur)->buf);
        cfieldSet(msg, _S"secret", bool, StarMap_bSecretSector(self));
        msg->priority = 1;   // make sure this gets sent after NewGame
        controlClientQueue(msg);

        if (!gc.loadingGame)
            runLogSend(&Log_Sector,
                       Sector_description_type(cur)->buf,
                       StarMap_currentSectorSeed(self));
    }
}

Location*
subspace_StarMap_GenerateMap_post(Location* ret, StarMap* self, bool bTutorial, bool useOldSeed)
{
    sectorGenerated(self);
    return ret;
}

#ifndef WIN32
// When a game is loaded, GenerateMap is inlined in StarMap::LoadGame. The first function that it calls
// is DeleteMap, once its random numbers have the saved seed, and GenerateEvents finishes the map.
int subspace_StarMap_DeleteMap_pre(StarMap* self)
{
    if (gc.loadingGame)
        seededRunLoadSector();
    return 1;
}

void subspace_StarMap_GenerateEvents_post(StarMap* self, bool bTutorial)
{
    if (gc.loadingGame)
        sectorGenerated(self);
}
#endif

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
#ifndef WIN32
    if (!hookFunction(base, StarMap_DeleteMap, subspace_StarMap_DeleteMap_pre, NULL) ||
        !hookFunction(base, StarMap_GenerateEvents, NULL, subspace_StarMap_GenerateEvents_post))
        return false;
#endif
    return hookFunction(base,
                        StarMap_GenerateMap,
                        subspace_StarMap_GenerateMap_pre,
                        subspace_StarMap_GenerateMap_post);
}

Patch patch_StarMap_GenerateMap = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(StarMap_GenerateMap),
#ifndef WIN32
                        &SYM(StarMap_DeleteMap),
                        &SYM(StarMap_GenerateEvents),
#endif
                        &SYM(WorldManager_starMap_offset),
                        &SYM(StarMap_currentSector_offset),
                        &SYM(StarMap_currentSectorSeed_offset),
                        &SYM(StarMap_bSecretSector_offset),
                        &SYM(StarMap_worldLevel_offset),
                        &SYM(Sector_description_type_offset),
                        0 }
};
