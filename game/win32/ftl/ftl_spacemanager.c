#include "ftl/spacemanager.h"
#include "ftl/worldmanager.h"
#include "hook/disasmtrace.h"

Symbol SYM(SpaceManager_SaveSpace) = {
    SYMNAME("SpaceManager::SaveSpace"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_SaveGame_ship_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12SpaceManager9SaveSpaceEi" },
             { 0 } }
};

DisasmTrace SpaceManager_SaveSpace_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(SpaceManager_SaveSpace),
    .ops  = { { DT_OP(SKIP), .imin = 9, .imax = 16 },
             { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 } },      // this->sunLevel
              { DT_OP(SKIP), .imin = 2, .imax = 3 },
             { I_CALL, .argcap = { DT_CAPTURE1 } },   // CALL FileHelper::writeInt
              { I_MOVZX,
                .argcap = { 0, DT_CAPTURE2 },
                .argout = { 0, DT_OUT_SYM2 } },   // this->pulsarLevel
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH1 } },   // writeInt
              { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH2 },
                .argout = { 0, DT_OUT_SYM3 } },   // this->bPDS
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH1 } },         // writeInt
              { I_MOV, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH2 } },   // this->envTarget
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH1 } },   // writeInt
              { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH2 },
                .argout = { 0, DT_OUT_SYM4 } },   // this->asteroidGenerator.bRunning
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH1 } },   // writeInt
              { DT_OP(FINISH) } },
    .out  = { &SYM(SpaceManager_sunLevel_offset),                          // DT_OUT_SYM1
              &SYM(SpaceManager_pulsarLevel_offset),                       // DT_OUT_SYM2
              &SYM(SpaceManager_bPDS_offset),                              // DT_OUT_SYM3
              &SYM(SpaceManager_asteroidGenerator_bRunning_offset) }
};

// LoadGame clears the environment if the flagship is at the beacon. It is far into the function, so
// this checks many calls, but no other function there starts by setting flags of 'this'.
DisasmTrace WorldManager_LoadGame_environment_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(WorldManager_LoadGame),
    .ops  = { { DT_OP(SKIP), .imin = 300, .imax = 700 },
             { DT_OP(CALL) },   // CALL SpaceManager::ClearEnvironment
              { I_MOV,
                .argf  = { ARG_REG, ARG_ADDR },
                .args  = { { REG_ECX }, { .addr = 0 } },
                .outip = DT_OUT_SYM1 },   // this->sunLevel = false
              { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ECX }, { .addr = 0 } } },   // this->pulsarLevel = false
              { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ECX }, { .addr = 0 } } },   // this->bPDS = false
              { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ECX }, { .addr = 2 } } },   // this->envTarget = both ships
              { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM2 } },   // this->bNebula = false
              { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM3 } },   // this->bStorm = false
              { I_RET },
             { DT_OP(FINISH) } },
    .out  = { &SYM(SpaceManager_ClearEnvironment),   // DT_OUT_SYM1
              &SYM(SpaceManager_bNebula_offset),     // DT_OUT_SYM2
              &SYM(SpaceManager_bStorm_offset) }
};

Symbol SYM(SpaceManager_ClearEnvironment) = {
    SYMNAME("SpaceManager::ClearEnvironment"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_LoadGame_environment_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12SpaceManager16ClearEnvironmentEv" },
             { 0 } }
};

Symbol SYM(SpaceManager_sunLevel_offset) = {
    SYMNAME("SpaceManager->sunLevel"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceManager_SaveSpace_trace }, { 0 } }
};

Symbol SYM(SpaceManager_pulsarLevel_offset) = {
    SYMNAME("SpaceManager->pulsarLevel"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceManager_SaveSpace_trace }, { 0 } }
};

Symbol SYM(SpaceManager_bPDS_offset) = {
    SYMNAME("SpaceManager->bPDS"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceManager_SaveSpace_trace }, { 0 } }
};

Symbol SYM(SpaceManager_asteroidGenerator_bRunning_offset) = {
    SYMNAME("SpaceManager->asteroidGenerator.bRunning"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceManager_SaveSpace_trace }, { 0 } }
};

Symbol SYM(SpaceManager_bNebula_offset) = {
    SYMNAME("SpaceManager->bNebula"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_LoadGame_environment_trace },
             { 0 } }
};

Symbol SYM(SpaceManager_bStorm_offset) = {
    SYMNAME("SpaceManager->bStorm"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WorldManager_LoadGame_environment_trace },
             { 0 } }
};
