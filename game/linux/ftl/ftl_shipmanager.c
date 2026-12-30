#include "ftl/shipmanager.h"

Symbol SYM(ShipManager_DamageHull) = {
    SYMNAME("ShipManager::DamageHull"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager10DamageHullEib" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageHull) = {
    .rettype = RET_INT,
    .args    = { ARG_PTR, ARG_INT, ARG_INT }
};

INITWRAP(ShipManager_GetIsJumping);
Symbol SYM(ShipManager_GetIsJumping) = {
    SYMNAME("ShipManager::GetIsJumping"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager12GetIsJumpingEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetIsJumping) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

Symbol SYM(ShipManager_ship_offset) = {
    SYMNAME("ShipManager->ship"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "ship" }, { 0 } }
};

Symbol SYM(ShipManager_bDestroyed_offset) = {
    SYMNAME("ShipManager->bDestroyed"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "bDestroyed" }, { 0 } }
};

Symbol SYM(ShipManager_currentScrap_offset) = {
    SYMNAME("ShipManager->currentScrap"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "currentScrap" }, { 0 } }
};

Symbol SYM(ShipManager_myBlueprint_offset) = {
    SYMNAME("ShipManager->myBlueprint"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "myBlueprint" }, { 0 } }
};

INITWRAP(ShipManager_GetDroneCount);
Symbol SYM(ShipManager_GetDroneCount) = {
    SYMNAME("ShipManager::GetDroneCount"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager13GetDroneCountEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetDroneCount) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(ShipManager_ModifyDroneCount) = {
    SYMNAME("ShipManager::ModifyDroneCount"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager16ModifyDroneCountEi" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_ModifyDroneCount) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT }
};

INITWRAP(ShipManager_GetMissileCount);
Symbol SYM(ShipManager_GetMissileCount) = {
    SYMNAME("ShipManager::GetMissileCount"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager15GetMissileCountEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetMissileCount) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(ShipManager_ModifyScrapCount) = {
    SYMNAME("ShipManager::ModifyScrapCount"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager16ModifyScrapCountEib" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_ModifyScrapCount) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_INT }
};

Symbol SYM(ShipManager_DamageSystem) = {
    SYMNAME("ShipManager::DamageSystem"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager12DamageSystemEi6Damage" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageSystem) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_DAMAGE }
};

Symbol SYM(ShipManager_CheckCrystalAugment) = {
    SYMNAME("ShipManager::CheckCrystalAugment"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager19CheckCrystalAugmentE6Pointf" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_CheckCrystalAugment) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_FLOAT }
};

Symbol SYM(ShipManager_vSystemList_offset) = {
    SYMNAME("ShipManager->vSystemList"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "vSystemList" }, { 0 } }
};

Symbol SYM(ShipManager_DamageCrew) = {
    SYMNAME("ShipManager::DamageCrew"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager10DamageCrewEP10CrewMember6Damage" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageCrew) = {
    .rettype = RET_BOOL,
    .args    = { ARG_PTR, ARG_PTR, ARG_DAMAGE }
};

Symbol SYM(ShipManager_SunDamage) = {
    SYMNAME("ShipManager::SunDamage"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager9SunDamageEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_SunDamage) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ShipManager_JumpLeave) = {
    SYMNAME("ShipManager::JumpLeave"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager9JumpLeaveEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_JumpLeave) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ShipManager_fuel_count_offset) = {
    SYMNAME("ShipManager->fuel_count"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "fuel_count" }, { 0 } }
};

Symbol SYM(ShipManager_DamageArea) = {
    SYMNAME("ShipManager::DamageArea"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager10DamageAreaE6Pointf6Damageb" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageArea) = {
    .rettype = RET_BOOL,
    .args    = { ARG_PTR, ARG_FLOAT, ARG_DAMAGE, ARG_INT }
};

Symbol SYM(ShipManager_DamageBeam) = {
    SYMNAME("ShipManager::DamageBeam"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager10DamageBeamE6PointfS0_6Damage" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_DamageBeam) = {
    .rettype = RET_BOOL,
    .args    = { ARG_PTR, ARG_FLOAT, ARG_FLOAT, ARG_DAMAGE }
};

INITWRAP(ShipManager_HasSystem);
Symbol SYM(ShipManager_HasSystem) = {
    SYMNAME("ShipManager::HasSystem"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager9HasSystemEi" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_HasSystem) = { .rettype = RET_BOOL, .args = { ARG_PTR, ARG_INT } };

Symbol SYM(ShipManager_AddWeapon) = {
    SYMNAME("ShipManager::AddWeapon"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager9AddWeaponEPK15WeaponBlueprinti" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_AddWeapon) = {
    .rettype = RET_INT,
    .args    = { ARG_PTR, ARG_PTR, ARG_INT }
};

Symbol SYM(ShipManager_weaponSystem_offset) = {
    SYMNAME("ShipManager->weaponSystem"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "weaponSystem" }, { 0 } }
};

Symbol SYM(ShipManager_droneSystem_offset) = {
    SYMNAME("ShipManager->droneSystem"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "droneSystem" }, { 0 } }
};

Symbol SYM(ShipManager_hostile_offset) = {
    SYMNAME("ShipManager->hostile"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "hostile" }, { 0 } }
};

Symbol SYM(ShipManager_fireSpreader_offset) = {
    SYMNAME("ShipManager->fireSpreader"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipManager", .name = "fireSpreader" }, { 0 } }
};

Symbol SYM(FireSpreader_roomCount_offset) = {
    SYMNAME("Spreader<Fire>->roomCount"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Spreader<Fire>", .name = "roomCount" }, { 0 } }
};

INITWRAP(ShipManager_GetNetDodgeFactor);
Symbol SYM(ShipManager_GetNetDodgeFactor) = {
    SYMNAME("ShipManager::GetNetDodgeFactor"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ShipManager17GetNetDodgeFactorEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetNetDodgeFactor) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(ShipManager_GetDodgeFactor) = {
    SYMNAME("ShipManager::GetDodgeFactor"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager14GetDodgeFactorEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_GetDodgeFactor) = { .rettype = RET_INT, .args = { ARG_PTR } };

Symbol SYM(ShipManager_OnLoop) = {
    SYMNAME("ShipManager::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ShipManager6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(ShipManager_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };
