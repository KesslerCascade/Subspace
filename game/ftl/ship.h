#pragma once

#include "ftl/ftl.h"
#include "hook/function.h"

// FTL functions & wrappers below

typedef int (*FUNCTYPE(Ship_DamageHull))(Ship *ship, int dmg);
DECLFUNC(Ship_DamageHull);

typedef void (*FUNCTYPE(Ship_ProjectileStrike))(Ship* self, int roomId, float damage);
DECLFUNC(Ship_ProjectileStrike);

typedef bool (*FUNCTYPE(Ship_DestroyedDone))(Ship* ship);
DECLFUNC(Ship_DestroyedDone);

// The room at a position, or -1. The last argument also counts the walls of a room as a part of it.
typedef int (*FUNCTYPE(Ship_GetSelectedRoomId))(Ship* self, int x, int y, bool includeWalls);
DECLFUNC(Ship_GetSelectedRoomId);
#define Ship_GetSelectedRoomId(self, x, y, includeWalls) \
    FCALL(ftlbase, Ship_GetSelectedRoomId, self, x, y, includeWalls)

DECLSYM(Ship_hullIntegrity_offset);
#define Ship_hullIntegrity(ship)    (MEMBER(ftlbase, Ship, ship, int, hullIntegrity))
#define Ship_hullIntegrityMax(ship) ((&MEMBER(ftlbase, Ship, ship, int, hullIntegrity))[1])
