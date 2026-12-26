#include "ftl/shipbuilder.h"
#include "hook/disasmtrace.h"

// the only function that uses this string
DisasmTrace ShipBuilder_OnRender_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "hangar_frame_ship",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { DT_OP(NOOP), .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 8, .imax = 20 },
             { I_CMP,   // if (shipSelect.bOpen)
                .argf   = { ARG_PTRSIZE, ARG_ADDR },
                .args   = { { .ptrsize = 1 }, { .addr = 0 } },
                .argout = { DT_OUT_SYM2 } },
             { I_JNZ },
             { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_CALL },   // CALL CSurface::GL_DisableBlend
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipBuilder_OnRender), &SYM(ShipBuilder_shipSelect_bOpen_offset) }
};

INITWRAP(ShipBuilder_OnRender);
Symbol SYM(ShipBuilder_OnRender) = {
    SYMNAME("ShipBuilder::OnRender"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipBuilder_OnRender_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipBuilder8OnRenderEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipBuilder_OnRender) = { .nargs   = 1,
                                            .stdcall = true,
                                            .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                            .rettype = RET_VOID };

Symbol SYM(ShipBuilder_shipSelect_bOpen_offset) = {
    SYMNAME("ShipBuilder->shipSelect.bOpen"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipBuilder_OnRender_trace }, { 0 } }
};
