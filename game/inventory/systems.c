#include "systems.h"
#include "control/runlog.h"
#include "ftl/capp.h"
#include "ftl/completeship.h"
#include "ftl/shipmanager.h"
#include "ftl/worldmanager.h"
#include "subspacegame.h"

// by system ID, as in ShipSystem::SystemIdToName but capitalized
static const char* systemNames[] = {
    "Shields", "Engines",    "Oxygen",   "Weapons",   "Drones",  "Medbay",   "Pilot", "Sensors",
    "Doors",   "Teleporter", "Cloaking", "Artillery", "Battery", "Clonebay", "Mind",  "Hacking"
};
#define NUM_SYSTEMS (sizeof(systemNames) / sizeof(systemNames[0]))

static bool systems[NUM_SYSTEMS];

const char* systemName(int id)
{
    return id >= 0 && id < NUM_SYSTEMS ? systemNames[id] : NULL;
}

void systemReset(void)
{
    memset(systems, 0, sizeof(systems));
}

void systemScan(void)
{
    if (gc.replacingShip)
        return;

    WorldManager* world      = CApp_world(theApp);
    CompleteShip* playerShip = world ? WorldManager_playerShip(world) : NULL;
    ShipManager* sm          = playerShip ? CompleteShip_shipManager(playerShip) : NULL;
    if (!sm)
        return;

    for (int i = 0; i < NUM_SYSTEMS; i++) {
        bool has = ShipManager_HasSystem(sm, i);
        if (has != systems[i] && !gc.loadingGame) {
            runLogSend(has ? &Log_SystemAdd : &Log_SystemRemove,
                       gc.curInvSource ? gc.curInvSource : _S"Other",
                       systemNames[i]);
        }
        systems[i] = has;
    }
}
