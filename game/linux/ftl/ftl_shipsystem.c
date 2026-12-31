#include "ftl/shipsystem.h"

Symbol SYM(ShipSystem_GetExploded) = {
    SYMNAME("ShipSystem::GetExploded"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem11GetExplodedEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipSystem_GetExploded) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

INITWRAP(ShipSystem_GetLocked);
Symbol SYM(ShipSystem_GetLocked) = {
    SYMNAME("ShipSystem::GetLocked"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem9GetLockedEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipSystem_GetLocked) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

Symbol SYM(ShipSystem_iActiveManned_offset) = {
    SYMNAME("ShipSystem->iActiveManned"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipSystem", .name = "iActiveManned" }, { 0 } }
};

Symbol SYM(ShipSystem_iLockCount_offset) = {
    SYMNAME("ShipSystem->iLockCount"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipSystem", .name = "iLockCount" }, { 0 } }
};

Symbol SYM(ShipSystem_iSystemType_offset) = {
    SYMNAME("ShipSystem->iSystemType"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipSystem", .name = "iSystemType" }, { 0 } }
};

Symbol SYM(ShipSystem_healthState_offset) = {
    SYMNAME("ShipSystem->healthState"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipSystem", .name = "healthState" }, { 0 } }
};

Symbol SYM(ShipSystem_roomId_offset) = {
    SYMNAME("ShipSystem->roomId"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipSystem", .name = "roomId" }, { 0 } }
};

INITWRAP(ShipSystem_GetEffectivePower);
Symbol SYM(ShipSystem_GetEffectivePower) = {
    SYMNAME("ShipSystem::GetEffectivePower"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10ShipSystem17GetEffectivePowerEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipSystem_GetEffectivePower) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(Shields_power_offset) = {
    SYMNAME("Shields->shields.power"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Shields", .name = "shields.power" }, { 0 } }
};

Symbol SYM(CloakingSystem_bTurnedOn_offset) = {
    SYMNAME("CloakingSystem->bTurnedOn"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CloakingSystem", .name = "bTurnedOn" }, { 0 } }
};

Symbol SYM(BatterySystem_bTurnedOn_offset) = {
    SYMNAME("BatterySystem->bTurnedOn"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "BatterySystem", .name = "bTurnedOn" }, { 0 } }
};
