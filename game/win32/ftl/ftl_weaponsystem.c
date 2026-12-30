#include "ftl/blueprintmanager.h"
#include "ftl/projectilefactory.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "ftl/weaponsystem.h"
#include "hook/disasmtrace.h"

Symbol SYM(WeaponSystem_PowerWeapon) = {
    SYMNAME("WeaponSystem::PowerWeapon"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_PowerWeapon_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WeaponSystem11PowerWeaponEP17ProjectileFactorybb" },
             { 0 } }
};
FuncInfo FUNCINFO(WeaponSystem_PowerWeapon) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_INT, 0, true },
                { 4, ARG_INT, 0, true } }
};

DisasmTrace WeaponSystem_PowerWeapon_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(WeaponSystem_PowerWeapon),
    .ops  = { { DT_OP(SKIP), .imin = 14, .imax = 22 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL ShipSystem::GetLocked
              { DT_OP(SKIP), .imin = 1, .imax = 9, .flow = DT_FLOW_JMP_BOTH },
             { I_CMP,
                .argf   = { ARG_PTRSIZE, ARG_ADDR },
                .args   = { { .ptrsize = 1 }, { .addr = 0 } },
                .argout = { DT_OUT_SYM2 },
                .argcap = { DT_CAPTURE1 } },   // if (weapon->powered) return
              { DT_OP(SKIP), .imin = 1, .imax = 3 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .argout = { 0, DT_OUT_SYM3 },
                .argcap = { DT_CAPTURE2, DT_MATCH1 } },   // weapon->blueprint
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .argout = { 0, DT_OUT_SYM4 },
                .argcap = { DT_CAPTURE3, DT_MATCH2 } },   // if (blueprint->missiles != 0
              { I_TEST, .argf = { ARG_MATCH, ARG_MATCH }, .argcap = { DT_MATCH3, DT_MATCH3 } },
             { DT_OP(SKIP), .imin = 1, .imax = 6 },   // && this->missile_count < 1 ...
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .argout = { 0, DT_OUT_SYM5 },
                .argcap = { DT_CAPTURE4, DT_MATCH1 } },   // weapon->requiredPower
              { I_SUB,
                .argf   = { ARG_MATCH, ARG_REG },
                .argout = { 0, DT_OUT_SYM6 },
                .argcap = { DT_MATCH4, DT_MATCH1 } },   // - weapon->iBonusPower
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipSystem_GetLocked),                     // DT_OUT_SYM1
              &SYM(ProjectileFactory_powered_offset),         // DT_OUT_SYM2
              &SYM(ProjectileFactory_blueprint_offset),       // DT_OUT_SYM3
              &SYM(WeaponBlueprint_missiles_offset),          // DT_OUT_SYM4
              &SYM(ProjectileFactory_requiredPower_offset),   // DT_OUT_SYM5
              &SYM(ProjectileFactory_iBonusPower_offset) }
};

// Matches the whole of WeaponSystem::GetCooldownModifier, which is not virtual and is called only
// from the GUI, then looks into the first function it calls.
DisasmTrace WeaponSystem_GetCooldownModifier_trace = {
    .c    = DTRACE_FUNCS,
    .ops  = { { I_PUSH },
             { I_MOV },
             { I_AND },
             { I_SUB },
             { DT_OP(LABEL), .val = 1 },
             { I_CALL },   // CALL ShipSystem::IsMannedBoost
              { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 3 } } },   // the weapons skill
              { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_EAX } } },
             { I_CALL },                              // CALL getSkillBonus
              { I_LEAVE },
             { I_RET },
             { DT_OP(GOTO), .val = 1 },
             { DT_OP(CALL) },   // follow ShipSystem::IsMannedBoost
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 },
                .argcap = { DT_CAPTURE1 } },   // if (this->iActiveManned > 0
              { I_TEST, .argf = { ARG_MATCH, ARG_MATCH }, .argcap = { DT_MATCH1, DT_MATCH1 } },
             { I_JLE },
             { I_CMP,
                .argf = { ARG_PTRSIZE, ARG_ADDR },
                .args = { { .ptrsize = 1 }, { .addr = 0 } } },   // && this->bBoostable)
              { DT_OP(FINISH) } },
    .out  = { &SYM(ShipSystem_iActiveManned_offset) }
};

DisasmTrace WeaponSystem_Jump_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "12WeaponSystem",
    .ops  = { { DT_OP(SKIP), .imin = 14, .imax = 26 },
             { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ECX }, { .addr = 0 } } },   // weapon->cooldown.first = 0
              { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM1 } },                // weapon->chargeLevel = 0
              { I_MOV,
                .argf = { ARG_REG, ARG_ADDR },
                .args = { { REG_ECX }, { .addr = 0 } } },   // weapon->shotsFiredAtTarget = 0
              { DT_OP(SKIP), .imin = 0, .imax = 3 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },         // CALL ProjectileFactory::ClearAiming
              { DT_OP(SKIP), .imin = 2, .imax = 5 },
             { I_CALL, .argout = { DT_OUT_SYM3 } },   // CALL ProjectileFactory::ClearProjectiles
              { DT_OP(FINISH) } },
    .out  = { &SYM(ProjectileFactory_chargeLevel_offset),   // DT_OUT_SYM1
              &SYM(ProjectileFactory_ClearAiming),          // DT_OUT_SYM2
              &SYM(ProjectileFactory_ClearProjectiles) }
};

Symbol SYM(WeaponSystem_weapons_offset) = {
    SYMNAME("WeaponSystem->weapons"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_GetWeaponTotal_trace }, { 0 } }
};

DisasmTrace WeaponSystem_OnLoop_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(ProjectileFactory_Update),
    .mod  = DTRACE_MOD_FUNCSTART,
    // disambiguate from ArtillerySystem::OnLoop, the other function that calls
    // ProjectileFactory::Update
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 6, .imax = 12 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },           // this pointer
              { DT_OP(SKIP), .imin = 0, .imax = 6 },
             { I_CALL, .argout = { DT_OUT_SYM2 } },   // CALL ShipSystem::OnLoop
              { DT_OP(SKIP), .imin = 0, .imax = 4 },
             { I_MOV,
                .argf   = { 0, ARG_ADDR },
                .argsym = { 0, &SYM(WeaponSystem_weapons_offset) } },   // this->weapons
              { DT_OP(FINISH) } },
    .out  = { &SYM(WeaponSystem_OnLoop),                                // DT_OUT_SYM1
              &SYM(ShipSystem_OnLoop) }
};

Symbol SYM(WeaponSystem_OnLoop) = {
    SYMNAME("WeaponSystem::OnLoop"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12WeaponSystem6OnLoopEv" },
             { 0 } }
};
FuncInfo FUNCINFO(WeaponSystem_OnLoop) = { .nargs   = 1,
                                           .stdcall = true,
                                           .args    = { { 4, ARG_PTR, REG_ECX, false } },
                                           .rettype = RET_VOID };
