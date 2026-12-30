#pragma once

#include "ftl/weaponsystem.h"
#include "subspacegame.h"

// Control commands that let a script drive the game without a user. Debug builds only.
//
// TestCommand  cmd     Runs a command in FTL's own console, i.e. "SCRAP 100" or "EVENT STORE"
// TestShot             Takes a screenshot at the end of the frame, answered by "Screenshot"
// TestPause    paused  Pauses or unpauses the game
// TestSeed     seed    Seeds FTL's random numbers
// TestBench    steps   Runs that many steps of game logic in one frame, then pauses; answered by
//              seed    "TestBench". The seed is optional.
// TestState            Answered by "TestState" with what can be seen of the current state

#ifdef SUBSPACE_TEST
void testDriverInit(void);   // finds the symbols, which only works before the game starts
void registerTestCmds(void);
bool testBenchStep(void);   // after each step; returns whether to run another one
void testWeaponFrame(WeaponSystem* ws, bool after);   // around WeaponSystem::OnLoop
#endif
