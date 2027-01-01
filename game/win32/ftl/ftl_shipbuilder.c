#include "ftl/shipbuilder.h"
#include "ftl/shipmanager.h"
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

// The frames of weapons and drones are only drawn for a ship that has the system
DisasmTrace ShipBuilder_OnRender_ship_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipBuilder_OnRender),
    .ops  = { { DT_OP(SKIP), .imin = 4, .imax = 14 },
             { I_MOV,   // which register has this
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },
             { DT_OP(SKIP), .imin = 400, .imax = 900 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipManager_HasSystem) } },   // currentShip->HasSystem(SYS_WEAPONS)
              { DT_OP(SKIP), .imin = 2, .imax = 6 },
             { I_MOV,   // SYS_DRONES
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 4 } } },
             { I_MOV,   // currentShip
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM1 } },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipManager_HasSystem) } },   // ->HasSystem(SYS_DRONES)
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipBuilder_currentShip_offset) }
};

Symbol SYM(ShipBuilder_currentShip_offset) = {
    SYMNAME("ShipBuilder->currentShip"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipBuilder_OnRender_ship_trace }, { 0 } }
};

Symbol SYM(ShipBuilder_shipSelect_bOpen_offset) = {
    SYMNAME("ShipBuilder->shipSelect.bOpen"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipBuilder_OnRender_trace }, { 0 } }
};
