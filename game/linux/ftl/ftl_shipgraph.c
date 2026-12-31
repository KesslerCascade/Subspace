#include "ftl/shipgraph.h"

INITWRAP(ShipGraph_Restart);
Symbol SYM(ShipGraph_Restart) = {
    SYMNAME("ShipGraph::Restart"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN9ShipGraph7RestartEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipGraph_Restart) = { .rettype = RET_VOID };
