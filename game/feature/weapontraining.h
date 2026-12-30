#pragma once

#include "feature.h"
#include "ftl/weaponsystem.h"
#include "subspacegame.h"

void weaponTrainingToggle();
void weaponTrainingReset();   // forget about it, for when there is another ship
void weaponTrainingBeginFrame(WeaponSystem* weapons);   // before WeaponSystem::OnLoop
void weaponTrainingEndFrame(WeaponSystem* weapons);     // and after
void weaponTrainingRender();
