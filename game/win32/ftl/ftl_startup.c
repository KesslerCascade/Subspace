#include "ftl/capp.h"
#include "ftl/osdep.h"
#include "ftl/startup.h"
#include "hook/disasmtrace.h"

#include <windows.h>

INITWRAP(sil_main);
Symbol SYM(sil_main) = {
    SYMNAME("sil_main"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WinMain_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "sil_main" },
             { .type   = SYMBOL_FIND_DISASM,
                .disasm = &WinMain_fallback_trace },   // more expensive but robust method
              { 0 } }
};
FuncInfo FUNCINFO(sil_main) = { .nargs = 2, .purecdecl = true };

// CApp::OnExecute is called from sil_main
DisasmTrace sil_main_CApp_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Starting up\n",
    .ops  = { { I_MOV },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL },
             { I_LEA, .argf = { ARG_REG }, .args = { { REG_ECX } } },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // result is arg1 of the CALL
              { DT_OP(FINISH) } },
    .out  = { &SYM(CApp_OnExecute) }
};