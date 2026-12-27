#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "ftl/weaponsystem.h"
#include "hook/disasmtrace.h"

Symbol SYM(ShipSystem_GetExploded) = {
    SYMNAME("ShipSystem::GetExploded"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem11GetExplodedEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipSystem_GetExploded) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_INT
};

Symbol SYM(ShipSystem_OnLoop) = {
    SYMNAME("ShipSystem::OnLoop"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem6OnLoopEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipSystem_OnLoop) = { .nargs   = 1,
                                         .stdcall = true,
                                         .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                         .rettype = RET_VOID };

Symbol SYM(ShipSystem_GetLocked) = {
    SYMNAME("ShipSystem::GetLocked"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_PowerWeapon_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem9GetLockedEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipSystem_GetLocked) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_INT
};
INITWRAP(ShipSystem_GetLocked);

Symbol SYM(ShipSystem_iActiveManned_offset) = {
    SYMNAME("ShipSystem->iActiveManned"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_GetCooldownModifier_trace }, { 0 } }
};

DisasmTrace ShipSystem_GetLocked_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipSystem_GetLocked),
    .ops  = { { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 } },   // this->iLockCount
              { I_TEST },                            // > 0
              { DT_OP(SKIP), .imin = 1, .imax = 1 },
             { I_CMP, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 0xffffffff } } },   // == -1
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipSystem_iLockCount_offset) }
};

Symbol SYM(ShipSystem_iLockCount_offset) = {
    SYMNAME("ShipSystem->iLockCount"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipSystem_GetLocked_trace }, { 0 } }
};

// if (iSystemType == SYS_MEDBAY) ... : only the medbay has effects
DisasmTrace ShipSystem_OnRenderEffects_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10ShipSystem",
    .ops  = { { I_CMP,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 5 } },
                .argout = { DT_OUT_SYM2 },
                .outip  = DT_OUT_SYM1 },   // this->iSystemType == 5
              { DT_OP(JMP), .inst = I_JZ },
             { I_CMP, .argf = { ARG_REG }, .args = { { REG_ECX } } },   // this->iHackEffect or bUnderAttack
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipSystem_OnRenderEffects), &SYM(ShipSystem_iSystemType_offset) }
};

Symbol SYM(ShipSystem_OnRenderEffects) = {
    SYMNAME("ShipSystem::OnRenderEffects"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipSystem_OnRenderEffects_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem15OnRenderEffectsEv" },
             { 0 } }
};

Symbol SYM(ShipSystem_iSystemType_offset) = {
    SYMNAME("ShipSystem->iSystemType"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipSystem_OnRenderEffects_trace }, { 0 } }
};

// return healthState.first < healthState.second && !bOnFire && !bBreached;
DisasmTrace ShipSystem_NeedsRepairing_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10ShipSystem",
    .ops  = { { I_XOR, .outip = DT_OUT_SYM1 },
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // healthState.second
              { I_CMP,
                .argf   = { ARG_REG },
                .args   = { { REG_ECX } },
                .argout = { DT_OUT_SYM2 } },   // this->healthState.first
              { I_JGE },
             { I_CMP,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ECX }, { .addr = 0 } } },   // this->bOnFire
              { I_JNZ },
             { I_MOVZX, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // this->bBreached
              { I_XOR, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 1 } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipSystem_NeedsRepairing), &SYM(ShipSystem_healthState_offset) }
};

Symbol SYM(ShipSystem_NeedsRepairing) = {
    SYMNAME("ShipSystem::NeedsRepairing"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipSystem_NeedsRepairing_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem14NeedsRepairingEv" },
             { 0 } }
};

Symbol SYM(ShipSystem_healthState_offset) = {
    SYMNAME("ShipSystem->healthState"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipSystem_NeedsRepairing_trace }, { 0 } }
};

Symbol SYM(Repairable_GetRoomId) = {
    SYMNAME("Repairable::GetRoomId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_DamageSystem_systems_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10Repairable9GetRoomIdEv" },
             { 0 } }
};

DisasmTrace Repairable_GetRoomId_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(Repairable_GetRoomId),
    .ops  = { { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 } },   // this->roomId
              { I_RET },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipSystem_roomId_offset) }
};

