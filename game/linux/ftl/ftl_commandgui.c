#include "ftl/commandgui.h"

Symbol SYM(CommandGui_KeyDown) = {
    SYMNAME("CommandGui::KeyDown"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui7KeyDownEib" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_KeyDown) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_INT }
};

INITWRAP(CommandGui_SetPaused);
Symbol SYM(CommandGui_SetPaused) = {
    SYMNAME("CommandGui::SetPaused"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui9SetPausedEbb" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_SetPaused) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_INT }
};

Symbol SYM(CommandGui_RenderStatic) = {
    SYMNAME("CommandGui::RenderStatic"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui12RenderStaticEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_RenderStatic) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CommandGui_shipComplete_offset) = {
    SYMNAME("CommandGui->shipComplete"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CommandGui", .name = "shipComplete" }, { 0 } }
};

INITWRAP(CommandGui_IsPaused);
Symbol SYM(CommandGui_IsPaused) = {
    SYMNAME("CommandGui::IsPaused"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui8IsPausedEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_IsPaused) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

INITWRAP(CommandGui_IsGameOver);
Symbol SYM(CommandGui_IsGameOver) = {
    SYMNAME("CommandGui::IsGameOver"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui10IsGameOverEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_IsGameOver) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

INITWRAP(CommandGui_RunCommand);
Symbol SYM(CommandGui_RunCommand) = {
    SYMNAME("CommandGui::RunCommand"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui10RunCommandERKSs" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_RunCommand) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_PTR } };

INITWRAP(CommandGui_Restart);
Symbol SYM(CommandGui_Restart) = {
    SYMNAME("CommandGui::Restart"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui7RestartEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_Restart) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CommandGui_OnLoop) = {
    SYMNAME("CommandGui::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CommandGui_CreateNewStore) = {
    SYMNAME("CommandGui::CreateNewStore"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui14CreateNewStoreEi" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_CreateNewStore) = { .rettype = RET_PTR, .args = { ARG_PTR, ARG_INT } };

Symbol SYM(CommandGui_GetCommand) = {
    SYMNAME("CommandGui::GetCommand"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui10GetCommandEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_GetCommand) = { .rettype = RET_INT, .args = { ARG_PTR } };

INITWRAP(CommandGui_OnCleanup);
Symbol SYM(CommandGui_OnCleanup) = {
    SYMNAME("CommandGui::OnCleanup"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui9OnCleanupEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_OnCleanup) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CommandGui_RenderPause) = {
    SYMNAME("CommandGui::RenderPause"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10CommandGui11RenderPauseEv" }, { 0 } }
};
FuncInfo FUNCINFO(CommandGui_RenderPause) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CommandGui_equipScreen_offset) = {
    SYMNAME("CommandGui->equipScreen"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CommandGui", .name = "equipScreen" }, { 0 } }
};
