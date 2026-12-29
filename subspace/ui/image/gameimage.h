#pragma once

#include "gamedata/gamedata.h"
#include "ui/image/image.h"

/// Loads one of FTL's own pictures, cut to what isn't transparent in it
/// @param data The game's data, which has to be available
/// @param type Resource, System, Crew, Weapon, Drone, Ship or Upgrade, a plain picture of a system
/// @param name FTL's internal name
/// @return The picture, always with alpha, or NULL if there is none
_Ret_maybenull_ Image* gameImageLoad(_In_ GameData* data, strref type, strref name);

/// Makes a picture smaller or larger, with the colors at the edge of what is transparent kept right
/// @param img The picture, with alpha
/// @param width New width
/// @param height New height
/// @return false if there wasn't enough memory
bool gameImageResize(_In_ Image* img, int width, int height);