// Repairable's, which is the first base class
Symbol SYM(ShipSystem_roomId_offset) = {
    SYMNAME("ShipSystem->roomId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Repairable_GetRoomId_trace }, { 0 } }
};

// The power bars that work, whatever they come from. It has a branch for a system of full health
// that gets one more.

DisasmTrace ShipSystem_GetEffectivePower_trace = {
    .c    = DTRACE_FUNCS,
    .ops  = { { I_MOV,
                .argf  = { 0, ARG_REG },
                .args  = { { 0 }, { REG_ECX } },
                .outip = DT_OUT_SYM1 },
             { I_XOR },
             { I_TEST },
             { I_JLE },
             { I_CMP, .argf = { ARG_REG, ARG_ADDR }, .args = { { REG_ECX }, { .addr = 0 } } },
             { I_JZ },
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // healthState.second
              { I_CMP,
                .argf   = { ARG_ADDR },
                .argsym = { &SYM(ShipSystem_healthState_offset) } },   // == healthState.first
             { I_JZ },
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // iBonusPower
              { I_ADD, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // powerState.first
              { I_ADD, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },   // iBatteryPower
              { I_ADD },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ShipSystem_GetEffectivePower) }
};

INITWRAP(ShipSystem_GetEffectivePower);
Symbol SYM(ShipSystem_GetEffectivePower) = {
    SYMNAME("ShipSystem::GetEffectivePower"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipSystem_GetEffectivePower_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10ShipSystem17GetEffectivePowerEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipSystem_GetEffectivePower) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_INT
};

// ---- Shields ----------------

// Like the other functions that save something: load a member, store the two arguments, and call the
// function that writes it.

DisasmTrace Shields_Save_trace = {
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
             { I_MOV },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },   // this->shields.power.first
             { I_MOV },
             { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE2 } },   // CALL FileHelper::writeInt
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 } },   // super.first
             { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 } },   // super.second
             { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
             { I_MOVSS },
             { I_MOV },
             { I_MOVSS },
             { I_CALL, .argcap = { DT_CAPTURE3 } },   // CALL FileHelper::writeFloat
             { I_MOVZX },
             { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
             { I_LEA },
             { I_MOV },
             { I_CALL },   // CALL AnimationTracker::Progress
             { DT_OP(FINISH) } },
    .out  = { &SYM(Shields_Save),
              &SYM(Shields_power_offset) }
};

Symbol SYM(Shields_Save) = {
    SYMNAME("Shields::Save"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Shields_Save_trace }, { 0 } }
};

Symbol SYM(Shields_power_offset) = {
    SYMNAME("Shields->shields.power"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Shields_Save_trace }, { 0 } }
};

// ---- CloakingSystem ----------------

DisasmTrace CloakingSystem_Save_trace = {
    .c    = DTRACE_FUNCS,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { I_MOV },
             { I_PUSH },
             { I_PUSH },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // the register that keeps this
             { I_AND },
             { I_SUB },
             { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },   // this->bTurnedOn
             { I_MOV },
             { I_MOV },
             { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE2 } },   // CALL FileHelper::writeInt
             { I_LEA, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },   // &this->timer
             { I_CALL },   // CALL TimerHelper::Running
             { I_MOVZX },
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
             { DT_OP(FINISH) } },
    .out  = { &SYM(CloakingSystem_Save),
              &SYM(CloakingSystem_bTurnedOn_offset) }
};

Symbol SYM(CloakingSystem_Save) = {
    SYMNAME("CloakingSystem::Save"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CloakingSystem_Save_trace }, { 0 } }
};

Symbol SYM(CloakingSystem_bTurnedOn_offset) = {
    SYMNAME("CloakingSystem->bTurnedOn"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &CloakingSystem_Save_trace }, { 0 } }
};

// ---- BatterySystem ----------------

// return !GetLocked() && !bTurnedOn;
DisasmTrace BatterySystem_Ready_trace = {
    .c    = DTRACE_FUNCS,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { I_MOV },
             { I_PUSH },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // the register that keeps this
             { I_AND },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(ShipSystem_GetLocked) } },
             { I_XOR },
             { I_TEST },
             { I_JNZ },
             { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM2 } },   // this->bTurnedOn
             { I_XOR, .argf = { 0, ARG_ADDR }, .args = { { 0 }, { .addr = 1 } } },
             { DT_OP(FINISH) } },
    .out  = { &SYM(BatterySystem_Ready),
              &SYM(BatterySystem_bTurnedOn_offset) }
};

Symbol SYM(BatterySystem_Ready) = {
    SYMNAME("BatterySystem::Ready"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &BatterySystem_Ready_trace }, { 0 } }
};

Symbol SYM(BatterySystem_bTurnedOn_offset) = {
    SYMNAME("BatterySystem->bTurnedOn"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &BatterySystem_Ready_trace }, { 0 } }
};
