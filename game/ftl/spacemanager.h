#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// FTL functions & wrappers below

extern DisasmTrace SpaceManager_SaveSpace_trace;

DECLSYM(SpaceManager_SaveSpace);
DECLSYM(SpaceManager_ClearEnvironment);

DECLSYM(SpaceManager_sunLevel_offset);
DECLSYM(SpaceManager_pulsarLevel_offset);
DECLSYM(SpaceManager_bPDS_offset);
DECLSYM(SpaceManager_asteroidGenerator_bRunning_offset);
DECLSYM(SpaceManager_bNebula_offset);
DECLSYM(SpaceManager_bStorm_offset);

#define SpaceManager_sunLevel(self)    MEMBER(ftlbase, SpaceManager, self, bool, sunLevel)
#define SpaceManager_pulsarLevel(self) MEMBER(ftlbase, SpaceManager, self, bool, pulsarLevel)
// planetary defense system, the anti-ship battery
#define SpaceManager_bPDS(self) MEMBER(ftlbase, SpaceManager, self, bool, bPDS)
#define SpaceManager_asteroids(self) \
    MEMBER(ftlbase, SpaceManager, self, bool, asteroidGenerator_bRunning)
#define SpaceManager_bNebula(self) MEMBER(ftlbase, SpaceManager, self, bool, bNebula)
#define SpaceManager_bStorm(self)  MEMBER(ftlbase, SpaceManager, self, bool, bStorm)
