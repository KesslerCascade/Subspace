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

DECLSYM(Ship_ContainsHullBreach);
// vector<Repairable*>, the outer walls. One with damage is a breach.
DECLSYM(Ship_vOuterWalls_offset);
#define Ship_vOuterWalls(self) (&MEMBER(ftlbase, Ship, self, vector, vOuterWalls))
DECLSYM(Repairable_fDamage_offset);
#define Repairable_fDamage(self) (MEMBER(ftlbase, Repairable, self, float, fDamage))
DECLSYM(Repairable_pLoc_offset);
#define Repairable_pLoc(self) (&MEMBER(ftlbase, Repairable, self, Point, pLoc))
