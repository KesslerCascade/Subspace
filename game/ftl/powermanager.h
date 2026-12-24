#pragma once

#include "ftl/ftl.h"
#include "hook/function.h"

// FTL functions & wrappers below

typedef int (*FUNCTYPE(PowerManager_RestartAll))();
DECLFUNC(PowerManager_RestartAll);
#define PowerManager_RestartAll() FCALL(ftlbase, PowerManager_RestartAll)

typedef PowerManager* (*FUNCTYPE(PowerManager_GetPowerManager))(int shipId);
DECLFUNC(PowerManager_GetPowerManager);
#define PowerManager_GetPowerManager(shipId) FCALL(ftlbase, PowerManager_GetPowerManager, shipId)

// currentPower.second, the level of the reactor
DECLSYM(PowerManager_maxPower_offset);
#define PowerManager_maxPower(pm) MEMBER(ftlbase, PowerManager, pm, int, maxPower)
