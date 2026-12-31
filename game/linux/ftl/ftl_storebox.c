#include "ftl/storebox.h"
#include "ftl/weaponstorebox.h"

Symbol SYM(ItemStoreBox_Purchase) = {
    SYMNAME("ItemStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12ItemStoreBox8PurchaseEv" }, { 0 } }
};
FuncInfo FUNCINFO(ItemStoreBox_Purchase) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(AugmentStoreBox_Purchase) = {
    SYMNAME("AugmentStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN15AugmentStoreBox8PurchaseEv" }, { 0 } }
};
FuncInfo FUNCINFO(AugmentStoreBox_Purchase) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CrewStoreBox_Purchase) = {
    SYMNAME("CrewStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12CrewStoreBox8PurchaseEv" }, { 0 } }
};
FuncInfo FUNCINFO(CrewStoreBox_Purchase) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(DroneStoreBox_Purchase) = {
    SYMNAME("DroneStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN13DroneStoreBox8PurchaseEv" }, { 0 } }
};
FuncInfo FUNCINFO(DroneStoreBox_Purchase) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(RepairStoreBox_Purchase) = {
    SYMNAME("RepairStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14RepairStoreBox8PurchaseEv" }, { 0 } }
};
FuncInfo FUNCINFO(RepairStoreBox_Purchase) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(SystemStoreBox_Purchase) = {
    SYMNAME("SystemStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14SystemStoreBox8PurchaseEv" }, { 0 } }
};
FuncInfo FUNCINFO(SystemStoreBox_Purchase) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(WeaponStoreBox_Purchase) = {
    SYMNAME("WeaponStoreBox::Purchase"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14WeaponStoreBox8PurchaseEv" }, { 0 } }
};
FuncInfo FUNCINFO(WeaponStoreBox_Purchase) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(SystemStoreBox_Confirm) = {
    SYMNAME("SystemStoreBox::Confirm"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14SystemStoreBox7ConfirmEb" }, { 0 } }
};
FuncInfo FUNCINFO(SystemStoreBox_Confirm) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_INT } };

Symbol SYM(Store_CreateStoreBoxes) = {
    SYMNAME("Store::CreateStoreBoxes"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN5Store16CreateStoreBoxesEiP9Equipment" },
             { 0 } }
};
FuncInfo FUNCINFO(Store_CreateStoreBoxes) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_PTR }
};

Symbol SYM(Store_OnInit) = {
    SYMNAME("Store::OnInit"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN5Store6OnInitEP11ShipManagerP9Equipmenti" },
             { 0 } }
};
FuncInfo FUNCINFO(Store_OnInit) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR, ARG_PTR, ARG_INT }
};

Symbol SYM(Store_types_offset) = {
    SYMNAME("Store->types"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Store", .name = "types" }, { 0 } }
};
