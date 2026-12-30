#include "ftl/completeship.h"

Symbol SYM(CompleteShip_shipManager_offset) = {
    SYMNAME("CompleteShip->shipManager"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CompleteShip", .name = "shipManager" }, { 0 } }
};

INITWRAP(CompleteShip_DeadCrew);
Symbol SYM(CompleteShip_DeadCrew) = {
    SYMNAME("CompleteShip::DeadCrew"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12CompleteShip8DeadCrewEv" }, { 0 } }
};
FuncInfo FUNCINFO(CompleteShip_DeadCrew) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

Symbol SYM(CompleteShip_enemyShip_offset) = {
    SYMNAME("CompleteShip->enemyOffset"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CompleteShip", .name = "enemyShip" }, { 0 } }
};
