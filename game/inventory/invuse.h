#pragma once

#include <cx/string.h>
#include "ftl/types.h"
#include "inventory.h"

// Logs the first use of each of the player's weapons and drones. Projectiles that never leave the weapon
// don't count, such as those of weapon training.

// A projectile was made, but still waits for the weapon's animation.
void invUseShotQueued(Projectile* proj);

// Before each CollisionCheck of a projectile. The first one means that it has left.
void invUseShotCheck(Projectile* proj);

// A drone was powered, which also launches it if it wasn't yet.
void invUseDrone(Drone* drone);

// An item of that name is gone.
void invUseForget(InventoryType typ, strref name);

void invUseReset(void);
