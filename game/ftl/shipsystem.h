#pragma once

#include "ftl/ftl.h"
#include "hook/function.h"

typedef void (*FUNCTYPE(ShipSystem_OnLoop))(ShipSystem* self);
DECLFUNC(ShipSystem_OnLoop);

typedef bool (*FUNCTYPE(ShipSystem_GetExploded))(ShipSystem* self);
DECLFUNC(ShipSystem_GetExploded);

// ionized, or under a strong enough hack
typedef bool (*FUNCTYPE(ShipSystem_GetLocked))(ShipSystem* self);
DECLFUNC(ShipSystem_GetLocked);
#define ShipSystem_GetLocked(self) FCALL(ftlbase, ShipSystem_GetLocked, self)

// skill level of the crew member manning the system: 0 for nobody, then 1 to 3
DECLSYM(ShipSystem_iActiveManned_offset);
#define ShipSystem_iActiveManned(sys) MEMBER(ftlbase, ShipSystem, sys, int, iActiveManned)

// powerState.second
DECLSYM(ShipSystem_level_offset);
#define ShipSystem_level(sys) MEMBER(ftlbase, ShipSystem, sys, int, level)

// this comes from Repairable::ShipObject and is always after Selectable's vtable and int,
// and ShipObject's vtable.
// NOTE: 0 is player ship, 1 is enemy ship
#define ShipSystem_iShipId(sys) (MEMBER_FIXED(ftlbase, ShipSystem, sys, int, 3 * sizeof(void*)))

DECLSYM(ShipSystem_OnRenderEffects);
DECLSYM(ShipSystem_NeedsRepairing);
DECLSYM(Repairable_GetRoomId);

DECLSYM(ShipSystem_iSystemType_offset);
#define ShipSystem_iSystemType(sys) MEMBER(ftlbase, ShipSystem, sys, int, iSystemType)

DECLSYM(ShipSystem_roomId_offset);
#define ShipSystem_roomId(sys) MEMBER(ftlbase, ShipSystem, sys, int, roomId)

DECLSYM(ShipSystem_healthState_offset);
#define ShipSystem_health(sys)    (MEMBER(ftlbase, ShipSystem, sys, int, healthState))
#define ShipSystem_maxHealth(sys) ((&MEMBER(ftlbase, ShipSystem, sys, int, healthState))[1])

// how much is locked by ion damage or after using it, or -1 while it is in use
DECLSYM(ShipSystem_iLockCount_offset);
#define ShipSystem_iLockCount(sys) MEMBER(ftlbase, ShipSystem, sys, int, iLockCount)

typedef int (*FUNCTYPE(ShipSystem_GetEffectivePower))(ShipSystem* self);
DECLFUNC(ShipSystem_GetEffectivePower);
#define ShipSystem_GetEffectivePower(self) FCALL(ftlbase, ShipSystem_GetEffectivePower, self)

// Shields

typedef struct ShieldPower {
    int layers;
    int maxLayers;
    int super;
    int maxSuper;
} ShieldPower;

DECLSYM(Shields_Save);
DECLSYM(Shields_power_offset);
#define Shields_power(sys) (&MEMBER(ftlbase, Shields, sys, ShieldPower, power))

// CloakingSystem

DECLSYM(CloakingSystem_Save);
DECLSYM(CloakingSystem_bTurnedOn_offset);
#define CloakingSystem_bTurnedOn(sys) MEMBER(ftlbase, CloakingSystem, sys, bool, bTurnedOn)

// BatterySystem

DECLSYM(BatterySystem_Ready);
DECLSYM(BatterySystem_bTurnedOn_offset);
#define BatterySystem_bTurnedOn(sys) MEMBER(ftlbase, BatterySystem, sys, bool, bTurnedOn)
