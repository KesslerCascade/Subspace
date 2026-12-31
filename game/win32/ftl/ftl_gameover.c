#include "ftl/cfps.h"
#include "ftl/commandgui.h"
#include "ftl/gameover.h"
#include "ftl/soundcontrol.h"
#include "hook/disasmtrace.h"

Symbol SYM(GameOver_SetVictory) = {
    SYMNAME("GameOver::SetVictory"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace_2 },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN8GameOver10SetVictoryEbNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEESt6vectorIS5_SaIS5_EE" },
             { 0 } }
};
FuncInfo FUNCINFO(GameOver_SetVictory) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_INT, 0, true },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(GameOver_OpenText) = {
    SYMNAME("GameOver::OpenText"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace_2 },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN8GameOver8OpenTextENSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEE" },
             { 0 } }
};
FuncInfo FUNCINFO(GameOver_OpenText) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(GameOver_OnLoop) = {
    SYMNAME("GameOver::OnLoop"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_OnLoop_GameOverLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8GameOver6OnLoopEv" },
             { 0 } }
};
FuncInfo FUNCINFO(GameOver_OnLoop) = { .nargs   = 1,
                                       .stdcall = true,
                                       .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                       .rettype = RET_VOID };

DisasmTrace GameOver_OnLoop_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(GameOver_OnLoop),
    .ops  = { { DT_OP(SKIP), .imin = 0, .imax = 12 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this pointer,
              { DT_OP(SKIP), .imin = 0, .imax = 10 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(CFPS_GetSpeedFactor) } },
             { DT_OP(SKIP), .imin = 10, .imax = 50 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x6c746974 } } },   // 'titl'
              { DT_OP(SKIP), .imin = 7, .imax = 16, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX }, { REG_UNDEF } },
                .argout = { 0, DT_OUT_SYM1 } },   // this = SoundControl::Sounds
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_CALL,
                .argf   = { ARG_REG },
                .args   = { { REG_UNDEF } },
                .argout = { DT_OUT_SYM2 } },   // CALL SoundControl::StartPlaylist
              { DT_OP(FINISH) } },
    .out  = { &SYM(SoundControl_Sounds),               // DT_OUT_SYM1
              &SYM(SoundControl_StartPlaylist) }
};

// The title music, where it's started by a virtual function of an interface:
// ISoundControl::Ref()->StartPlaylist(playlist)
DisasmTrace GameOver_OnLoop_sound_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(GameOver_OnLoop),
    .ops  = { { DT_OP(SKIP), .imin = 0, .imax = 12 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this pointer,
              { DT_OP(SKIP), .imin = 0, .imax = 10 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(CFPS_GetSpeedFactor) } },
             { DT_OP(SKIP), .imin = 10, .imax = 50 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x6c746974 } } },   // 'titl'
              { DT_OP(SKIP), .imin = 5, .imax = 20, .flow = DT_FLOW_JMP_BOTH },
             { DT_OP(LABEL), .val = 1 },
             { DT_OP(CALL) },   // CALL ISoundControl::Ref, which only returns a static variable
              { I_MOV,
                .argf  = { ARG_REG, ARG_REG },
                .args  = { { REG_EAX }, { REG_UNDEF } },
                .outip = DT_OUT_SYM1 },
             { I_RET },
             { DT_OP(GOTO), .val = 1 },
             { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_MOV,
                .argf   = { 0, ARG_MATCH },
                .args   = { { 0 }, { REG_EAX, .idx = REG_UNDEF } },
                .argcap = { DT_CAPTURE2 } },   // virtual table
              { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { DT_CAPTURE3, DT_MATCH2 },
                .argout = { 0, DT_OUT_SYM2 } },   // function
              { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_CALL,
                .argf   = { ARG_MATCH },
                .argcap = { DT_MATCH3 } },   // CALL ISoundControl->StartPlaylist
              { DT_OP(FINISH) } },
    .out  = { &SYM(ISoundControl_Ref),   // DT_OUT_SYM1
              &SYM(ISoundControl_vtable_StartPlaylist_offset) }
};

