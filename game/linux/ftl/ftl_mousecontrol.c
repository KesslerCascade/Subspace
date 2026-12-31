#include "ftl/mousecontrol.h"

Symbol SYM(MouseControl_OnRender) = {
    SYMNAME("MouseControl::OnRender"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12MouseControl8OnRenderEv" }, { 0 } }
};
FuncInfo FUNCINFO(MouseControl_OnRender) = { .rettype = RET_VOID, .args = { ARG_PTR } };
