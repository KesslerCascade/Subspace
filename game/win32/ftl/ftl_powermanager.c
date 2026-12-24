#include "ftl/powermanager.h"
#include "ftl/upgrades.h"
#include "ftl/worldmanager.h"
#include "hook/disasmtrace.h"

INITWRAP(PowerManager_RestartAll);
Symbol SYM(PowerManager_RestartAll) = {
    SYMNAME("PowerManager::RestartAll"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_Restart_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN12PowerManager10RestartAllEv" },
             { 0 } }
};
FuncInfo FUNCINFO(PowerManager_RestartAll) = { .nargs = 0, .stdcall = true, .rettype = RET_VOID };

INITWRAP(PowerManager_GetPowerManager);
Symbol SYM(PowerManager_GetPowerManager) = {
    SYMNAME("PowerManager::GetPowerManager"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_Close_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12PowerManager15GetPowerManagerEi" },
             { 0 } }
};
FuncInfo FUNCINFO(PowerManager_GetPowerManager) = { .nargs   = 1,
                                                    .args    = { { 4, ARG_INT, 0, true } },
                                                    .rettype = RET_PTR };

Symbol SYM(PowerManager_maxPower_offset) = {
    SYMNAME("PowerManager->currentPower.second"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Upgrades_Close_trace }, { 0 } }
};