// the same, called through the table without loading the function first
DisasmTrace GameOver_OnLoop_sound_trace_2 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(GameOver_OnLoop),
    .ops  = { { DT_OP(SKIP), .imin = 0, .imax = 12 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // this pointer,
              { DT_OP(SKIP), .imin = 0, .imax = 10 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(CFPS_GetSpeedFactor) } },
             { DT_OP(SKIP), .imin = 10, .imax = 50 },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0x6c746974 } } },   // 'titl'
              { DT_OP(SKIP), .imin = 5, .imax = 20, .flow = DT_FLOW_JMP_BOTH },
             { DT_OP(LABEL), .val = 1 },
             { DT_OP(CALL) },   // CALL ISoundControl::Ref, which only returns a static variable
              { I_MOV,
                .argf  = { ARG_REG, ARG_REG },
                .args  = { { REG_EAX }, { REG_UNDEF } },
                .outip = DT_OUT_SYM1 },
             { I_RET },
             { DT_OP(GOTO), .val = 1 },
             { DT_OP(SKIP), .imin = 1, .imax = 6 },
             { I_MOV,
                .argf   = { 0, ARG_MATCH },
                .args   = { { 0 }, { REG_EAX, .idx = REG_UNDEF } } },   // virtual table
              { DT_OP(SKIP), .imin = 0, .imax = 8 },
             { I_CALL,
                .argf   = { ARG_PTRSIZE },
                .args   = { { .ptrsize = 4 } },
                .argout = { DT_OUT_SYM2 } },   // CALL ISoundControl->StartPlaylist
              { DT_OP(FINISH) } },
    .out  = { &SYM(ISoundControl_Ref),   // DT_OUT_SYM1
              &SYM(ISoundControl_vtable_StartPlaylist_offset) }
};

DisasmTrace GameOver_SetVictory_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(GameOver_SetVictory),
    .ops  = { { DT_OP(SKIP), .imin = 10, .imax = 20 },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { DT_OUT_SYM1 } },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 0, .imax = 6, .flow = DT_FLOW_JMP_BOTH },
             { I_LEA,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM3 } },   // this->credits
              { DT_OP(FINISH) } },
    .out  = { &SYM(GameOver_bVictory_offset),     // DT_OUT_SYM1
              &SYM(GameOver_bShowingCredits_offset),
             &SYM(GameOver_credits_offset) }
};

// 1.6.9 version
DisasmTrace GameOver_SetVictory_trace_2 = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(GameOver_SetVictory),
    .ops  = { { DT_OP(SKIP), .imin = 10, .imax = 20 },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { DT_OUT_SYM1 } },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } }, .argout = { DT_OUT_SYM2 } },
             { DT_OP(SKIP), .imin = 35, .imax = 45, .flow = DT_FLOW_JMP_BOTH },
             { I_MOV, .argf = { ARG_REG, ARG_REG }, .args = { { REG_ECX }, { REG_EBP } } },
             { DT_OP(SKIP), .imin = 0, .imax = 8 },
             { I_ADD,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { 0, DT_OUT_SYM3 } },   // this->credits
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL },                         // CreditScreen::Start
              { DT_OP(FINISH) } },
    .out  = { &SYM(GameOver_bVictory_offset),     // DT_OUT_SYM1
              &SYM(GameOver_bShowingCredits_offset),
             &SYM(GameOver_credits_offset) }
};

Symbol SYM(GameOver_bVictory_offset) = {
    SYMNAME("GameOver->bVictory"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_SetVictory_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_SetVictory_trace_2 },
             { 0 } }
};

Symbol SYM(GameOver_bShowingCredits_offset) = {
    SYMNAME("GameOver->bShowingCredits"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_SetVictory_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_SetVictory_trace_2 },
             { 0 } }
};

Symbol SYM(GameOver_credits_offset) = {
    SYMNAME("GameOver->credits"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_SetVictory_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_SetVictory_trace_2 },
             { 0 } }
};
