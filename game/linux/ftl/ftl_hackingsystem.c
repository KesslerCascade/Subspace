#include "ftl/hackingsystem.h"

Symbol SYM(HackingSystem_GetSpendDrone) = {
    SYMNAME("HackingSystem::GetSpendDrone"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN13HackingSystem13GetSpendDroneEv" }, { 0 } }
};
FuncInfo FUNCINFO(HackingSystem_GetSpendDrone) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(HackingSystem_currentSystem_offset) = {
    SYMNAME("HackingSystem->currentSystem"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "HackingSystem",
                .name = "currentSystem" },
             { 0 } }
};

Symbol SYM(HackingSystem_bHacking_offset) = {
    SYMNAME("HackingSystem->bHacking"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "HackingSystem", .name = "bHacking" }, { 0 } }
};

Symbol SYM(HackingSystem_drone_offset) = {
    SYMNAME("HackingSystem->drone"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "HackingSystem", .name = "drone" }, { 0 } }
};

Symbol SYM(HackingDrone_arrived_offset) = {
    SYMNAME("HackingDrone->arrived"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "HackingDrone", .name = "arrived" }, { 0 } }
};
