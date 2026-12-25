#include "ftl/blueprintmanager.h"
#include "ftl/projectilefactory.h"
#include "ftl/weaponsystem.h"
#include "hook/disasmtrace.h"

Symbol SYM(ProjectileFactory_blueprint_offset) = {
    SYMNAME("ProjectileFactory->blueprint"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_PowerWeapon_trace }, { 0 } }
};

DisasmTrace ProjectileFactory_Update_trace = {
    .c    = DTRACE_STRREFS,
    .cstr = "Invalid factory type\n",
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 }, { .op = DT_FINISH }

    },
    .out  = { &SYM(ProjectileFactory_Update) }
};

Symbol SYM(ProjectileFactory_Update) = {
    SYMNAME("ProjectileFactory::Update"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ProjectileFactory_Update_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN17ProjectfileFactory6UpdateEv" },
             { 0 } }
};

FuncInfo FUNCINFO(ProjectileFactory_Update) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_VOID
};
INITWRAP(ProjectileFactory_Update);

Symbol SYM(ProjectileFactory_ClearAiming) = {
    SYMNAME("ProjectileFactory::ClearAiming"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_Jump_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN17ProjectileFactory11ClearAimingEv" },
             { 0 } }
};

DisasmTrace ProjectileFactory_ClearAiming_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ProjectileFactory_ClearAiming),
    .ops  = { { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 },
                .argcap = { DT_CAPTURE1 } },                // this->targets, start
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE2, DT_CAPTURE3 } },   // and finish
              { DT_OP(SKIP), .imin = 0, .imax = 2 },
             { I_SUB, .argf = { ARG_MATCH, ARG_MATCH }, .argcap = { DT_MATCH2, DT_MATCH1 } },
             { DT_OP(SKIP), .imin = 3, .imax = 5 },
             { I_CMP,
                .argf   = { 0, ARG_ADDR },
                .args   = { { 0 }, { .addr = 1 } },
                .argout = { DT_OUT_SYM4 } },            // if (this->blueprint->chargeLevels > 1)
              { DT_OP(SKIP), .imin = 6, .imax = 12 },   // if (it's a whole volley)
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM2 } },         // this->lastTargets, start
              { I_MOV,
                .argf   = { ARG_REG, ARG_ADDR },
                .args   = { { REG_ECX }, { .addr = 0 } },
                .argout = { DT_OUT_SYM3 } },            // this->fireWhenReady = false
              { I_MOV,
                .argf   = { ARG_MATCH, ARG_MATCH },
                .argcap = { DT_MATCH3, DT_MATCH1 } },   // this->targets.clear()
              { DT_OP(FINISH) } },
    .out  = { &SYM(ProjectileFactory_targets_offset),       // DT_OUT_SYM1
              &SYM(ProjectileFactory_lastTargets_offset),   // DT_OUT_SYM2
              &SYM(ProjectileFactory_fireWhenReady_offset),   // DT_OUT_SYM3
              &SYM(WeaponBlueprint_chargeLevels_offset) }
};

Symbol SYM(ProjectileFactory_ClearProjectiles) = {
    SYMNAME("ProjectileFactory::ClearProjectiles"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_Jump_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN17ProjectileFactory16ClearProjectilesEv" },
             { 0 } }
};

DisasmTrace ProjectileFactory_ClearProjectiles_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ProjectileFactory_ClearProjectiles),
    .ops  = { { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argout = { 0, DT_OUT_SYM1 },
                .argcap = { DT_CAPTURE1 } },      // this->queuedProjectiles, start
              { I_MOV,
                .argf   = { ARG_REG, ARG_MATCH },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 } },     // and finish
              { I_RET },
             { DT_OP(FINISH) } },
    .out  = { &SYM(ProjectileFactory_queuedProjectiles_offset) }
};

Symbol SYM(ProjectileFactory_powered_offset) = {
    SYMNAME("ProjectileFactory->powered"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_PowerWeapon_trace }, { 0 } }
};

Symbol SYM(ProjectileFactory_requiredPower_offset) = {
    SYMNAME("ProjectileFactory->requiredPower"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_PowerWeapon_trace }, { 0 } }
};

Symbol SYM(ProjectileFactory_iBonusPower_offset) = {
    SYMNAME("ProjectileFactory->iBonusPower"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_PowerWeapon_trace }, { 0 } }
};

Symbol SYM(ProjectileFactory_chargeLevel_offset) = {
    SYMNAME("ProjectileFactory->chargeLevel"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &WeaponSystem_Jump_trace }, { 0 } }
};

Symbol SYM(ProjectileFactory_targets_offset) = {
    SYMNAME("ProjectileFactory->targets"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ProjectileFactory_ClearAiming_trace }, { 0 } }
};

Symbol SYM(ProjectileFactory_lastTargets_offset) = {
    SYMNAME("ProjectileFactory->lastTargets"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ProjectileFactory_ClearAiming_trace }, { 0 } }
};

Symbol SYM(ProjectileFactory_fireWhenReady_offset) = {
    SYMNAME("ProjectileFactory->fireWhenReady"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ProjectileFactory_ClearAiming_trace }, { 0 } }
};

Symbol SYM(ProjectileFactory_queuedProjectiles_offset) = {
    SYMNAME("ProjectileFactory->queuedProjectiles"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ProjectileFactory_ClearProjectiles_trace }, { 0 } }
};
