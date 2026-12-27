#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// FTL functions & wrappers below

// Gives a projectile the damage and the looks of a weapon. Everything that shoots uses it.
typedef void (*FUNCTYPE(Projectile_Initialize))(Projectile* self, WeaponBlueprint* blueprint);
DECLFUNC(Projectile_Initialize);

// Called for each projectile and everything it could hit, in every frame. Bombs, beams and the shots
// of the anti-ship battery have their own.
typedef void (*FUNCTYPE(Projectile_CollisionCheck))(Projectile* self, Collideable* other);
DECLFUNC(Projectile_CollisionCheck);
typedef void (*FUNCTYPE(BombProjectile_CollisionCheck))(Projectile* self, Collideable* other);
DECLFUNC(BombProjectile_CollisionCheck);
typedef void (*FUNCTYPE(BeamWeapon_CollisionCheck))(Projectile* self, Collideable* other);
DECLFUNC(BeamWeapon_CollisionCheck);
typedef void (*FUNCTYPE(PDSFire_CollisionCheck))(Projectile* self, Collideable* other);
DECLFUNC(PDSFire_CollisionCheck);

typedef Projectile* (*FUNCTYPE(SpaceDrone_GetNextProjectile))(SpaceDrone* self);
DECLFUNC(SpaceDrone_GetNextProjectile);

// only for finding the members below
DECLSYM(Projectile_SaveProjectile);
DECLSYM(BombProjectile_SaveProjectile);

DECLSYM(Projectile_ownerId_offset);
DECLSYM(Projectile_selfId_offset);
DECLSYM(Projectile_damage_offset);
DECLSYM(Projectile_missed_offset);
DECLSYM(Projectile_hitTarget_offset);
DECLSYM(Projectile_startedDeath_offset);
DECLSYM(BombProjectile_bMissed_offset);
DECLSYM(BombProjectile_bSuperShield_offset);

// the ship it came from, or -1
#define Projectile_ownerId(self) MEMBER(ftlbase, Projectile, self, int, ownerId)
#define Projectile_selfId(self)  MEMBER(ftlbase, Projectile, self, int, selfId)
#define Projectile_damage(self)  (&MEMBER(ftlbase, Projectile, self, Damage, damage))
#define Projectile_missed(self)  MEMBER(ftlbase, Projectile, self, bool, missed)
// a shield or a ship, but not what it does if it hits something in space
#define Projectile_hitTarget(self) MEMBER(ftlbase, Projectile, self, bool, hitTarget)
// set when it blows up, for one frame
#define Projectile_startedDeath(self) MEMBER(ftlbase, Projectile, self, bool, startedDeath)
// a bomb dodged by the room it is in
#define BombProjectile_bMissed(self) MEMBER(ftlbase, BombProjectile, self, bool, bMissed)
// a bomb stopped by a super shield
#define BombProjectile_bSuperShield(self) MEMBER(ftlbase, BombProjectile, self, bool, bSuperShield)
