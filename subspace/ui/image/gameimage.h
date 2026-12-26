#pragma once

#include <cx/fs.h>
#include "ui/image/image.h"

/// Loads one of FTL's own pictures, cut to what isn't transparent in it
/// @param vfs The game's data
/// @param type Resource, System, Crew, Weapon or Drone
/// @param name FTL's internal name, or for weapons and drones their icon's
/// @return The picture, always with alpha, or NULL if there is none
_Ret_maybenull_ Image* gameImageLoad(VFS* vfs, strref type, strref name);
