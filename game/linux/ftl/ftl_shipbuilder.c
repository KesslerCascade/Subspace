#include "ftl/shipbuilder.h"

Symbol SYM(ShipBuilder_OnRender) = {
    SYMNAME("ShipBuilder::OnRender"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipBuilder8OnRenderEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipBuilder_OnRender) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ShipBuilder_currentShip_offset) = {
    SYMNAME("ShipBuilder->currentShip"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipBuilder", .name = "currentShip" }, { 0 } }
};

Symbol SYM(ShipBuilder_shipSelect_bOpen_offset) = {
    SYMNAME("ShipBuilder->shipSelect.bOpen"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ShipBuilder",
                .name = "shipSelect.bOpen" },
             { 0 } }
};
