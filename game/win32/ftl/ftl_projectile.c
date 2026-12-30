#include "ftl/projectile.h"
#include "ftl/shipmanager.h"
#include "hook/disasmtrace.h"

// Saves everything a projectile is made of, in blocks of the same shape: load a member, store the two
// arguments, and call the function that writes it.
DisasmTrace Projectile_SaveProjectile_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10Projectile",
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 5, .imax = 12 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },             // the register that keeps this
              { DT_OP(SKIP), .imin = 25, .imax = 45 },   // position, speed, target and heading
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM2 } },   // this->ownerId
              { I_MOV },
             { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE2 } },   // CALL FileHelper::writeInt
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM3 } },   // this->selfId
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
              { I_MOV,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM7 } },   // this->damage.iDamage
              { DT_OP(SKIP), .imin = 100, .imax = 170 },   // the rest of the damage, and more
              { I_LEA,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 } },   // &this->death_animation
              { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE3 } },   // CALL Animation::SaveState
              { I_LEA,
                .argf   = { ARG_REG, ARG_REG },
                .args   = { { REG_ECX } },
                .argcap = { 0, DT_MATCH1 } },   // &this->flight_animation
              { I_SUB },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH3 } },   // Animation::SaveState
              { DT_OP(SKIP), .imin = 9, .imax = 9 },                       // this->speed, two floats
              { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM4 } },   // this->missed
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
              { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM5 } },   // this->hitTarget
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
              { DT_OP(SKIP), .imin = 12, .imax = 12 },   // three names of sounds
              { I_CVTTSS2SI, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },   // this->entryAngle
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
              { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM6 } },   // this->startedDeath
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
              { DT_OP(FINISH) } },
    .out  = { &SYM(Projectile_SaveProjectile),   // DT_OUT_SYM1
              &SYM(Projectile_ownerId_offset),   // DT_OUT_SYM2
              &SYM(Projectile_selfId_offset),    // DT_OUT_SYM3
              &SYM(Projectile_missed_offset),    // DT_OUT_SYM4
              &SYM(Projectile_hitTarget_offset),   // DT_OUT_SYM5
              &SYM(Projectile_startedDeath_offset),   // DT_OUT_SYM6
              &SYM(Projectile_damage_offset) }
};

Symbol SYM(Projectile_SaveProjectile) = {
    SYMNAME("Projectile::SaveProjectile"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_SaveProjectile_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10Projectile14SaveProjectileEi" },
             { 0 } }
};

Symbol SYM(Projectile_ownerId_offset) = {
    SYMNAME("Projectile->ownerId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_SaveProjectile_trace }, { 0 } }
};

Symbol SYM(Projectile_selfId_offset) = {
    SYMNAME("Projectile->selfId"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_SaveProjectile_trace }, { 0 } }
};

Symbol SYM(Projectile_missed_offset) = {
    SYMNAME("Projectile->missed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_SaveProjectile_trace }, { 0 } }
};

Symbol SYM(Projectile_hitTarget_offset) = {
    SYMNAME("Projectile->hitTarget"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_SaveProjectile_trace }, { 0 } }
};

Symbol SYM(Projectile_startedDeath_offset) = {
    SYMNAME("Projectile->startedDeath"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_SaveProjectile_trace }, { 0 } }
};

Symbol SYM(Projectile_damage_offset) = {
    SYMNAME("Projectile->damage"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_SaveProjectile_trace }, { 0 } }
};

// It does nothing with itself, with what is on the other side, or with what its own ship shot
DisasmTrace Projectile_CollisionCheck_trace = {
    .c    = DTRACE_VTABLE,
    .cstr = "10Projectile",
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 9, .imax = 16 },
             { I_MOV,
                .argf   = { 0, ARG_ADDR },
                .argsym = { 0, &SYM(Projectile_selfId_offset) } },   // this->selfId
              { I_MOV },
             { I_MOV },
             { I_CALL },   // CALL other->GetSelfId()
              { I_CMP },
             { I_JZ },
             { I_MOV },
             { I_MOV },
             { I_CALL },   // CALL other->GetSpaceId()
              { I_CMP },     // == this->currentSpace
              { DT_OP(JMP), .inst = I_JZ },
             { I_MOV },
             { I_MOV },
             { I_CALL },   // CALL other->GetOwnerId()
              { I_CMP,
                .argf   = { 0, ARG_ADDR },
                .argsym = { 0, &SYM(Projectile_ownerId_offset) } },   // == this->ownerId
              { DT_OP(FINISH) } },
    .out  = { &SYM(Projectile_CollisionCheck) }
};

