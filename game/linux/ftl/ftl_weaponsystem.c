#include "ftl/weaponsystem.h"

Symbol SYM(WeaponSystem_weapons_offset) = {
    SYMNAME("WeaponSystem->weapons"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "WeaponSystem", .name = "weapons" }, { 0 } }
};

Symbol SYM(WeaponSystem_OnLoop) = {
    SYMNAME("WeaponSystem::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12WeaponSystem6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(WeaponSystem_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };
