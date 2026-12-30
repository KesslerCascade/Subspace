#include "ftl/achievementtracker.h"
#include "ftl/capp.h"
#include "ftl/cevent.h"
#include "ftl/cfps.h"
#include "ftl/commandgui.h"
#include "ftl/filehelper.h"
#include "ftl/globals.h"
#include "ftl/graphics/csurface.h"
#include "ftl/mainmenu.h"
#include "ftl/misc.h"
#include "ftl/mousecontrol.h"
#include "ftl/resourcecontrol.h"
#include "ftl/scorekeeper.h"
#include "ftl/startup.h"
#include "ftl/textlibrary.h"
#include "ftl/tutorialmanager.h"
#include "ftl/waypoints.h"
#include "ftl/worldmanager.h"
#include "hook/disasmtrace.h"

INITWRAP(CApp_OnExecute);
Symbol SYM(CApp_OnExecute) = {
    SYMNAME("CApp::OnExecute"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &sil_main_CApp_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp9OnExecuteEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CApp_OnExecute) = { .nargs   = 1,
                                      .stdcall = true,
                                      .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                      .rettype = RET_INT };

DisasmTrace CApp_OnExecute_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnExecute),
    .ops  = { { DT_OP(SKIP), .imin = 12, .imax = 22 },
             { I_SUB, .argf = { ARG_REG }, .args = { { REG_ESP } } },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL CApp::OnInit
              { I_TEST, .argf = { ARG_REG, ARG_REG }, .args = { { REG_AL }, { REG_AL } } },
             { DT_OP(SKIP), .imin = 12, .imax = 22 },
             { I_MOV,
                .argf   = { ARG_MATCH },
                .args   = { { REG_ECX, .idx = REG_UNDEF } },
                .argout = { 0, DT_OUT_SYM2 } },
             { I_MOV,
                .argf = { ARG_MATCH, ARG_ADDR },
                .args = { { REG_ESP, .idx = REG_UNDEF, .disp = 4 }, { .addr = 0x3f800000 } } },
             { I_MOV,
                .argf = { ARG_MATCH, ARG_ADDR },
                .args = { { REG_ESP, .idx = REG_UNDEF, .disp = 0 }, { .addr = 0x0 } } },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL ResourceControl::RenderLoadingBar
              { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_OnInit),
             &SYM(ResourceControl_GlobalResources),
             &SYM(ResourceControl_RenderLoadingBar) }
};

INITWRAP(CApp_OnInit);
Symbol SYM(CApp_OnInit) = {
    SYMNAME("CApp::OnInit"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp6OnInitEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CApp_OnInit) = { .nargs   = 1,
                                   .stdcall = true,
                                   .args    = { { 4, ARG_PTR, REG_ECX, false } } };

// The "Generating world..." section of CApp::OnExecute has a LOT of references to find
DisasmTrace CApp_OnExecute_worldgen_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Generating world...\n",
    .ops  = { { I_MOV },
             { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL ftl_log
              { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL operator new
              { I_MOV,                                 // after calling new, the register that the
                .argf   = { ARG_IGNORE, ARG_REG },     // WorldManager instance is copied from
                .args   = { { 0 }, { REG_EAX } },      // to varies between game versions,
                .argcap = { DT_CAPTURE1 } },           // so capture it to check later.
              { I_MOV,   // The result from ::new always goes into EAX because it's
                .argf = { ARG_REG, ARG_REG },   // the return value, and must always be moved
                .args = { { REG_ECX },          //  into ECX prior to world manager constructor,
                          { REG_EAX } } },      //  as it uses thiscall convention.
              { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL WorldManager::WorldManager()
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_IGNORE, ARG_MATCH },
                .argcap = { DT_CAPTURE2, DT_MATCH1 },
                .argout = { DT_OUT_SYM4 } },   // Capture the WorldManager offset in
                                               // CApp
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_IGNORE, ARG_MATCH },
                .argstr = { 0, "Loading achievements...\n" } },
             { DT_OP(SKIP), .imin = 7, .imax = 75 },   // steam version does a bunch more in
                                                        // between, so do some debug builds
              { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH2 } },          // Match 1 is the WorldManager pointer
              { I_CALL, .argout = { DT_OUT_SYM5 } },   // CALL WorldManager::OnInit
              { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH2 } },        // Match 1 is the WorldManager pointer
              { I_CALL },                            // CALL WorldManager::CreateCommandGui
              { I_MOV,                               // MOV [*+off], EAX
                .argf   = { ARG_IGNORE, ARG_REG },   // this is the offset of capp->gui
                .args   = { { 0 }, { REG_EAX } },
                .argout = { DT_OUT_SYM6 } },
             { DT_OP(SKIP), .imin = 3, .imax = 7 },
             { I_MOV, .argf = { ARG_IGNORE, ARG_MATCH }, .argstr = { 0, "Running Game!\n" } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ftl_log),               // DT_OUT_SYM1
              &SYM(operator_new),          // DT_OUT_SYM2
              &SYM(WorldManager_ctor),     // DT_OUT_SYM3
              &SYM(CApp_world_offset),     // DT_OUT_SYM4
              &SYM(WorldManager_OnInit),   // DT_OUT_SYM5
              &SYM(CApp_gui_offset) }
};

DisasmTrace CApp_OnExecute_rungame_trace_1 = {
    .c    = DTRACE_STRREFS,
    .cstr = "Running Game!\n",
    .ops  = { { I_MOV },
             { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL },   // CALL ftl_log
              { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ESP } },
                .argout = { 0, DT_OUT_SYM1 } },   // CEvent callback
              { DT_OP(SKIP), .imin = 4, .imax = 13 },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argsym = &SYM(operator_delete) },   // cross-reference with operator delete
              { DT_OP(SKIP), .imin = 2, .imax = 6 },
             { I_CALL,
                .argf = { ARG_REG },
                .args = { { REG_EAX } } },             // CALL CApp:OnLanguageChangeEv (virtual)
              { DT_OP(SKIP), .imin = 0, .imax = 1 },   // Steam version calls the store wrapper here
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { 0, DT_OUT_SYM2 } },
             { I_CALL, .argout = { DT_OUT_SYM3 } },
             { I_CMP },
             { I_FSTP },
             { DT_OP(LABEL), .val = 1 },   // save this address so we can trace both paths
              { DT_OP(JMP) },               // follow the JE
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // call to CApp::OnLoop
              { I_CMP },
             { I_JZ },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM5 } },   // call to CApp::OnRender
              { DT_OP(GOTO), .val = 1 },               // go back to before the JMP
              { I_JZ },
             { I_CMP, .argf = { ARG_MATCH }, .argsym = &SYM(opt_framelimit) },
             { DT_OP(SKIP), .imin = 2, .imax = 7 },
             { I_CALL },                              // CALL input_update
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM6 } },   // CALL CApp::GenInputEvents
              { DT_OP(FINISH) } },
    .out  = { &SYM(CEvent_callback),                   // DT_OUT_SYM1
              &SYM(CFPS_FPSControl),                   // DT_OUT_SYM2
              &SYM(CFPS_GetTime),                      // DT_OUT_SYM3
              &SYM(CApp_OnLoop),                       // DT_OUT_SYM4
              &SYM(CApp_OnRender),                     // DT_OUT_SYM5
              &SYM(CApp_GenInputEvents) }
};

// variant with the branches in a different order on some builds
DisasmTrace CApp_OnExecute_rungame_trace_2 = {
    .c    = DTRACE_STRREFS,
    .cstr = "Running Game!\n",
    .ops  = { { I_MOV },
             { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL },   // CALL ftl_log
              { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ESP } },
                .argout = { 0, DT_OUT_SYM1 } },   // CEvent callback
              { DT_OP(SKIP), .imin = 3, .imax = 8 },
             { I_TEST, .argf = { ARG_REG, ARG_REG }, .args = { { REG_AL }, { REG_AL } } },
             { I_JZ },
             { I_CALL },                              // CALL input_update
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL CApp::GenInputEvents

              { DT_OP(SKIP), .imin = 8, .imax = 16 },
             { I_JZ, DT_OP(JMP) },   // follow JZ
              { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0xf } } },
             { DT_OP(SKIP), .imin = 10, .imax = 30 },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argsym = &SYM(operator_delete) },   // cross-reference with operator delete
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_JZ },
             { DT_OP(SKIP), .imin = 0, .imax = 1 },   // Steam version calls the store wrapper here
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { 0, DT_OUT_SYM3 } },
             { I_CALL, .argout = { DT_OUT_SYM4 } },
             { I_CMP },
             { I_FSTP },
             { DT_OP(LABEL), .val = 1 },   // save this address so we can trace both paths
              { DT_OP(JMP) },               // follow the JE
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM5 } },   // call to CApp::OnLoop
              { I_CMP },
             { I_JZ },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM6 } },   // call to CApp::OnRender
              { DT_OP(FINISH) } },
    .out  = { &SYM(CEvent_callback),                   // DT_OUT_SYM1
              &SYM(CApp_GenInputEvents),               // DT_OUT_SYM2
              &SYM(CFPS_FPSControl),                   // DT_OUT_SYM3
              &SYM(CFPS_GetTime),                      // DT_OUT_SYM4
              &SYM(CApp_OnLoop),                       // DT_OUT_SYM5
              &SYM(CApp_OnRender) }
};

DisasmTrace CApp_OnExecute_audio_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Starting audio library...\n",
    .ops  = { { DT_OP(SKIP), .imin = 12, .imax = 18 },
             { I_JZ },
             { I_MOV, .argf = { ARG_REG }, .args = { REG_ESP } },
             { DT_OP(SKIP), .imin = 0, .imax = 1 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(operator_delete) }
};

DisasmTrace CApp_OnExecute_audio_filehelper_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Starting audio library...\n",
    .ops  = { { DT_OP(SKIP), .imin = 5, .imax = 15 },
             { I_MOV, .argf = { ARG_MATCH }, .args = { { REG_ESP, .idx = REG_UNDEF } } },
             { DT_OP(CALL) },
             { I_LEA, .outip = { DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 18, .imax = 35 },
             { I_MOV,
                .argf = { ARG_ADDR, ARG_ADDR },
                .args = { { .addr = 0 }, { .addr = 0x72657375 } } },   // "user"
              { DT_OP(SKIP), .imin = 18, .imax = 100 },
             { I_MOV, .argf = { ARG_MATCH }, .args = { { REG_ESP, .idx = REG_UNDEF } } },
             { DT_OP(CALL) },
             { I_LEA, .outip = { DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 10, .imax = 32 },
             { I_CALL },
             { DT_OP(SKIP), .imin = 5, .imax = 15 },
             { I_MOV,
                .argf = { ARG_ADDR, ARG_ADDR },
                .args = { { .addr = 8 }, { .addr = 0x72657375 } } },   // "user"
              { DT_OP(FINISH) } },
    .out  = { &SYM(FileHelper_getSaveFile), &SYM(FileHelper_getUserFolder) }
};

Symbol SYM(CApp_world_offset) = {
    SYMNAME("CApp->world"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_worldgen_trace }, { 0 } }
};

Symbol SYM(CApp_gui_offset) = {
    SYMNAME("CApp->gui"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_worldgen_trace }, { 0 } }
};

INITWRAP(CApp_OnLoop);
Symbol SYM(CApp_OnLoop) = {
    SYMNAME("CApp::OnLoop"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_rungame_trace_1 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_rungame_trace_2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp6OnLoopEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CApp_OnLoop) = { .nargs   = 1,
                                   .stdcall = true,
                                   .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                   .rettype = RET_VOID };

Symbol SYM(CApp_vtable_OnKeyDown_offset) = {
    SYMNAME("CApp->OnKeyDown"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CEvent_OnEvent_InputEvent_trace }, { 0 } }
};

Symbol(SYM(CApp_OnKeyDown)) = {
    SYMNAME("CApp::OnKeyDown"),
    .find = { { .type   = SYMBOL_FIND_VIRTUAL,
                .cls    = "4CApp",
                .offset = &SYM(CApp_vtable_OnKeyDown_offset) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp9OnKeyDownEi" },
             { 0 } }
};
FuncInfo FUNCINFO(CApp_OnKeyDown) = {
    .nargs   = 2,
    .stdcall = true, // thiscall is essentially stdcall with ECX
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true } }
};

Symbol(SYM(CApp_GenInputEvents)) = {
    SYMNAME("CApp::GenInputEvents"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_rungame_trace_1 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_rungame_trace_2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp14GenInputEventsEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CApp_GenInputEvents) = { .nargs   = 1,
                                           .stdcall = true,
                                           .args    = { { 4, ARG_PTR, REG_ECX, false } } };

INITWRAP(CApp_OnRender);
Symbol SYM(CApp_OnRender) = {
    SYMNAME("CApp::OnRender"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_rungame_trace_1 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnExecute_rungame_trace_2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp8OnRenderEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CApp_OnRender) = { .nargs   = 1,
                                     .stdcall = true,
                                     .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                     .rettype = RET_VOID };

Symbol SYM(CApp_UpdateWindowSettings) = {
    SYMNAME("CApp::UpdateWindowSettings"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CApp20UpdateWindowSettingsEv" },
             { 0 } }
};
FuncInfo FUNCINFO(CApp_UpdateWindowSettings) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};

DisasmTrace CApp_OnKeyDown_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnKeyDown),
    .ops  = { { DT_OP(SKIP), .imin = 25, .imax = 45 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x63726f66 } } },   // forc
              { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x75615f65 } } },   // e_au
              { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x69666f74 } } },   // tofi
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_CALL, .argcap = { DT_CAPTURE1 } },           // CALL Settings::GetHotkey
              { DT_OP(SKIP), .imin = 8, .imax = 50 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x73756170 } } },   // paus
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argcap = { DT_MATCH1 } },   // CALL Settings::GetHotkey
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_CMP, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { DT_OP(JMP) },                          // follow the JE
              { I_CMP },
             { DT_OP(SKIP), .imin = 0, .imax = 3 },   // might have a MOV in between
              { DT_OP(JMP) },                          // follow the JE
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL CommandGui::SpaceBar
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_JMP, DT_OP(JMP) },                   // follow the JMP
              { I_MOVZX },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ESP } } },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ESP } } },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL CommandGui::KeyDown
              { DT_OP(FINISH) } },
    .out  = { &SYM(CommandGui_SpaceBar), &SYM(CommandGui_KeyDown) }
};

DisasmTrace CApp_GenInputEvents_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_GenInputEvents),
    .ops  = { { DT_OP(SKIP), .imin = 20, .imax = 25 },
             { I_CMP },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_EAX } }, .argcap = { 0, DT_CAPTURE1 } },
             { DT_OP(SKIP), .imin = 0, .imax = 10 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_EAX } },
                .argcap = { 0, DT_MATCH1 } },
             { DT_OP(SKIP),
                .imin = 3,
                .imax = 10,
                .flow = DT_FLOW_JMP_BOTH },   // JE/JNE branch order differences
              { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .disp = 8 } } },
             { I_MOV, .argf = { ARG_ADDR }, .args = { { .disp = 4 } } },
             { I_MOV, .argf = { ARG_ADDR }, .args = { { .disp = -9 } } },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ESP } } },
             { I_CALL, .argout = { DT_OUT_SYM1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(CommandGui_SetPaused) }
};

DisasmTrace CApp_OnRender_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnRender),
    // TODO: Make this better and more comprehensive
    .ops  = { { DT_OP(SKIP), .imin = 13, .imax = 25 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },
             { I_CMP,
                .argf   = { ARG_PTRSIZE, ARG_ADDR },
                .args   = { { .ptrsize = 1 }, { .addr = 0 } },
                .argout = { DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 25, .imax = 40 },
             { I_CMP },
             { I_JZ },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CMP },
             { DT_OP(LABEL), .val = 1 },   // save location to come back here later
              { DT_OP(JMP) },               // follow JE
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM3 } },
             { DT_OP(GOTO), .val = 1 },   // Go back to the JE
              { I_JZ },
             { I_LEA },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL MainMenu::OnRender
              { DT_OP(SKIP), .imin = 4, .imax = 17 },
             { I_CALL },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM5 } },   // CALL MouseControl::OnRender
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL },                              // CALL CFPS::OnRender
              { I_CMP },
             { I_JNZ, DT_OP(JMP) },
             { DT_OP(SKIP), .imin = 30, .imax = 40 },
             { I_JZ },
             { I_MOV,
                .argcap = { DT_CAPTURE1 },
                .argout = { 0, DT_OUT_SYM6 } },   // this->framebuffer
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x44340000 } } },   // 720.0f
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 0x44a00000 } } },   // 1280.0f
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL, .argout = { DT_OUT_SYM7 } },                 // CALL GL_BlitFrameBuffer
              { I_CALL },                                            // CALL GL_EnableBlend
              { DT_OP(SKIP), .imin = 0, .imax = 1, .flow = DT_FLOW_JMP_UNCOND },
             { I_CALL, .argout = { DT_OUT_SYM8 } },                 // CALL CSurface::FinishFrame
              { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_UpdateWindowSettings),                       // DT_OUT_SYM1
              &SYM(CApp_useFrameBuffer_offset),                      // DT_OUT_SYM2
              &SYM(CommandGui_RenderStatic),                         // DT_OUT_SYM3
              &SYM(MainMenu_OnRender),                               // DT_OUT_SYM4
              &SYM(MouseControl_OnRender),                           // DT_OUT_SYM5
              &SYM(CApp_framebuffer_offset),                         // DT_OUT_SYM6
              &SYM(CSurface_GL_BlitFrameBuffer),                     // DT_OUT_SYM7
              &SYM(CSurface_FinishFrame) }
};

