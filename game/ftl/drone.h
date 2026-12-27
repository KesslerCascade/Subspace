#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// FTL functions & wrappers below

DECLSYM(Drone_blueprint_offset);
#define Drone_blueprint(drone) \
    (MEMBER(ftlbase, Drone, drone, DroneBlueprint*, blueprint))


DECLSYM(Drone_SetDestroyed);
DECLSYM(Drone_bDead_offset);
#define Drone_bDead(drone) (MEMBER(ftlbase, Drone, drone, bool, bDead))

DECLSYM(SpaceDrone_GetSpeed);
DECLSYM(Drone_powered_offset);
#define Drone_powered(drone) (MEMBER(ftlbase, Drone, drone, bool, powered))
DECLSYM(Drone_deployed_offset);
#define Drone_deployed(drone) (MEMBER(ftlbase, Drone, drone, bool, deployed))
