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

// this comes from Repairable::ShipObject and is always at offset 12 in all versions.
// NOTE: 0 is player ship, 1 is enemy ship
#define ShipSystem_iShipId(sys) (MEMBER_FIXED(ftlbase, ShipSystem, sys, int, 12))