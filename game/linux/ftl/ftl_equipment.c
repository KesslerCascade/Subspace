#include "ftl/blueprintmanager.h"
#include "ftl/equipment.h"

Symbol SYM(Equipment_overcapacityBox_offset) = {
    SYMNAME("Equipment->overcapacityBox"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Equipment", .name = "overcapacityBox" }, { 0 } }
};

Symbol SYM(Equipment_overAugBox_offset) = {
    SYMNAME("Equipment->overAugBox"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Equipment", .name = "overAugBox" }, { 0 } }
};

Symbol SYM(EquipmentBox_item_offset) = {
    SYMNAME("EquipmentBox->item"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "EquipmentBox", .name = "item" }, { 0 } }
};

Symbol SYM(Equipment_vEquipmentBoxes_offset) = {
    SYMNAME("Equipment->vEquipmentBoxes"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Equipment", .name = "vEquipmentBoxes" }, { 0 } }
};

Symbol SYM(Equipment_cargoId_offset) = {
    SYMNAME("Equipment->cargoId"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Equipment", .name = "cargoId" }, { 0 } }
};

Symbol SYM(Equipment_MouseUp) = {
    SYMNAME("Equipment::MouseUp"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN9Equipment7MouseUpEii" }, { 0 } }
};
FuncInfo FUNCINFO(Equipment_MouseUp) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_INT }
};

Symbol SYM(Blueprint_cost_offset) = {
    SYMNAME("Blueprint->desc.cost"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Blueprint", .name = "desc.cost" }, { 0 } }
};

Symbol SYM(BlueprintManager_Blueprints) = {
    SYMNAME("BlueprintManager::Blueprints"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN16BlueprintManager10BlueprintsE" }, { 0 } }
};

INITWRAP(BlueprintManager_GetAugmentBlueprint);
Symbol SYM(BlueprintManager_GetAugmentBlueprint) = {
    SYMNAME("BlueprintManager::GetAugmentBlueprint"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN16BlueprintManager19GetAugmentBlueprintESs" },
             { 0 } }
};
FuncInfo FUNCINFO(BlueprintManager_GetAugmentBlueprint) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_PTR }
};
