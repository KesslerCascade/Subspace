#include "ftl/shipstatus.h"

Symbol SYM(ShipStatus_RenderHealth) = {
    SYMNAME("ShipStatus::RenderHealth"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipStatus12RenderHealthEb" }, { 0 } }
};
FuncInfo FUNCINFO(ShipStatus_RenderHealth) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_INT } };

Symbol SYM(ShipStatus_OnRender) = {
    SYMNAME("ShipStatus::OnRender"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipStatus8OnRenderEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipStatus_OnRender) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ShipStatus_ship_offset) = {
    SYMNAME("ShipStatus->ship"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipStatus", .name = "ship" }, { 0 } }
};
