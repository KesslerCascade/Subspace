#pragma once

#include "ftl/weaponsystem.h"
#include "subspacegame.h"

// Control commands that let a script drive the game without a user. Debug builds only.
//
// TestCommand  cmd     Runs a command in FTL's own console, i.e. "SCRAP 100" or "EVENT STORE"
// TestShot             Takes a screenshot at the end of the frame, answered by "Screenshot"
// TestPause    paused  Pauses or unpauses the game
// TestState            Answered by "TestState" with what can be seen of the current state

#ifdef SUBSPACE_TEST
void testDriverInit(void);   // finds the symbols, which only works before the game starts
void registerTestCmds(void);
void testWeaponFrame(WeaponSystem* ws, bool after);   // around WeaponSystem::OnLoop
#endif
