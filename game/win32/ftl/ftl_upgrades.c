#include "ftl/achievementtracker.h"
#include "ftl/commandgui.h"
#include "ftl/powermanager.h"
#include "ftl/shipsystem.h"
#include "ftl/upgrades.h"
#include "ftl/worldmanager.h"
#include "hook/disasmtrace.h"

DisasmTrace Upgrades_Close_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "8Upgrades",
    .ops  = { { I_CMP,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM2 },   // if (!this->bOpen) return
                .outip  = DT_OUT_SYM1 },
             { DT_OP(JMP) },
             { DT_OP(SKIP), .imin = 80, .imax = 150 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x63616572 } } },   // 'reac' from 'reactor_upgrade'
              { DT_OP(SKIP), .imin = 4, .imax = 14 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(AchievementTracker_SetFlag) } },
             { DT_OP(SKIP), .imin = 4, .imax = 10 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_CAPTURE1 } },   // this->reactorButton.ship
              { I_CALL },                         // CALL ShipManager::GetAvailablePower
              { I_MOV,
                .argf   = { 0, ARG_MATCH },
                .argcap = { 0, DT_MATCH1 } },   // this->reactorButton.ship
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM3 } },        // this->reactorButton.tempUpgrade
              { I_MOV },                               // ship->iShipId
              { I_ADD },                               // available power + tempUpgrade
              { I_MOV },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL PowerManager::GetPowerManager
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_EAX } },
                .argout = { DT_OUT_SYM5 } },          // manager->currentPower.second = the sum
              { DT_OP(FINISH) } },
    .out  = { &SYM(Upgrades_Close),                   // DT_OUT_SYM1
              &SYM(Upgrades_bOpen_offset),            // DT_OUT_SYM2
              &SYM(Upgrades_reactorUpgrade_offset),   // DT_OUT_SYM3
              &SYM(PowerManager_GetPowerManager),     // DT_OUT_SYM4
              &SYM(PowerManager_maxPower_offset) }
};

Symbol SYM(Upgrades_Close) = {
    SYMNAME("Upgrades::Close"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_Close_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8Upgrades5CloseEv" },
             { 0 } }
};
FuncInfo FUNCINFO(Upgrades_Close) = { .nargs   = 1,
                                      .stdcall = true,
                                      .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                      .rettype = RET_VOID };

Symbol SYM(Upgrades_bOpen_offset) = {
    SYMNAME("Upgrades->bOpen"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_Close_trace }, { 0 } }
};

Symbol SYM(Upgrades_reactorUpgrade_offset) = {
    SYMNAME("Upgrades->reactorButton.tempUpgrade"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_Close_trace }, { 0 } }
};

// Finds CommandGui::ConfirmUpgrades, which only calls Upgrades::ConfirmUpgrades if the upgrade
// screen is open
DisasmTrace WorldManager_SaveGame_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(WorldManager_SaveGame),
    .ops  = { { DT_OP(SKIP), .imin = 10, .imax = 45 },
             { DT_OP(CALL) },   // CALL CommandGui::ConfirmUpgrades
              { I_CMP,
                .argf  = { ARG_REG, ARG_ADDR },
                .args  = { { REG_ECX }, { .addr = 0 } },
                .outip = DT_OUT_SYM1 },   // if (this->upgradeScreen.bOpen)
              { DT_OP(JMP) },
             { DT_OP(SKIP), .imin = 1, .imax = 5 },
             { I_ADD,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },        // &this->upgradeScreen
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL Upgrades::ConfirmUpgrades
              { DT_OP(FINISH) } },
    .out  = { &SYM(CommandGui_ConfirmUpgrades),        // DT_OUT_SYM1
              &SYM(CommandGui_upgradeScreen_offset),   // DT_OUT_SYM2
              &SYM(Upgrades_ConfirmUpgrades) }
};

Symbol SYM(CommandGui_ConfirmUpgrades) = {
    SYMNAME("CommandGui::ConfirmUpgrades"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_SaveGame_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui15ConfirmUpgradesEv" },
             { 0 } }
};

Symbol SYM(CommandGui_upgradeScreen_offset) = {
    SYMNAME("CommandGui->upgradeScreen"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_SaveGame_trace }, { 0 } }
};

Symbol SYM(Upgrades_ConfirmUpgrades) = {
    SYMNAME("Upgrades::ConfirmUpgrades"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_SaveGame_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8Upgrades15ConfirmUpgradesEv" },
             { 0 } }
};
FuncInfo FUNCINFO(Upgrades_ConfirmUpgrades) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

