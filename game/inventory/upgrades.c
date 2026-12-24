#include "upgrades.h"
#include "control/runlog.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/commandgui.h"
#include "ftl/powermanager.h"
#include "ftl/shipsystem.h"
#include "ftl/upgrades.h"
#include "subspacegame.h"

static int pendingScrap;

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
        runLogSend(&Log_Upgrade, Blueprint_name(bp)->buf, from, from + upgrade, cost);
        pendingScrap += cost;
    }

    // the rest was spent on the reactor
    int upgrade      = Upgrades_reactorUpgrade(up);
    PowerManager* pm = upgrade > 0 ? PowerManager_GetPowerManager(0) : NULL;
    if (pendingScrap != 0)
        runLogSend(&Log_Scrap, pm ? _S"PowerUpgrade" : _S"Other", pendingScrap, pendingScrap);
    if (pm) {
        int from = PowerManager_maxPower(pm);
        runLogSend(&Log_Upgrade, _S"reactor", from, from + upgrade, -pendingScrap);
    }

    pendingScrap = 0;
}