// 1.6.22 copies CApp::UpdateWindowSettings into CApp::OnRender, and what it computes comes from
// UpdateRenderParams, which fills in a structure
DisasmTrace CApp_OnRender_params_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnRender),
    .ops  = { { DT_OP(SKIP), .imin = 4, .imax = 14 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this
              { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_CALL },                       // CALL graphics_display_width
              { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { 0 }, { REG_EAX } },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM1 } },   // this->screen_x
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL },                       // CALL graphics_display_height
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { 0 }, { REG_EAX } },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM2 } },   // this->screen_y
              { DT_OP(SKIP), .imin = 8, .imax = 20 },
             { I_MOV,
                .argf   = { ARG_REG },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM3 } },   // this->useFrameBuffer
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { DT_OP(LABEL), .val = 1 },
             { I_CALL },   // CALL UpdateRenderParams
              { DT_OP(SKIP), .imin = 0, .imax = 14 },
             { I_CMP,      // if (this->useFrameBuffer), the same member
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { 0 }, { .addr = 0 } },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM3 } },
             { DT_OP(GOTO), .val = 1 },
             { I_CALL },
             // the integers are copied in the order they have in the structure, among the two scales
              { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_MOV,
                .argf   = { ARG_REG },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM4 } },   // this->modifier_x
              { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_REG },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM5 } },   // this->modifier_y
              { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_REG },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM6 } },   // this->x_bar
              { DT_OP(SKIP), .imin = 1, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_REG },
                .argcap = { DT_MATCH1 },
                .argout = { DT_OUT_SYM7 } },   // this->y_bar
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_JZ },
             { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_screen_x_offset),         // DT_OUT_SYM1
              &SYM(CApp_screen_y_offset),         // DT_OUT_SYM2
              &SYM(CApp_useFrameBuffer_offset),   // DT_OUT_SYM3
              &SYM(CApp_modifier_x_offset),       // DT_OUT_SYM4
              &SYM(CApp_modifier_y_offset),       // DT_OUT_SYM5
              &SYM(CApp_x_bar_offset),            // DT_OUT_SYM6
              &SYM(CApp_y_bar_offset) }
};

// 1.6.22 asks for the size of the framebuffer instead of having it as constants
DisasmTrace CApp_OnRender_v2_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnRender),
    .ops  = { { DT_OP(SKIP), .imin = 4, .imax = 14 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this
              { DT_OP(SKIP), .imin = 60, .imax = 110 },
             { I_CMP, .argf = { ARG_REG }, .argcap = { DT_MATCH1 } },
             { I_JZ },
             { I_CMP, .argf = { ARG_REG }, .argcap = { DT_MATCH1 } },   // if (this->langChooser.bOpen)
              { I_JNZ },
             { I_CMP, .argf = { ARG_REG }, .argcap = { DT_MATCH1 } },   // if (this->menu.bOpen)
              { DT_OP(LABEL), .val = 1 },
             { I_JZ, DT_OP(JMP) },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 } },         // this->gui
              { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL CommandGui::RenderStatic
              { DT_OP(GOTO), .val = 1 },
             { I_JZ },
             { I_LEA,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 } },         // &this->menu
              { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL MainMenu::OnRender
              { DT_OP(SKIP), .imin = 4, .imax = 17 },
             { I_CALL },                              // CALL CSurface::GL_SetScissor
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL MouseControl::OnRender
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL },                              // CALL CFPS::OnRender
              { I_CMP,
                .argf   = { ARG_ADDR },
                .argsym = { &SYM(CApp_useFrameBuffer_offset) } },
             { I_JNZ, DT_OP(JMP) },
             { I_CALL },                                         // CALL FrameBufferW
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL },                                         // CALL FrameBufferH
              { DT_OP(SKIP), .imin = 20, .imax = 45 },
             { I_IDIV },                                         // this->screen_x % FrameBufferW()
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_JZ },
             { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM4 } },                  // this->framebuffer
              { DT_OP(SKIP), .imin = 3, .imax = 12 },
             { I_CALL, .argout = { DT_OUT_SYM5 } },              // CALL CSurface::GL_BlitFrameBuffer
              { I_CALL },                                         // CALL CSurface::GL_EnableBlend
              { DT_OP(SKIP), .imin = 0, .imax = 1, .flow = DT_FLOW_JMP_UNCOND },
             { I_CALL, .argout = { DT_OUT_SYM6 } },              // CALL CSurface::FinishFrame
              { DT_OP(FINISH) } },
    .out  = { &SYM(CommandGui_RenderStatic),      // DT_OUT_SYM1
              &SYM(MainMenu_OnRender),            // DT_OUT_SYM2
              &SYM(MouseControl_OnRender),        // DT_OUT_SYM3
              &SYM(CApp_framebuffer_offset),      // DT_OUT_SYM4
              &SYM(CSurface_GL_BlitFrameBuffer),  // DT_OUT_SYM5
              &SYM(CSurface_FinishFrame) }
};

