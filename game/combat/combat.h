#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "logentspec.h"
#include "subspacegame.h"

// The combat log. Hooks and the scan of both ships add entries during a frame, and at its end they are
// sent together in one CombatLog message.

enum COMBAT_SHIP_ENUM { COMBAT_PLAYER = 0, COMBAT_ENEMY = 1 };

// ---- Batch ----------------

// Whether anything should be logged now. It is only updated once a frame, by combatScan.
extern bool combatLogging;

// Adds an entry, with the parameters its spec has. Strings are strref, and may be NULL.
void combatAdd(LogEntSpec* spec, ...);
void combatFlush(void);

// Which of them this is
int combatShip(Ship* ship);

// ---- Fight ----------------

typedef struct CombatFight {
    bool active;
    CompleteShip* enemy;   // the ship being fought
    CompleteShip* ended;   // the fight against this one is over, so it doesn't start another
} CombatFight;

extern CombatFight combatFight;

// After WorldManager::OnLoop: compares the state of the world with that of the last frame
void combatScan(WorldManager* world);

void combatReset(void);           // a run was started or loaded, or logging turned off
void combatClearLocation(void);   // the enemy and all projectiles are gone
void combatNewShip(void);         // another enemy appeared at the same beacon
void combatJump(bool player);     // the player or else the enemy is leaving
void combatGameOver(bool victory);

// ---- Shots ----------------

enum SHOT_FROM_ENUM {
    SHOT_FROM_NONE,
    SHOT_FROM_WEAPON,
    SHOT_FROM_ARTILLERY,
    SHOT_FROM_DRONE,
    SHOT_FROM_CRYSTAL
};

enum SHOTCLASS_ENUM { SHOT_PROJECTILE, SHOT_BOMB, SHOT_BEAM, SHOT_BATTERY };

// Around what calls Projectile::Initialize. The origin is a ProjectileFactory for SHOT_FROM_WEAPON and the
// ShipManager for SHOT_FROM_CRYSTAL.
void shotFrom(int source, void* origin);
void shotInit(Projectile* proj, WeaponBlueprint* blueprint);
ProjectileFactory* shotWeapon(void);   // the weapon that is making projectiles now, or NULL

// Around CollisionCheck. Whatever is damaged in between was damaged by that projectile.
void shotCheckBegin(Projectile* proj, int shotclass, Collideable* other);
void shotCheckEnd(void);
void shotDamagesArea(Ship* ship, Pointf location);
void shotDamaged(bool hit);   // what DamageArea or DamageBeam returned

// FTL rolls whether the ship dodges the projectile being checked
void shotRoll(ShipManager* target, int evasion);
extern bool shotSeesRolls;   // that is hooked in this version of FTL

// The source of damage in the run log for the projectile being checked, or NULL if there is none
strref shotDamageSource(void);
int shotCurrent(void);   // and its number, or 0

void shotsScan(void);   // once a frame, after all projectiles were checked
void shotsReset(void);

// ---- Damage ----------------

// Around everything that damages a ship. What is nested adds up to one Hit entry.
void damageBegin(Ship* ship);
void damageEnd(void);

// Around ShipManager::DamageSystem
void damageSystemBegin(ShipManager* mgr, int room);
void damageSystemEnd(void);

// ---- State ----------------

// The parts of the state that can be read in this version of FTL
enum COMBAT_SCAN_ENUM {
    SCAN_SHIELDS  = 0x0001,
    SCAN_POWER    = 0x0002,
    SCAN_CLOAK    = 0x0004,
    SCAN_BATTERY  = 0x0008,
    SCAN_HACKING  = 0x0010,
    SCAN_DRONES   = 0x0020,
    SCAN_FIRES    = 0x0040,
    SCAN_BREACHES = 0x0080,
    SCAN_CREW     = 0x0100,
};
extern int combatScans;

// Compares both ships with what they were like in the last frame. The enemy is NULL outside of a fight.
void stateScan(ShipManager* player, ShipManager* enemy);
void stateSnapshot(void);   // the next scan logs everything
void stateHullHit(int ship, int hull);   // so much of it is in the log already
void stateReset(void);

// The same for the crew of both, wherever they are
void crewStateScan(void);
void crewStateGameOver(void);      // logs the death of those who are still dying
void crewStateSnapshot(void);
void crewStateForgetEnemy(void);   // new ones can be at the same addresses
void crewStateReset(void);

// Around ShipManager::DamageCrew
void crewHitBegin(CrewMember* member);
void crewHitEnd(void);
