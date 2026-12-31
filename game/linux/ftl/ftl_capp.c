#include "ftl/capp.h"

Symbol SYM(CApp_OnExecute) = {
    SYMNAME("CApp::OnExecute"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp9OnExecuteEv" }, { 0 } }
};
FuncInfo FUNCINFO(CApp_OnExecute) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(CApp_world_offset) = {
    SYMNAME("CApp->world"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "world" }, { 0 } }
};

Symbol SYM(CApp_gui_offset) = {
    SYMNAME("CApp->gui"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "gui" }, { 0 } }
};

INITWRAP(CApp_OnLoop);
Symbol SYM(CApp_OnLoop) = {
    SYMNAME("CApp::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(CApp_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };

INITWRAP(CApp_OnRender);
Symbol SYM(CApp_OnRender) = {
    SYMNAME("CApp::OnRender"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp8OnRenderEv" }, { 0 } }
};
FuncInfo FUNCINFO(CApp_OnRender) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CApp_menu_offset) = {
    SYMNAME("CApp->menu"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "menu" }, { 0 } }
};

Symbol SYM(CApp_framebuffer_offset) = {
    SYMNAME("CApp->framebuffer"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "framebuffer" }, { 0 } }
};

Symbol SYM(CApp_useFrameBuffer_offset) = {
    SYMNAME("CApp->useFrameBuffer"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "useFrameBuffer" }, { 0 } }
};

Symbol SYM(CApp_screen_x_offset) = {
    SYMNAME("Capp->screen_x"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "screen_x" }, { 0 } }
};

Symbol SYM(CApp_screen_y_offset) = {
    SYMNAME("Capp->screen_y"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "screen_y" }, { 0 } }
};

Symbol SYM(CApp_x_bar_offset) = {
    SYMNAME("Capp->x_bar"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "x_bar" }, { 0 } }
};

Symbol SYM(CApp_y_bar_offset) = {
    SYMNAME("Capp->y_bar"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "y_bar" }, { 0 } }
};

Symbol SYM(CApp_modifier_x_offset) = {
    SYMNAME("Capp->modifier_x"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "modifier_x" }, { 0 } }
};

Symbol SYM(CApp_modifier_y_offset) = {
    SYMNAME("Capp->modifier_y"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CApp", .name = "modifier_y" }, { 0 } }
};

Symbol SYM(CApp_OnKeyDown) = {
    SYMNAME("CApp::OnKeyDown"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp9OnKeyDownEi" }, { 0 } }
};
FuncInfo FUNCINFO(CApp_OnKeyDown) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_INT } };