// Trace for version of the code with 2-argument TextLibrary::GetText
DisasmTrace CApp_OnInit_v1_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnInit),
    .ops  = { { DT_OP(SKIP), .imin = 30, .imax = 50 },
             { I_MOV, .argf = { 0, ARG_MATCH }, .argstr = { 0, "vsync" } },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL },   // CALL graphics_set_display_attr
              { I_LEA },
             { I_LEA },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ESP } },
                .argout = { DT_OUT_SYM2, DT_OUT_SYM1 } },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_CALL, .argout = { DT_OUT_SYM3 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(Globals_Library),
             &SYM(Globals_Library_currentLanguage),   // gets assigned a 0 just so it's resolved
              &SYM(TextLibrary_GetText_2arg) }
};

// Trace for version of the code with 3-argument TextLibrary::GetText
DisasmTrace CApp_OnInit_v2_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnInit),
    .ops  = { { DT_OP(SKIP), .imin = 30, .imax = 40 },
             { I_MOV, .argf = { 0, ARG_MATCH }, .argstr = { 0, "vsync" } },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL },   // CALL graphics_set_display_attr
              { I_LEA },
             { I_LEA },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ESP } },
                .argout = { 0, DT_OUT_SYM2 } },   // current language (arg3, out of order)
              { I_MOV, .argf = { ARG_REG }, .args = { { REG_ESP } }, .argout = { 0, DT_OUT_SYM1 } },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_CALL, .argout = { DT_OUT_SYM3 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(Globals_Library),
             &SYM(Globals_Library_currentLanguage),
             &SYM(TextLibrary_GetText_3arg) }
};

// Trace for the 3-argument TextLibrary::GetText that doesn't depend on the order of the instructions
// around the arguments, for versions such as 1.6.22 that build the string's address earlier
DisasmTrace CApp_OnInit_v3_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnInit),
    .ops  = { { DT_OP(SKIP), .imin = 30, .imax = 50 },
             { I_MOV, .argf = { 0, ARG_MATCH }, .argstr = { 0, "vsync" } },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL },   // CALL graphics_set_display_attr
              { DT_OP(SKIP), .imin = 1, .imax = 3 },
             { I_MOV,      // MOV [ESP+8], &Library.currentLanguage
                .argf   = { ARG_MATCH },
                .args   = { { REG_ESP, .idx = REG_UNDEF, .disp = 8 } },
                .argout = { 0, DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,      // MOV [ESP], &Globals::Library
                .argf   = { ARG_MATCH },
                .args   = { { REG_ESP, .idx = REG_UNDEF, .disp = 0 } },
                .argout = { 0, DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0x646e6977 } } },   // "wind"
              { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0x745f776f } } },   // "ow_t"
              { I_MOV, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0x656c7469 } } },   // "itle"
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL TextLibrary::GetText
              { DT_OP(FINISH) } },
    .out  = { &SYM(Globals_Library),
             &SYM(Globals_Library_currentLanguage),
             &SYM(TextLibrary_GetText_3arg) }
};

DisasmTrace CApp_OnLoop_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_OnLoop),
    .ops  = { { DT_OP(SKIP), .imin = 8, .imax = 16 },
             { I_MOV, .argf = { 0, ARG_MATCH }, .argsym = { 0, &SYM(CFPS_FPSControl) } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL CFPS::OnLoop
              { I_CALL },                              // CALL CEvent::GetShiftState
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_CAPTURE2 } },        // MOV ECX, MouseControl::Mouse
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL MouseControl::Reset
              { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH2 } },          // MOV ECX, MouseControl::Mouse
              { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL MouseControl::OnLoop
              { DT_OP(SKIP), .imin = 2, .imax = 10 },
             { I_CMP },
             { DT_OP(JMP) },   // follow the JNE
              // where the sound code is behind an interface, it gets the object and looks up the
              // virtual function first
              { DT_OP(SKIP), .imin = 0, .imax = 8 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_CAPTURE3 },
                .argsym = { 0, &SYM(CApp_gui_offset) } },   // this->gui
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL,
                .argcap = { DT_CAPTURE1 },
                .argout = { DT_OUT_SYM4 } },   // CALL CommandGui::IsPaused
              { DT_OP(SKIP), .imin = 3, .imax = 6 },
             { I_CALL },                      // CALL SoundControl::OnLoop
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX }, { REG_UNDEF } },
                .argout = { 0, DT_OUT_SYM5 } },   // MOV ECX, AchievementTracker::Tracker
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL, .argout = { DT_OUT_SYM6 } },   // CALL AchievementTracker::OnLoop
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { DT_OP(LABEL), .val = 1 },              // we want to trace both outcomes
              { I_CMP,                                 // (this->menu).bOpen
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },
             { DT_OP(SKIP), .imin = 0, .imax = 2, .flow = DT_FLOW_JMP_BOTH },   // branch reordering
              { I_LEA, .outip = DT_OUT_SYM7 },   // menu handler waypoint
              { DT_OP(GOTO), .val = 1 },         // back to branch point
              { DT_OP(SKIP),
                .imin = 2,
                .imax = 7,
                .flow = DT_FLOW_JMP_BOTH },   // JE/JNE branch ordering in different versions
              { I_CALL,
                .argf   = { ARG_MATCH },
                .argcap = { DT_MATCH1 } },             // CALL CommandGui::IsPaused
              { DT_OP(SKIP), .imin = 1, .imax = 5 },
             { I_CALL, .argout = { DT_OUT_SYM8 } },   // CALL WorldManager::OnLoop
              { DT_OP(SKIP), .imin = 1, .imax = 8 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH3 } },          // verify CommandGui object
              { I_CALL, .argout = { DT_OUT_SYM9 } },   // CALL CommandGui::OnLoop
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH3 } },           // verify CommandGui object
              { I_CALL, .argout = { DT_OUT_SYM10 } },   // CALL CommandGui::GetCommand
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CMP },
             { I_JA },
             { I_JMP, .outip = { DT_OUT_SYM11 } },    // switch() waypoint
              { DT_OP(FINISH) } },
    .out  = { &SYM(CFPS_OnLoop),                       // DT_OUT_SYM1
              &SYM(MouseControl_Reset),                // DT_OUT_SYM2
              &SYM(MouseControl_OnLoop),               // DT_OUT_SYM3
              &SYM(CommandGui_IsPaused),               // DT_OUT_SYM4
              &SYM(AchievementTracker_Tracker),        // DT_OUT_SYM5
              &SYM(AchievementTracker_OnLoop),         // DT_OUT_SYM6
              &SYM(wp_CApp_OnLoop_MenuMenu_handler),   // DT_OUT_SYM7
              &SYM(WorldManager_OnLoop),               // DT_OUT_SYM8
              &SYM(CommandGui_OnLoop),                 // DT_OUT_SYM9
              &SYM(CommandGui_GetCommand),             // DT_OUT_SYM10
              &SYM(wp_CApp_OnLoop_GetCommand_switch) }
};

