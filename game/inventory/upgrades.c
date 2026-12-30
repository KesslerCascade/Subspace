#include "upgrades.h"
#include "control/runlog.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/commandgui.h"
#include "ftl/completeship.h"
#include "ftl/powermanager.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "ftl/upgrades.h"
#include "ftl/worldmanager.h"
#include "subspacegame.h"
#include "systems.h"

#define MAX_SYSTEMS 32

static int pendingScrap;

// before an event
static struct {
    ShipSystem* system;
    int level;
} eventSystems[MAX_SYSTEMS];
static int numEventSystems;
static int eventReactor;

void upgradeReset(void)
{
    pendingScrap = 0;
}

bool upgradeSpend(int scrap)
{
    CommandGui* gui = CApp_gui(theApp);
    if (!gui || !Upgrades_bOpen(CommandGui_upgradeScreen(gui)))
        return false;

    pendingScrap += scrap;
    return true;
}

static int upgradeCost(SystemBlueprint* bp, int from, int to)
{
    int ret       = 0;
    vector* costs = SystemBlueprint_upgradeCosts(bp);
    int ncosts    = (int)((int*)costs->finish - (int*)costs->start);

    for (int level = max(from, 1); level < to && level <= ncosts; level++) {
        ret += ((int*)costs->start)[level - 1];
    }
    return ret;
}

static void logUpgrade(const char* name, int from, int to, int cost)
{
    // FTL's own names are lower case
    char lname[64];
    strCopyOut((strref)name, 0, lname, sizeof(lname));
    if (lname[0] >= 'a' && lname[0] <= 'z')
        lname[0] -= 'a' - 'A';

    runLogSend(&Log_Upgrade, lname, from, to, cost);
}

void upgradeLog(Upgrades* up)
{
    if (!Upgrades_bOpen(up))
        return;

    vector* boxes = Upgrades_vUpgradeBoxes(up);
    for (UpgradeBox** box = (UpgradeBox**)boxes->start; box < (UpgradeBox**)boxes->finish; box++) {
        ShipSystem* sys     = UpgradeBox_system(*box);
        SystemBlueprint* bp = UpgradeBox_blueprint(*box);
        int upgrade         = UpgradeBox_tempUpgrade(*box);
        if (!sys || !bp || upgrade <= 0)
            continue;

        int from = ShipSystem_level(sys);
        int cost = upgradeCost(bp, from, from + upgrade);
        runLogSend(&Log_Scrap, _S"SystemUpgrade", -cost, -cost);
        logUpgrade(Blueprint_name(bp)->buf, from, from + upgrade, cost);
        pendingScrap += cost;
    }

    // the rest was spent on the reactor
    int upgrade      = Upgrades_reactorUpgrade(up);
    PowerManager* pm = upgrade > 0 ? PowerManager_GetPowerManager(0) : NULL;
    if (pendingScrap != 0)
        runLogSend(&Log_Scrap, pm ? _S"PowerUpgrade" : _S"Other", pendingScrap, pendingScrap);
    if (pm) {
        int from = PowerManager_maxPower(pm);
        logUpgrade("Reactor", from, from + upgrade, -pendingScrap);
    }

    pendingScrap = 0;
}

static vector* playerSystems(void)
{
    WorldManager* world      = CApp_world(theApp);
    CompleteShip* playerShip = world ? WorldManager_playerShip(world) : NULL;
    ShipManager* sm          = playerShip ? CompleteShip_shipManager(playerShip) : NULL;
    return sm ? ShipManager_vSystemList(sm) : NULL;
}

void upgradeEventStart(void)
{
    numEventSystems = 0;
    if (gc.loadingGame || gc.replacingShip)
        return;

    vector* systems  = playerSystems();
    PowerManager* pm = PowerManager_GetPowerManager(0);
    if (systems) {
        for (ShipSystem** sys = (ShipSystem**)systems->start;
             sys < (ShipSystem**)systems->finish && numEventSystems < MAX_SYSTEMS;
             sys++) {
            eventSystems[numEventSystems].system = *sys;
            eventSystems[numEventSystems].level  = ShipSystem_level(*sys);
            numEventSystems++;
        }
    }
    eventReactor = pm ? PowerManager_maxPower(pm) : 0;
}

void upgradeEventFinish(void)
{
    if (gc.loadingGame || gc.replacingShip)
        return;

    vector* systems = playerSystems();
    if (!systems)
        return;

    // A new system goes to the end of the list, and isn't an upgrade
    int count = (int)((ShipSystem**)systems->finish - (ShipSystem**)systems->start);
    for (int i = 0; i < min(count, numEventSystems); i++) {
        ShipSystem* sys  = ((ShipSystem**)systems->start)[i];
        const char* name = systemName(ShipSystem_iSystemType(sys));
        int from         = eventSystems[i].level;
        int to           = ShipSystem_level(sys);
        if (sys == eventSystems[i].system && name && to > from)
            logUpgrade(name, from, to, 0);
    }

    PowerManager* pm = PowerManager_GetPowerManager(0);
    int reactor      = pm ? PowerManager_maxPower(pm) : 0;
    if (reactor > eventReactor)
        logUpgrade("Reactor", eventReactor, reactor, 0);
}