Symbol SYM(Projectile_CollisionCheck) = {
    SYMNAME("Projectile::CollisionCheck"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &Projectile_CollisionCheck_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10Projectile14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(Projectile_CollisionCheck) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(BombProjectile_CollisionCheck) = {
    SYMNAME("BombProjectile::CollisionCheck"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "14BombProjectile",
                .basecls  = "10Projectile",
                .basefunc = &SYM(Projectile_CollisionCheck) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14BombProjectile14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(BombProjectile_CollisionCheck) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(BeamWeapon_CollisionCheck) = {
    SYMNAME("BeamWeapon::CollisionCheck"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "10BeamWeapon",
                .basecls  = "10Projectile",
                .basefunc = &SYM(Projectile_CollisionCheck) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10BeamWeapon14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(BeamWeapon_CollisionCheck) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(PDSFire_CollisionCheck) = {
    SYMNAME("PDSFire::CollisionCheck"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "7PDSFire",
                .basecls  = "10Projectile",
                .basefunc = &SYM(Projectile_CollisionCheck) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7PDSFire14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(PDSFire_CollisionCheck) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(BombProjectile_SaveProjectile) = {
    SYMNAME("BombProjectile::SaveProjectile"),
    .find = { { .type     = SYMBOL_FIND_VIRTUAL,
                .cls      = "14BombProjectile",
                .basecls  = "10Projectile",
                .basefunc = &SYM(Projectile_SaveProjectile) },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14BombProjectile14SaveProjectileEi" },
             { 0 } }
};

DisasmTrace BombProjectile_SaveProjectile_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(BombProjectile_SaveProjectile),
    .ops  = { { DT_OP(SKIP), .imin = 8, .imax = 16 },
             { I_CALL, .argf = { ARG_ADDR }, .argsym = { &SYM(Projectile_SaveProjectile) } },
             { I_MOVZX, .argcap = { 0, DT_CAPTURE1 }, .argout = { 0, DT_OUT_SYM1 } },   // this->bMissed
              { I_SUB },
             { I_MOV },
             { I_MOV },
             { I_CALL, .argcap = { DT_CAPTURE2 } },   // CALL FileHelper::writeInt
              { I_MOVSS, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },   // this->explosiveDelay
              { I_MOV },
             { I_MOVSS },
             { I_CALL },   // CALL FileHelper::writeFloat
              { I_MOVZX,
                .argf   = { 0, ARG_REG },
                .argcap = { 0, DT_MATCH1 },
                .argout = { 0, DT_OUT_SYM2 } },   // this->bSuperShield
              { I_MOV },
             { I_MOV },
             { I_CALL, .argf = { ARG_MATCH }, .argcap = { DT_MATCH2 } },   // writeInt
              { DT_OP(FINISH) } },
    .out  = { &SYM(BombProjectile_bMissed_offset),   // DT_OUT_SYM1
              &SYM(BombProjectile_bSuperShield_offset) }
};

Symbol SYM(BombProjectile_bMissed_offset) = {
    SYMNAME("BombProjectile->bMissed"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &BombProjectile_SaveProjectile_trace }, { 0 } }
};

Symbol SYM(BombProjectile_bSuperShield_offset) = {
    SYMNAME("BombProjectile->bSuperShield"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &BombProjectile_SaveProjectile_trace }, { 0 } }
};

// The crystal shards that some ships shoot back. This is overloaded: the other Initialize takes the name
// of the weapon, and calls this one.
DisasmTrace ShipManager_CheckCrystalAugment_Initialize_trace = {
    .c    = DTRACE_ADDR,
    .csym = &SYM(ShipManager_CheckCrystalAugment),
    .ops  = { { DT_OP(SKIP), .imin = 100, .imax = 180 },
             { I_CALL, .argout = { DT_OUT_SYM1 } },   // CALL Projectile::Initialize
              { I_MOV },
             { I_SUB },
             { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 1 } } },   // projectile->damage.iDamage = 1
              { I_MOV,
                .argf = { 0, ARG_ADDR },
                .args = { { 0 }, { .addr = 1 } } },   // projectile->damage.crystalShard = true
              { I_MOV,
                .argf   = { ARG_ADDR, ARG_ADDR },
                .args   = { { 0 }, { .addr = 0xffffffff } },
                .argsym = { &SYM(Projectile_ownerId_offset) } },   // projectile->ownerId = -1
              { DT_OP(FINISH) } },
    .out  = { &SYM(Projectile_Initialize) }
};

Symbol SYM(Projectile_Initialize) = {
    SYMNAME("Projectile::Initialize"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &ShipManager_CheckCrystalAugment_Initialize_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10Projectile10InitializeEPK15WeaponBlueprint" },
             { 0 } }
};
FuncInfo FUNCINFO(Projectile_Initialize) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

// The other callers of Initialize don't start with two virtual calls. Drones that don't shoot have
// their own GetNextProjectile.
DisasmTrace SpaceDrone_GetNextProjectile_trace = {
    .c    = DTRACE_CALLS,
    .csym = &SYM(Projectile_Initialize),
    .mod  = DTRACE_MOD_FUNCSTART,
    .ops  = { { I_PUSH, .outip = DT_OUT_SYM1 },
             { DT_OP(SKIP), .imin = 5, .imax = 12 },
             { I_MOV,
                .argf   = { 0, ARG_REG },
                .args   = { { 0 }, { REG_ECX } },
                .argcap = { DT_CAPTURE1 } },   // the register that keeps this
              { I_SUB },
             { I_MOV, .argf = { 0, ARG_REG }, .args = { { 0 }, { REG_ECX } } },
             { I_CALL, .argf = { ARG_REG }, .args = { { REG_EAX } } },   // CALL this->PickTarget
              { I_MOV, .argf = { 0, ARG_REG }, .argcap = { 0, DT_MATCH1 } },
             { I_MOV },
             { I_CALL, .argf = { ARG_REG }, .args = { { REG_EAX } } },   // CALL this->HasTarget
              { I_TEST },
             { DT_OP(FINISH) } },
    .out  = { &SYM(SpaceDrone_GetNextProjectile) }
};

Symbol SYM(SpaceDrone_GetNextProjectile) = {
    SYMNAME("SpaceDrone::GetNextProjectile"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &SpaceDrone_GetNextProjectile_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10SpaceDrone17GetNextProjectileEv" },
             { 0 } }
};
FuncInfo FUNCINFO(SpaceDrone_GetNextProjectile) = {
    .nargs   = 1,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false } },
    .rettype = RET_INT
};
