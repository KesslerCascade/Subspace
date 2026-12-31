#include "ftl/projectile.h"

Symbol SYM(Projectile_ownerId_offset) = {
    SYMNAME("Projectile->ownerId"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Projectile", .name = "ownerId" }, { 0 } }
};

Symbol SYM(Projectile_selfId_offset) = {
    SYMNAME("Projectile->selfId"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Projectile", .name = "selfId" }, { 0 } }
};

Symbol SYM(Projectile_missed_offset) = {
    SYMNAME("Projectile->missed"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Projectile", .name = "missed" }, { 0 } }
};

Symbol SYM(Projectile_startedDeath_offset) = {
    SYMNAME("Projectile->startedDeath"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Projectile", .name = "startedDeath" }, { 0 } }
};

Symbol SYM(Projectile_damage_offset) = {
    SYMNAME("Projectile->damage"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Projectile", .name = "damage" }, { 0 } }
};

Symbol SYM(Projectile_CollisionCheck) = {
    SYMNAME("Projectile::CollisionCheck"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10Projectile14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(Projectile_CollisionCheck) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(BombProjectile_CollisionCheck) = {
    SYMNAME("BombProjectile::CollisionCheck"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN14BombProjectile14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(BombProjectile_CollisionCheck) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(BeamWeapon_CollisionCheck) = {
    SYMNAME("BeamWeapon::CollisionCheck"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10BeamWeapon14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(BeamWeapon_CollisionCheck) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(PDSFire_CollisionCheck) = {
    SYMNAME("PDSFire::CollisionCheck"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN7PDSFire14CollisionCheckEP11Collideable" },
             { 0 } }
};
FuncInfo FUNCINFO(PDSFire_CollisionCheck) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_PTR } };

Symbol SYM(BombProjectile_bMissed_offset) = {
    SYMNAME("BombProjectile->bMissed"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "BombProjectile", .name = "bMissed" }, { 0 } }
};

Symbol SYM(BombProjectile_bSuperShield_offset) = {
    SYMNAME("BombProjectile->bSuperShield"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "BombProjectile",
                .name = "bSuperShield" },
             { 0 } }
};

Symbol SYM(Projectile_Initialize) = {
    SYMNAME("Projectile::Initialize"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10Projectile10InitializeEPK15WeaponBlueprint" },
             { 0 } }
};
FuncInfo FUNCINFO(Projectile_Initialize) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_PTR } };

Symbol SYM(SpaceDrone_GetNextProjectile) = {
    SYMNAME("SpaceDrone::GetNextProjectile"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10SpaceDrone17GetNextProjectileEv" },
             { 0 } }
};
FuncInfo FUNCINFO(SpaceDrone_GetNextProjectile) = { .rettype = RET_PTR, .args = { ARG_PTR } };
