#include "ftl/dronesystem.h"

Symbol SYM(DroneSystem_drones_offset) = {
    SYMNAME("DroneSystem->drones"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "DroneSystem", .name = "drones" }, { 0 } }
};

Symbol SYM(DroneSystem_PowerDrone) = {
    SYMNAME("DroneSystem::PowerDrone"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11DroneSystem10PowerDroneEP5Dronebb" },
             { 0 } }
};
FuncInfo FUNCINFO(DroneSystem_PowerDrone) = {
    .rettype = RET_BOOL,
    .args    = { ARG_PTR, ARG_PTR, ARG_INT, ARG_INT }
};
