#include "feature/runtracker.h"
#include "ftl/blueprintmanager.h"
#include "ftl/powermanager.h"
#include "ftl/shipsystem.h"
#include "ftl/upgrades.h"
#include "hook/hook.h"
#include "inventory/upgrades.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_Upgrades_Close_pre(Upgrades* self)
{
    if (RunTracker_feature.enabled)
        upgradeLog(self);

    return 1;
}

// when the game is saved with the upgrade screen open
int subspace_Upgrades_ConfirmUpgrades_pre(Upgrades* self)
{
    if (RunTracker_feature.enabled)
        upgradeLog(self);

    return 1;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, Upgrades_Close, subspace_Upgrades_Close_pre, NULL) &&
        hookFunction(base, Upgrades_ConfirmUpgrades, subspace_Upgrades_ConfirmUpgrades_pre, NULL);
}

Patch patch_Upgrades_Confirm = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(Upgrades_Close),
                        &SYM(Upgrades_ConfirmUpgrades),
                        &SYM(Upgrades_bOpen_offset),
                        &SYM(Upgrades_vUpgradeBoxes_offset),
                        &SYM(Upgrades_reactorUpgrade_offset),
                        &SYM(UpgradeBox_system_offset),
                        &SYM(UpgradeBox_blueprint_offset),
                        &SYM(UpgradeBox_tempUpgrade_offset),
                        &SYM(ShipSystem_level_offset),
                        &SYM(SystemBlueprint_upgradeCosts_offset),
                        &SYM(PowerManager_GetPowerManager),
                        &SYM(PowerManager_maxPower_offset),
                        0 }
};
