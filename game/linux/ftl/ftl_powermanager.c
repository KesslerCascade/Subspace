#include "ftl/powermanager.h"

INITWRAP(PowerManager_RestartAll);
Symbol SYM(PowerManager_RestartAll) = {
    SYMNAME("PowerManager::RestartAll"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12PowerManager10RestartAllEv" }, { 0 } }
};
FuncInfo FUNCINFO(PowerManager_RestartAll) = { .rettype = RET_VOID };

INITWRAP(PowerManager_GetPowerManager);
Symbol SYM(PowerManager_GetPowerManager) = {
    SYMNAME("PowerManager::GetPowerManager"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12PowerManager15GetPowerManagerEi" },
             { 0 } }
};
FuncInfo FUNCINFO(PowerManager_GetPowerManager) = { .rettype = RET_PTR, .args = { ARG_INT } };

Symbol SYM(PowerManager_maxPower_offset) = {
    SYMNAME("PowerManager->currentPower.second"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "PowerManager",
                .name = "currentPower.second" },
             { 0 } }
};
