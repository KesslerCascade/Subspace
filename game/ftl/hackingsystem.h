#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

typedef int (*FUNCTYPE(HackingSystem_GetSpendDrone))(HackingSystem* self);
DECLFUNC(HackingSystem_GetSpendDrone);


// Which system it is attached to or on its way to, or NULL
DECLSYM(HackingSystem_GetCurrentSystemId);
DECLSYM(HackingSystem_currentSystem_offset);
#define HackingSystem_currentSystem(self) \
    (MEMBER(ftlbase, HackingSystem, self, ShipSystem*, currentSystem))

DECLSYM(HackingSystem_SaveState);
DECLSYM(HackingSystem_bHacking_offset);   // from launching the drone until that is destroyed
#define HackingSystem_bHacking(self) (MEMBER(ftlbase, HackingSystem, self, bool, bHacking))
DECLSYM(HackingSystem_drone_offset);
#define HackingSystem_drone(self) (&MEMBER(ftlbase, HackingSystem, self, HackingDrone, drone))

DECLSYM(HackingDrone_SaveState);
DECLSYM(HackingDrone_arrived_offset);
#define HackingDrone_arrived(self) (MEMBER(ftlbase, HackingDrone, self, bool, arrived))
