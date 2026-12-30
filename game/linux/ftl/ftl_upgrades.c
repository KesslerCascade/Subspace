#include "ftl/commandgui.h"
#include "ftl/shipsystem.h"
#include "ftl/upgrades.h"

Symbol SYM(Upgrades_Close) = {
    SYMNAME("Upgrades::Close"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8Upgrades5CloseEv" }, { 0 } }
};
FuncInfo FUNCINFO(Upgrades_Close) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(Upgrades_bOpen_offset) = {
    SYMNAME("Upgrades->bOpen"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Upgrades", .name = "bOpen" }, { 0 } }
};

Symbol SYM(Upgrades_reactorUpgrade_offset) = {
    SYMNAME("Upgrades->reactorButton.tempUpgrade"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "Upgrades",
                .name = "reactorButton.tempUpgrade" },
             { 0 } }
};

Symbol SYM(CommandGui_upgradeScreen_offset) = {
    SYMNAME("CommandGui->upgradeScreen"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CommandGui", .name = "upgradeScreen" }, { 0 } }
};

Symbol SYM(Upgrades_ConfirmUpgrades) = {
    SYMNAME("Upgrades::ConfirmUpgrades"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8Upgrades15ConfirmUpgradesEv" }, { 0 } }
};
FuncInfo FUNCINFO(Upgrades_ConfirmUpgrades) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(Upgrades_vUpgradeBoxes_offset) = {
    SYMNAME("Upgrades->vUpgradeBoxes"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Upgrades", .name = "vUpgradeBoxes" }, { 0 } }
};

Symbol SYM(UpgradeBox_system_offset) = {
    SYMNAME("UpgradeBox->_sil__DO_NOT_USE_system"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "UpgradeBox",
                .name = "_sil__DO_NOT_USE_system" },
             { 0 } }
};

Symbol SYM(ShipSystem_level_offset) = {
    SYMNAME("ShipSystem->powerState.second"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ShipSystem",
                .name = "powerState.second" },
             { 0 } }
};

Symbol SYM(UpgradeBox_tempUpgrade_offset) = {
    SYMNAME("UpgradeBox->tempUpgrade"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "UpgradeBox", .name = "tempUpgrade" }, { 0 } }
};

Symbol SYM(UpgradeBox_blueprint_offset) = {
    SYMNAME("UpgradeBox->blueprint"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "UpgradeBox", .name = "blueprint" }, { 0 } }
};

Symbol SYM(SystemBlueprint_upgradeCosts_offset) = {
    SYMNAME("SystemBlueprint->upgradeCosts"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "SystemBlueprint",
                .name = "upgradeCosts" },
             { 0 } }
};
