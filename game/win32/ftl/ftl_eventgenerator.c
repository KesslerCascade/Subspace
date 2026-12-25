#include "ftl/eventgenerator.h"
#include "ftl/globals.h"
#include "ftl/misc.h"
#include "ftl/starmap.h"
#include "hook/disasmtrace.h"

Symbol SYM(EventGenerator_GetBaseEvent) = {
    SYMNAME("EventGenerator::GetBaseEvent"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_NewGame_START_GAME_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN14EventGenerator12GetBaseEventERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEEibi" },
             { 0 } }
};
FuncInfo FUNCINFO(EventGenerator_GetBaseEvent) = {
    .nargs   = 5,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true } },
    .rettype = RET_PTR
};

DisasmTrace EventGenerator_GetBaseEvent_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(EventGenerator_GetBaseEvent),
    .ops  = { { DT_OP(SKIP), .imin = 10, .imax = 24 },
             { I_CMP,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 0xffffffff } } },   // if (seed != -1)
              { DT_OP(SKIP), .imin = 0, .imax = 4, .flow = DT_FLOW_JMP_BOTH },
             { I_CMP, .argf = { ARG_ADDR }, .argsym = { &SYM(RNG_useSysRand) } },
             { DT_OP(SKIP), .imin = 0, .imax = 4, .flow = DT_FLOW_JMP_BOTH },
             { DT_OP(LABEL), .val = 1 },
             { DT_OP(CALL) },   // follow srandom32(seed) to tell it from srand(seed)
              { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 4 }, { .addr = 0 } } },   // high half of the state = 0
              { DT_OP(SKIP), .imin = 0, .imax = 5 },
             { I_MOV,
                .argf = { ARG_PTRSIZE, ARG_REG },
                .args = { { .ptrsize = 4 }, { REG_EAX } } },   // low half = seed
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_RET },
             { DT_OP(GOTO), .val = 1 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL srandom32
              { DT_OP(FINISH) } },
    .out  = { &SYM(srandom32) }
};

DisasmTrace EventGenerator_Clear_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(EventGenerator_Clear),
    .ops  = { { DT_OP(SKIP), .imin = 1, .imax = 26 },
             { I_ADD, .argout = { 0, DT_OUT_SYM1 } },   // &textLists, to put the used ones back
              { DT_OP(SKIP), .imin = 40, .imax = 90 },
             { I_ADD,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = sizeof(EventText) } } },   // the next EventText to free
              { DT_OP(FINISH) } },
    .out  = { &SYM(EventGenerator_textLists_offset) }
};

Symbol SYM(EventGenerator_textLists_offset) = {
    SYMNAME("EventGenerator->textLists"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &EventGenerator_Clear_trace }, { 0 } }
};

Symbol SYM(EventGenerator_Clear) = {
    SYMNAME("EventGenerator::Clear"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StarMap_GenerateMap_Clear_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14EventGenerator5ClearEv" },
             { 0 } }
};
FuncInfo FUNCINFO(EventGenerator_Clear) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};