// switch() branches

DisasmTrace CApp_OnLoop_trace_s0 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(wp_CApp_OnLoop_GetCommand_switch),
    .ops  = { { DT_OP(JMPTBL), .val = 0 },   // switch(), case 0
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ScoreKeeper_Save) } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(TutorialManager_Tutorial) } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL TutorialManager::Stop
              { DT_OP(SKIP), .imin = 0, .imax = 1 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(CApp_world_offset) } },
             { DT_OP(SKIP), .imin = 0, .imax = 1 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL WorldManager::Restart
              { I_CALL, .argout = DT_OUT_SYM3 },       // CALL FileHelper::deleteAllSaveFiles
              { DT_OP(SKIP), .imin = 0, .imax = 4, .flow = DT_FLOW_JMP_ALL },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(CApp_gui_offset) } },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CommandGui_IsGameOver
              { DT_OP(SKIP), .imin = 2, .imax = 7 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(CApp_gui_offset) } },
             { I_CALL, .argout = { DT_OUT_SYM5 } },   // CommandGui_Restart
              { DT_OP(FINISH) } },
    .out  = { &SYM(TutorialManager_Stop),              // DY_OUT_SYM1
              &SYM(WorldManager_Restart),              // DT_OUT_SYM2
              &SYM(FileHelper_deleteAllSaveFiles),     // DT_OUT_SYM3
              &SYM(CommandGui_IsGameOver),             // DT_OUT_SYM4
              &SYM(CommandGui_Restart) }
};

DisasmTrace CApp_OnLoop_trace_s1 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(wp_CApp_OnLoop_GetCommand_switch),
    .ops  = { { DT_OP(JMPTBL), .val = 1 },   // switch(), case 1
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(TutorialManager_Tutorial) } },
             { I_CALL },                              // CALL TutorialManager::Start
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL MainMenu::GetTutorialShip
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ESP }, { REG_EAX } } },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL WorldManager::StartGame
              { DT_OP(FINISH) } },
    .out  = { &SYM(MainMenu_GetTutorialShip),          // DT_OUT_SYM1
              &SYM(WorldManager_StartGame) }
};

DisasmTrace CApp_OnLoop_trace_s5 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(wp_CApp_OnLoop_GetCommand_switch),
    .ops  = { { DT_OP(JMPTBL), .val = 5 },   // switch(), case 5
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argsym = { &SYM(CommandGui_IsGameOver) } },   // CALL CommandGui_IsGameOver
              { DT_OP(SKIP), .imin = 8, .imax = 18 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(CApp_gui_offset) } },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL CommandGui::OnCleanup
              { DT_OP(SKIP), .imin = 0, .imax = 10 },
             { I_LEA },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL MainMenu::Open
              { I_JMP },

             { DT_OP(FINISH) } },
    .out  = { &SYM(CommandGui_OnCleanup),   // DT_OUT_SYM1
              &SYM(MainMenu_Open) }
};

/*
UNUSED: In some versions this points to a wrapper around SaveGame that checks IsGameOver first,
        but in others that wrapper gets inlined. See WorldManager_PrepareAutoSave_trace instead.
DisasmTrace CApp_OnLoop_trace_s8 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(wp_CApp_OnLoop_GetCommand_switch),
    .ops  = { { DT_OP(JMPTBL), .val = 8 },   // switch(), case 8
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argsym = { &SYM(TutorialManager_Running) } },   // CALL TutorialManager_Running
              { DT_OP(SKIP), .imin = 0, .imax = 6, .flow = DT_FLOW_JMP_ALL },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argsym = { &SYM(CommandGui_IsGameOver) } },   // CALL CommandGui_IsGameOver
              { DT_OP(SKIP), .imin = 2, .imax = 5 },
             { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX } },
                .argsym = { 0, &SYM(CApp_world_offset) } },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL WorldManager::SaveGame
              { I_JMP },

             { DT_OP(FINISH) } },
    .out  = { &SYM(WorldManager_SaveGame) }
};
*/

