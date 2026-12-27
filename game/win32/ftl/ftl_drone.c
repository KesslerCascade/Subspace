#include "ftl/drone.h"
#include "ftl/dronesystem.h"
#include "hook/disasmtrace.h"

Symbol SYM(Drone_blueprint_offset) = {
    SYMNAME("Drone->blueprint"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &DroneSystem_AddDrone_trace }, { 0 } }
};


// if (!bDead && dead && explode) destroyedTimer = 10.f; bDead = dead;
DisasmTrace Drone_SetDestroyed_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "5Drone",
    .ops  = { { I_CMP,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM2 },
                .outip  = DT_OUT_SYM1 },   // this->bDead
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ESP } } },
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ESP } } },
             { I_JNZ },
             { I_TEST },
             { I_JZ },
             { I_TEST },
             { I_JZ },
             { I_MOV },
             { I_MOV, .argf = { ARG_REG }, .args = { { REG_ECX } } },   // this->bDead
             { DT_OP(FINISH) } },
    .out  = { &SYM(Drone_SetDestroyed),
              &SYM(Drone_bDead_offset) }
};

Symbol SYM(Drone_SetDestroyed) = {
    SYMNAME("Drone::SetDestroyed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Drone_SetDestroyed_trace }, { 0 } }
};

Symbol SYM(Drone_bDead_offset) = {
    SYMNAME("Drone->bDead"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Drone_SetDestroyed_trace }, { 0 } }
};

// if (powered && deployed) return current_location - last_location; else return Pointf(0, 0);
DisasmTrace SpaceDrone_GetSpeed_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10SpaceDrone",
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { I_LEA },
             { I_AND },
             { I_PUSH },
             { I_PUSH },
             { I_MOV },
             { I_PUSH },
             { I_SUB },
             { I_CMP,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM2 } },   // this->powered
             { I_JZ },
             { I_CMP,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM3 } },   // this->deployed
             { I_JNZ },
             { I_LEA },
             { DT_OP(FINISH) } },
    .out  = { &SYM(SpaceDrone_GetSpeed),
              &SYM(Drone_powered_offset),
              &SYM(Drone_deployed_offset) }
};

Symbol SYM(SpaceDrone_GetSpeed) = {
    SYMNAME("SpaceDrone::GetSpeed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceDrone_GetSpeed_trace }, { 0 } }
};

Symbol SYM(Drone_powered_offset) = {
    SYMNAME("Drone->powered"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceDrone_GetSpeed_trace }, { 0 } }
};

Symbol SYM(Drone_deployed_offset) = {
    SYMNAME("Drone->deployed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceDrone_GetSpeed_trace }, { 0 } }
};
