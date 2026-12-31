#include "ftl/combatcontrol.h"

Symbol SYM(CombatControl_RenderTarget) = {
    SYMNAME("CombatControl::RenderTarget"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN13CombatControl12RenderTargetEv" }, { 0 } }
};
FuncInfo FUNCINFO(CombatControl_RenderTarget) = { .rettype = RET_VOID, .args = { ARG_PTR } };

INITWRAP(CombatControl_GetCurrentTarget);
Symbol SYM(CombatControl_GetCurrentTarget) = {
    SYMNAME("CombatControl::GetCurrentTarget"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN13CombatControl16GetCurrentTargetEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CombatControl_GetCurrentTarget) = { .rettype = RET_PTR, .args = { ARG_PTR } };
