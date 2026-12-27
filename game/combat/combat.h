#pragma once

#include "ftl/ftl.h"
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

// ---- Fight ----------------

typedef struct CombatFight {
    bool active;
    CompleteShip* enemy;   // the ship being fought
    CompleteShip* ended;   // the fight against this one is over, so it doesn't start another
    bool leaving;          // the enemy is about to jump away
} CombatFight;

extern CombatFight combatFight;

// After WorldManager::OnLoop: compares the state of the world with that of the last frame
void combatScan(WorldManager* world);

void combatReset(void);        // a run was started or loaded, or logging turned off
void combatClearLocation(void);   // the enemy and all projectiles are gone
void combatNewShip(void);      // another enemy appeared at the same beacon
void combatPlayerJump(void);
void combatGameOver(bool victory);