DisasmTrace CApp_OnLoop_menu_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(wp_CApp_OnLoop_MenuMenu_handler),
    .ops  = { { I_LEA, .argcap = { DT_CAPTURE1 }, .argout = { 0, DT_OUT_SYM1 } },   // this->menu
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL MainMenu::OnLoop
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL,
                .argout = { DT_OUT_SYM3 },
                .argcap = { DT_CAPTURE2 } },   // CALL MainMenu::Choice
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .disp = -1 } } },
             { DT_OP(SKIP), .imin = 0, .imax = 4, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // CALL MainMenu::Choice
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .disp = 2 } } },
             { DT_OP(SKIP), .imin = 0, .imax = 4, .flow = DT_FLOW_JMP_BOTH },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .disp = 9 } } },
             { DT_OP(SKIP), .imin = 4, .imax = 10, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(FileHelper_getSaveFile) } },
             { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL FileHelper::fileExists
              { DT_OP(SKIP), .imin = 5, .imax = 14 },
             { I_TEST, .argf = { ARG_REG, ARG_REG }, .args = { { REG_AL }, { REG_AL } } },
             { DT_OP(SKIP), .imin = 1, .imax = 6, .flow = DT_FLOW_JMP_BOTH },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(FileHelper_getSaveFile) } },
             { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_CALL, .argout = { DT_OUT_SYM5 } },   // CALL WorldManager::LoadGame
              { DT_OP(SKIP), .imin = 1, .imax = 8, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 } },
             { I_CALL, .argout = { DT_OUT_SYM6 } },   // CALL MainMenu::Close
              { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_menu_offset),                  // DT_OUT_SYM1
              &SYM(MainMenu_OnLoop),                   // DT_OUT_SYM2
              &SYM(MainMenu_Choice),                   // DT_OUT_SYM3
              &SYM(FileHelper_fileExists),             // DT_OUT_SYM4
              &SYM(WorldManager_LoadGame),             // DT_OUT_SYM5
              &SYM(MainMenu_Close) }
};

Symbol SYM(CApp_menu_offset) = {
    SYMNAME("CApp->menu"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnLoop_menu_trace }, { 0 } }
};

Symbol SYM(CApp_framebuffer_offset) = {
    SYMNAME("CApp->framebuffer"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_v2_trace },
             { 0 } }
};

Symbol SYM(CApp_useFrameBuffer_offset) = {
    SYMNAME("CApp->useFrameBuffer"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_params_trace },
             { 0 } }
};

DisasmTrace sil_main_directx_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "-directx",
    .ops  = { { DT_OP(SKIP), .imin = 1, .imax = 8, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { ARG_PTRSIZE, ARG_ADDR },
                .args   = { { .ptrsize = 1 }, { .addr = 1 } },
                .argout = { DT_OUT_SYM1 } },   // app.useDirect3D = true
              { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_useDirect3D_offset) }
};

Symbol SYM(CApp_useDirect3D_offset) = {
    SYMNAME("Capp->useDirect3D"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &sil_main_directx_trace }, { 0 } }
};

DisasmTrace CApp_UpdateWindowSettings_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_UpdateWindowSettings),
    .ops  = { { DT_OP(SKIP), .imin = 0, .imax = 15 },
             { DT_OP(LABEL), .val = 1 },
             { I_CMP },
             { DT_OP(SKIP), .imin = 5, .imax = 25, .flow = DT_FLOW_JMP_BOTH },
             { I_PXOR },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { DT_OP(LABEL), .val = 2 },
             { I_MOV,
                .argf   = { ARG_ADDR, ARG_ADDR },
                .argsym = { &SYM(CApp_useFrameBuffer_offset) },
                .args   = { { 0 }, { .addr = 1 } } },   // this->useFrameBuffer = true
              { DT_OP(SKIP), .imin = 4, .imax = 10, .flow = DT_FLOW_JMP_BOTH },
             { I_MOVSS,
                .argf = { 0, ARG_DEREF },
                .args = { { 0 }, { .addr = 0x3f100000 } } },   // 0.5625
              { DT_OP(SKIP), .imin = 3, .imax = 9 },
             { I_MOV,
                .argf   = { ARG_PTRSIZE },
                .args   = { { .ptrsize = 4 } },
                .argout = { DT_OUT_SYM3 } },   // y_bar
              { DT_OP(GOTO), .val = 2 },       // go back to before branch point
              { DT_OP(SKIP), .imin = 5, .imax = 11, .flow = DT_FLOW_JMP_BOTH },
             { I_MOVSS,
                .argf = { 0, ARG_DEREF },
                .args = { { 0 }, { .addr = 0x3fe38e39 } } },   // 1.7777778
              { DT_OP(SKIP), .imin = 3, .imax = 9 },
             { I_MOV,
                .argf   = { ARG_PTRSIZE },
                .args   = { { .ptrsize = 4 } },
                .argout = { DT_OUT_SYM4 } },   // x_bar
              { DT_OP(GOTO), .val = 1 },       // go back to start of function
              { DT_OP(SKIP), .imin = 6, .imax = 26, .flow = DT_FLOW_JMP_BOTH },
             { DT_OP(LABEL), .val = 3 },
             { I_MOV,
                .argf   = { ARG_ADDR, ARG_ADDR },
                .argsym = { &SYM(CApp_useFrameBuffer_offset) },
                .args   = { { 0 }, { .addr = 0 } } },   // this->useFrameBuffer = false
              { DT_OP(SKIP), .imin = 0, .imax = 16 },
             {
                 I_LEA,
                  .argf = { 0, ARG_ADDR },
                  .args = { { 0 }, { .disp = -1280 } },
             }, { DT_OP(SKIP), .imin = 2, .imax = 6 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { DT_OUT_SYM5 } },   // modifier_x = (screen_x - 1280) /2
              { DT_OP(GOTO), .val = 3 },
             { DT_OP(SKIP), .imin = 1, .imax = 17 },
             { I_LEA, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .disp = -720 } } },
             { DT_OP(SKIP), .imin = 2, .imax = 6 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { DT_OUT_SYM6 } },   // modifier_y = (screen_y - 1280) /2

              { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_screen_x_offset),     // DT_OUT_SYM1
              &SYM(CApp_screen_y_offset),     // DT_OUT_SYM2
              &SYM(CApp_y_bar_offset),        // DT_OUT_SYM3
              &SYM(CApp_x_bar_offset),        // DT_OUT_SYM4
              &SYM(CApp_modifier_x_offset),   // DT_OUT_SYM5
              &SYM(CApp_modifier_y_offset) }
};

