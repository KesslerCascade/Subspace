#include "ftl/commandgui.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "hook/disasmtrace.h"

INITWRAP(Ship_DamageHull);
Symbol SYM(Ship_DamageHull) = {
    SYMNAME("Ship::DamageHull"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageHull_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship10DamageHullEi" },
             { 0 } }
};
FuncInfo FUNCINFO(Ship_DamageHull) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true } }
};

DisasmTrace Ship_DamageHull_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(Ship_DamageHull),
    .ops  = { { DT_OP(SKIP), .imin = 2, .imax = 8 },
             { I_MOV,                      // capture1 = register math is being done on
                .argf   = { 0, ARG_REG },   // capture2 = candidate offset for hullIntegrity
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1, DT_CAPTURE2 } },
             { DT_OP(SKIP), .imin = 2, .imax = 10 },
             { I_SUB,
                .argf   = { ARG_REG },
                .argcap = { DT_MATCH1 } },   // looking for a sub on math reg
              { DT_OP(SKIP), .imin = 2, .imax = 10 },
             { I_MOV,                       // and storing back in the same offset
                .argf   = { ARG_ADDR, ARG_REG },
                .argcap = { DT_MATCH2, DT_MATCH1 },
                .argout = { DT_OUT_SYM1 } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(Ship_hullIntegrity_offset) }
};

Symbol SYM(Ship_hullIntegrity_offset) = {
    SYMNAME("Ship->hullIntegrity"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Ship_DamageHull_trace }, { 0 } }
};

INITWRAP(Ship_DestroyedDone);
Symbol SYM(Ship_DestroyedDone) = {
    SYMNAME("Ship::DestroyedDone"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &CommandGui_CheckGameOver_trace_2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship13DestroyedDoneEv" },
             { 0 } }
};
FuncInfo FUNCINFO(Ship_DestroyedDone) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true } }
};

Symbol SYM(Ship_ProjectileStrike) = {
    SYMNAME("Ship::ProjectileStrike"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_SunDamage_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship16ProjectileStrikeEif" },
             { 0 } }
};
FuncInfo FUNCINFO(Ship_ProjectileStrike) = {
    .nargs   = 3,
    .stdcall = true,
    .args = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_INT, 0, true }, { 4, ARG_FLOAT, 0, true } },
    .rettype = RET_VOID
};

// DamageArea first looks for the room it hits
DisasmTrace ShipManager_DamageArea_room_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_DamageArea),
    .ops  = { { DT_OP(SKIP), .imin = 15, .imax = 45 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ESP }, { .addr = 1 } } },   // true
              { DT_OP(SKIP), .imin = 1, .imax = 7 },
             { I_CVTTSS2SI },   // (int)location.y
              { I_MOV },
             { I_CVTTSS2SI },   // (int)location.x
              { I_MOV },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL Ship::GetSelectedRoomId
              { DT_OP(FINISH) } },
    .out  = { &SYM(Ship_GetSelectedRoomId) }
};

INITWRAP(Ship_GetSelectedRoomId);
Symbol SYM(Ship_GetSelectedRoomId) = {
    SYMNAME("Ship::GetSelectedRoomId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageArea_room_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship17GetSelectedRoomIdEiib" },
             { 0 } }
};
FuncInfo FUNCINFO(Ship_GetSelectedRoomId) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

Symbol SYM(Ship_ContainsHullBreach) = {
    SYMNAME("Ship::ContainsHullBreach"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_UpdateEnvironment_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4Ship18ContainsHullBreachEi" },
             { 0 } }
};

// for each of vOuterWalls: if it needs repair, look for the room it is in
DisasmTrace Ship_ContainsHullBreach_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(Ship_ContainsHullBreach),
    .ops  = { { DT_OP(SKIP), .imin = 9, .imax = 11 },
             { I_XOR },
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // this
             { DT_OP(SKIP), .imin = 1, .imax = 5 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 } },   // this->vOuterWalls
             { DT_OP(SKIP), .imin = 3, .imax = 9 },
             { DT_OP(JMP), .inst = I_JNZ },
             { I_MOV },
             { I_LEA },
             { I_MOV },
             { I_MOV },
             { I_CMP },   // is it Repairable::NeedsRepairing, which is inlined here
             { I_JNZ },
             { I_MOVSS,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },   // wall->fDamage
             { DT_OP(SKIP), .imin = 3, .imax = 3 },
             { I_JZ },
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_CMP },   // is it Repairable::GetLocation, inlined too
             { I_JNZ },
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // wall->pLoc.y
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM3 } },   // wall->pLoc.x
             { DT_OP(FINISH) } },
    .out  = { &SYM(Ship_vOuterWalls_offset),
              &SYM(Repairable_fDamage_offset),
              &SYM(Repairable_pLoc_offset) }
};

Symbol SYM(Ship_vOuterWalls_offset) = {
    SYMNAME("Ship->vOuterWalls"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Ship_ContainsHullBreach_trace }, { 0 } }
};

Symbol SYM(Repairable_fDamage_offset) = {
    SYMNAME("Repairable->fDamage"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Ship_ContainsHullBreach_trace }, { 0 } }
};

Symbol SYM(Repairable_pLoc_offset) = {
    SYMNAME("Repairable->pLoc"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Ship_ContainsHullBreach_trace }, { 0 } }
};
