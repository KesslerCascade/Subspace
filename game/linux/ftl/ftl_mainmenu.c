#include "ftl/mainmenu.h"

Symbol SYM(MainMenu_Open) = {
    SYMNAME("MainMenu::Open"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8MainMenu4OpenEv" }, { 0 } }
};
FuncInfo FUNCINFO(MainMenu_Open) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

INITWRAP(MainMenu_Close);
Symbol SYM(MainMenu_Close) = {
    SYMNAME("MainMenu::Close"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8MainMenu5CloseEv" }, { 0 } }
};
FuncInfo FUNCINFO(MainMenu_Close) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

Symbol SYM(MainMenu_OnRender) = {
    SYMNAME("MainMenu::OnRender"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8MainMenu8OnRenderEv" }, { 0 } }
};
