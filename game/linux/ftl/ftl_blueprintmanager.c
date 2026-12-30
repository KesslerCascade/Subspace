#include "ftl/blueprintmanager.h"

Symbol SYM(ShipBlueprint_name_offset) = {
    SYMNAME("ShipBlueprint->name"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipBlueprint", .name = "name" }, { 0 } }
};

Symbol SYM(ShipBlueprint_blueprintName_offset) = {
    SYMNAME("ShipBlueprint->blueprintName"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ShipBlueprint",
                .name = "blueprintName" },
             { 0 } }
};

Symbol SYM(BlueprintManager_GetShipBlueprint) = {
    SYMNAME("BlueprintManager::GetShipBlueprint"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN16BlueprintManager16GetShipBlueprintERKSsi" },
             { 0 } }
};
FuncInfo FUNCINFO(BlueprintManager_GetShipBlueprint) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_PTR, ARG_INT }
};

Symbol SYM(WeaponBlueprint_missiles_offset) = {
    SYMNAME("WeaponBlueprint->missiles"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "WeaponBlueprint", .name = "missiles" }, { 0 } }
};

Symbol SYM(WeaponBlueprint_chargeLevels_offset) = {
    SYMNAME("WeaponBlueprint->chargeLevels"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "WeaponBlueprint",
                .name = "chargeLevels" },
             { 0 } }
};

Symbol SYM(BlueprintManager_GetUnusedCrewName) = {
    SYMNAME("BlueprintManager::GetUnusedCrewName"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN16BlueprintManager17GetUnusedCrewNameEPb" },
             { 0 } }
};
FuncInfo FUNCINFO(BlueprintManager_GetUnusedCrewName) = {
    .rettype = RET_PTR,
    .args    = { ARG_RET, ARG_PTR, ARG_PTR }
};