DisasmTrace Upgrades_MouseClick_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "8Upgrades",
    .ops  = { { DT_OP(SKIP), .imin = 10, .imax = 22 },
             { I_CALL },                                // CALL FocusWindow::MouseClick
              { I_MOV, .argout = { 0, DT_OUT_SYM1 } },   // this->vUpgradeBoxes, start
              { I_MOV },                                 // and finish
              { I_SUB },
             { DT_OP(SKIP), .imin = 3, .imax = 10 },
             // UpgradeBox::MouseClick
              { I_MOV, .argout = { 0, DT_OUT_SYM2 } },   // if (this->system)
              { I_TEST },
             { I_JZ },
             { I_MOV },   // this->currentButton
              { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // if (currentButton->bActive
              { I_JZ },
             { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // && currentButton->bHover)
              { I_JZ },
             { I_MOV, .argout = { 0, DT_OUT_SYM3 } },           // system->powerState.second
              { I_ADD, .argout = { 0, DT_OUT_SYM4 } },           // + this->tempUpgrade
              { I_CMP },                                         // < system->maxLevel
              { I_JGE },
             { DT_OP(SKIP), .imin = 1, .imax = 16 },
             { I_MOV, .argout = { 0, DT_OUT_SYM5 } },   // this->blueprint
              { I_MOV, .argout = { 0, DT_OUT_SYM6 } },   // blueprint->upgradeCosts, start
              { I_MOV },                                 // and finish
              { I_SUB },
             { I_SAR, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 2 } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(Upgrades_vUpgradeBoxes_offset),   // DT_OUT_SYM1
              &SYM(UpgradeBox_system_offset),        // DT_OUT_SYM2
              &SYM(ShipSystem_level_offset),         // DT_OUT_SYM3
              &SYM(UpgradeBox_tempUpgrade_offset),   // DT_OUT_SYM4
              &SYM(UpgradeBox_blueprint_offset),     // DT_OUT_SYM5
              &SYM(SystemBlueprint_upgradeCosts_offset) }
};

// alternate version for builds (1.6.8 to 1.6.12) that don't inline UpgradeBox::MouseClick
DisasmTrace Upgrades_MouseClick_trace_2 = {
    .c    = DTRACE_VTABLE,
    .cstr = "8Upgrades",
    .ops  = { { DT_OP(SKIP), .imin = 10, .imax = 22 },
             { I_CALL },                                // CALL FocusWindow::MouseClick
              { I_MOV, .argout = { 0, DT_OUT_SYM1 } },   // this->vUpgradeBoxes, start
              { I_MOV },                                 // and finish
              { I_SUB },
             { DT_OP(SKIP), .imin = 5, .imax = 16 },
             { DT_OP(CALL) },
             // UpgradeBox::MouseClick
              { I_MOV, .argout = { 0, DT_OUT_SYM2 } },   // if (this->system)
              { I_TEST },
             { I_JZ },
             { I_MOV },   // this->currentButton
              { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // if (currentButton->bActive
              { I_JZ },
             { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // && currentButton->bHover)
              { I_JZ },
             { I_MOV, .argout = { 0, DT_OUT_SYM3 } },           // system->powerState.second
              { I_ADD, .argout = { 0, DT_OUT_SYM4 } },           // + this->tempUpgrade
              { I_CMP },                                         // < system->maxLevel
              { I_JGE },
             { DT_OP(SKIP), .imin = 1, .imax = 16 },
             { I_MOV, .argout = { 0, DT_OUT_SYM5 } },   // this->blueprint
              { I_MOV, .argout = { 0, DT_OUT_SYM6 } },   // blueprint->upgradeCosts, start
              { I_MOV },                                 // and finish
              { I_SUB },
             { I_SAR, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 2 } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(Upgrades_vUpgradeBoxes_offset),   // DT_OUT_SYM1
              &SYM(UpgradeBox_system_offset),        // DT_OUT_SYM2
              &SYM(ShipSystem_level_offset),         // DT_OUT_SYM3
              &SYM(UpgradeBox_tempUpgrade_offset),   // DT_OUT_SYM4
              &SYM(UpgradeBox_blueprint_offset),     // DT_OUT_SYM5
              &SYM(SystemBlueprint_upgradeCosts_offset) }
};

Symbol SYM(Upgrades_vUpgradeBoxes_offset) = {
    SYMNAME("Upgrades->vUpgradeBoxes"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace_2 },
             { 0 } }
};

Symbol SYM(UpgradeBox_system_offset) = {
    SYMNAME("UpgradeBox->_sil__DO_NOT_USE_system"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace_2 },
             { 0 } }
};

Symbol SYM(ShipSystem_level_offset) = {
    SYMNAME("ShipSystem->powerState.second"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace_2 },
             { 0 } }
};

Symbol SYM(UpgradeBox_tempUpgrade_offset) = {
    SYMNAME("UpgradeBox->tempUpgrade"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace_2 },
             { 0 } }
};

Symbol SYM(UpgradeBox_blueprint_offset) = {
    SYMNAME("UpgradeBox->blueprint"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace_2 },
             { 0 } }
};

Symbol SYM(SystemBlueprint_upgradeCosts_offset) = {
    SYMNAME("SystemBlueprint->upgradeCosts"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_MouseClick_trace_2 },
             { 0 } }
};