// alternate version for some different compiler settings
DisasmTrace CApp_UpdateWindowSettings_trace_2 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(CApp_UpdateWindowSettings),
    .ops  = { { DT_OP(SKIP), .imin = 0, .imax = 15 },
             { DT_OP(LABEL), .val = 1 },
             { I_CMP },
             { DT_OP(SKIP), .imin = 5, .imax = 25, .flow = DT_FLOW_JMP_BOTH },
             { I_PXOR },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 } },
             { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { DT_OP(LABEL), .val = 2 },
             { I_MOV,
                .argf   = { ARG_ADDR, ARG_ADDR },
                .argsym = { &SYM(CApp_useFrameBuffer_offset) },
                .args   = { { 0 }, { .addr = 1 } } },   // this->useFrameBuffer = true
              { DT_OP(SKIP), .imin = 4, .imax = 10, .flow = DT_FLOW_JMP_BOTH },
             { I_MULSS,
                .argf = { 0, ARG_DEREF },
                .args = { { 0 }, { .addr = 0x3f100000 } } },   // 0.5625
              { DT_OP(SKIP), .imin = 3, .imax = 9 },
             { I_MOV,
                .argf   = { ARG_PTRSIZE },
                .args   = { { .ptrsize = 4 } },
                .argout = { DT_OUT_SYM3 } },   // y_bar
              { DT_OP(GOTO), .val = 2 },       // go back to before branch point
              { DT_OP(SKIP), .imin = 5, .imax = 11, .flow = DT_FLOW_JMP_BOTH },
             { I_MULSS,
                .argf = { 0, ARG_DEREF },
                .args = { { 0 }, { .addr = 0x3fe38e39 } } },   // 1.7777778
              { DT_OP(SKIP), .imin = 3, .imax = 9 },
             { I_MOV,
                .argf   = { ARG_PTRSIZE },
                .args   = { { .ptrsize = 4 } },
                .argout = { DT_OUT_SYM4 } },   // x_bar
              { DT_OP(GOTO), .val = 1 },       // go back to start of function
              { DT_OP(SKIP), .imin = 6, .imax = 26, .flow = DT_FLOW_JMP_BOTH },
             { DT_OP(LABEL), .val = 3 },
             { I_MOV,
                .argf   = { ARG_ADDR, ARG_ADDR },
                .argsym = { &SYM(CApp_useFrameBuffer_offset) },
                .args   = { { 0 }, { .addr = 0 } } },   // this->useFrameBuffer = false
              { DT_OP(SKIP), .imin = 0, .imax = 12 },
             {
                 I_SUB,
                  .argf = { 0, ARG_ADDR },
                  .args = { { 0 }, { .disp = 1280 } },
             }, { DT_OP(SKIP), .imin = 2, .imax = 6 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { DT_OUT_SYM5 } },   // modifier_x = (screen_x - 1280) /2
              { DT_OP(GOTO), .val = 3 },
             { DT_OP(SKIP), .imin = 1, .imax = 13 },
             { I_SUB, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .disp = 720 } } },
             { DT_OP(SKIP), .imin = 2, .imax = 6 },
             { I_MOV,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { DT_OUT_SYM6 } },   // modifier_y = (screen_y - 1280) /2

              { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_screen_x_offset),     // DT_OUT_SYM1
              &SYM(CApp_screen_y_offset),     // DT_OUT_SYM2
              &SYM(CApp_y_bar_offset),        // DT_OUT_SYM3
              &SYM(CApp_x_bar_offset),        // DT_OUT_SYM4
              &SYM(CApp_modifier_x_offset),   // DT_OUT_SYM5
              &SYM(CApp_modifier_y_offset) }
};

Symbol SYM(CApp_screen_x_offset) = {
    SYMNAME("Capp->screen_x"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace_2 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_params_trace },
             { 0 } }
};

Symbol SYM(CApp_screen_y_offset) = {
    SYMNAME("Capp->screen_y"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace_2 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_params_trace },
             { 0 } }
};

Symbol SYM(CApp_x_bar_offset) = {
    SYMNAME("Capp->x_bar"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace_2 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_params_trace },
             { 0 } }
};

Symbol SYM(CApp_y_bar_offset) = {
    SYMNAME("Capp->y_bar"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace_2 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_params_trace },
             { 0 } }
};

Symbol SYM(CApp_modifier_x_offset) = {
    SYMNAME("Capp->modifier_x"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace_2 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_params_trace },
             { 0 } }
};

Symbol SYM(CApp_modifier_y_offset) = {
    SYMNAME("Capp->modifier_y"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_UpdateWindowSettings_trace_2 },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CApp_OnRender_params_trace },
             { 0 } }
};
