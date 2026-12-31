#include "ftl/ship.h"

Symbol SYM(Ship_DamageHull) = {
    SYMNAME("Ship::DamageHull"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship10DamageHullEi" }, { 0 } }
};
FuncInfo FUNCINFO(Ship_DamageHull) = { .rettype = RET_INT, .args = { ARG_PTR, ARG_INT } };

Symbol SYM(Ship_hullIntegrity_offset) = {
    SYMNAME("Ship->hullIntegrity"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Ship", .name = "hullIntegrity" }, { 0 } }
};

Symbol SYM(Ship_ProjectileStrike) = {
    SYMNAME("Ship::ProjectileStrike"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship16ProjectileStrikeEif" }, { 0 } }
};
FuncInfo FUNCINFO(Ship_ProjectileStrike) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_FLOAT }
};

INITWRAP(Ship_GetSelectedRoomId);
Symbol SYM(Ship_GetSelectedRoomId) = {
    SYMNAME("Ship::GetSelectedRoomId"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship17GetSelectedRoomIdEiib" }, { 0 } }
};
FuncInfo FUNCINFO(Ship_GetSelectedRoomId) = {
    .rettype = RET_INT,
    .args    = { ARG_PTR, ARG_INT, ARG_INT, ARG_INT }
};

Symbol SYM(Ship_vOuterWalls_offset) = {
    SYMNAME("Ship->vOuterWalls"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Ship", .name = "vOuterWalls" }, { 0 } }
};

Symbol SYM(Repairable_fDamage_offset) = {
    SYMNAME("Repairable->fDamage"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Repairable", .name = "fDamage" }, { 0 } }
};

Symbol SYM(Repairable_pLoc_offset) = {
    SYMNAME("Repairable->pLoc"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Repairable", .name = "pLoc" }, { 0 } }
};
