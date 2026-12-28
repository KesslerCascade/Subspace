#pragma once

#include <cx/string.h>
#include "ftl/types.h"

// Logs the first shot of each of the player's weapons. Projectiles that never leave the weapon don't count,
// such as those of weapon training.

// A projectile was made, but still waits for the weapon's animation.
void weaponUseQueued(Projectile* proj);

// Before each CollisionCheck of a projectile. The first one means that it has left.
void weaponUseCheck(Projectile* proj);

// A weapon of that name is gone.
void weaponUseForget(strref name);

void weaponUseReset(void);
