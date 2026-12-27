#include "ftl/drone.h"
#include "ftl/dronesystem.h"
#include "ftl/hackingsystem.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "hook/disasmtrace.h"

Symbol SYM(HackingSystem_GetSpendDrone) = {
    SYMNAME("HackingSystem::GetSpendDrone"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN13HackingSystem13GetSpendDroneEv" },
             { 0 } }
};

FuncInfo FUNCINFO(HackingSystem_GetSpendDrone) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_INT
};


// return currentSystem ? currentSystem->GetId() : -1;
DisasmTrace HackingSystem_GetCurrentSystemId_trace = {
    .c    = DTRACE_FUNCS,
    .ops  = { { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 },
                .outip  = DT_OUT_SYM1 },   // this->currentSystem
             { I_TEST },
             { I_JZ },
             { I_MOV },
             { I_MOV },
             { I_CMP },
             { I_JNZ },
             { I_MOV,
                .argf   = { 0, ARG_ADDR },
                .argsym = { 0, &SYM(ShipSystem_iSystemType_offset) } },   // GetId is inlined
             { DT_OP(FINISH) } },
    .out  = { &SYM(HackingSystem_GetCurrentSystemId),
              &SYM(HackingSystem_currentSystem_offset) }
};

Symbol SYM(HackingSystem_GetCurrentSystemId) = {
    SYMNAME("HackingSystem::GetCurrentSystemId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &HackingSystem_GetCurrentSystemId_trace },
             { 0 } }
};

Symbol SYM(HackingSystem_currentSystem_offset) = {
    SYMNAME("HackingSystem->currentSystem"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &HackingSystem_GetCurrentSystemId_trace }, { 0 } }
};

DisasmTrace HackingSystem_SaveState_trace = {
    .c    = DTRACE_FUNCS,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { I_LEA },
             { I_AND },
             { I_PUSH },
             { I_PUSH },
             { I_MOV },
             { I_PUSH },
             { I_PUSH },
             { I_PUSH },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // the register that keeps this
             { I_SUB },
             { I_MOVZX, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // drone.powered
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE2 } },   // CALL FileHelper::writeInt
             { I_MOVZX, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },   // drone.deployed
             { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
             { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM2 } },   // this->bHacking
             { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
             { I_MOVSS },
             { I_MOV },
             { I_MOVSS },
             { I_CALL, .argcap = { DT_CAPTURE3 } },   // CALL FileHelper::writeFloat
             { I_MOVSS },
             { I_MOV },
             { I_MOVSS },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH3 } },   // writeFloat
             { I_MOV },
             { I_CALL },   // CALL ShipSystem::GetLockCount
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0xffffffff } } },
             { DT_OP(SKIP), .imin = 3, .imax = 5 },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
             { I_LEA,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM3 } },   // &this->drone
             { I_MOV },
             { I_CALL, .argout = { DT_OUT_SYM4 } },   // CALL HackingDrone::SaveState
             { DT_OP(FINISH) } },
    .out  = { &SYM(HackingSystem_SaveState),
              &SYM(HackingSystem_bHacking_offset),
              &SYM(HackingSystem_drone_offset),
              &SYM(HackingDrone_SaveState) }
};

Symbol SYM(HackingSystem_SaveState) = {
    SYMNAME("HackingSystem::SaveState"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &HackingSystem_SaveState_trace }, { 0 } }
};

Symbol SYM(HackingSystem_bHacking_offset) = {
    SYMNAME("HackingSystem->bHacking"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &HackingSystem_SaveState_trace }, { 0 } }
};

Symbol SYM(HackingSystem_drone_offset) = {
    SYMNAME("HackingSystem->drone"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &HackingSystem_SaveState_trace }, { 0 } }
};

Symbol SYM(HackingDrone_SaveState) = {
    SYMNAME("HackingDrone::SaveState"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &HackingSystem_SaveState_trace }, { 0 } }
};

DisasmTrace HackingDrone_SaveState_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(HackingDrone_SaveState),
    .ops  = { { I_PUSH },
             { I_LEA },
             { I_AND },
             { I_PUSH },
             { I_PUSH },
             { I_MOV },
             { I_PUSH },
             { I_PUSH },
             { I_PUSH },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // the register that keeps this
             { I_SUB },
             { I_MOV },
             { I_MOV },
             { I_CALL },   // CALL SpaceDrone::SaveState
             { I_MOVSS },
             { I_SUB },
             { I_MOVSS },
             { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE2 } },   // CALL FileHelper::writeFloat
             { I_MOVSS },
             { I_MOV },
             { I_MOVSS },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeFloat
             { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM1 } },   // this->arrived
             { DT_OP(FINISH) } },
    .out  = { &SYM(HackingDrone_arrived_offset) }
};

Symbol SYM(HackingDrone_arrived_offset) = {
    SYMNAME("HackingDrone->arrived"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &HackingDrone_SaveState_trace }, { 0 } }
};
