#include "ftl/ftlbutton.h"

Symbol SYM(FTLButton_OnRender) = {
    SYMNAME("FTLButton::OnRender"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN9FTLButton8OnRenderEv" }, { 0 } }
};
FuncInfo FUNCINFO(FTLButton_OnRender) = { .rettype = RET_VOID, .args = { ARG_PTR } };
