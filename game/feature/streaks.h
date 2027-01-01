#pragma once

#include "feature.h"
#include "ftl/ftl.h"
#include "subspacegame.h"

typedef struct StreaksSettings {
    string hangar;       // what the hangar says about the streak, or nothing
    string hangarship;   // FTL's name of the ship that should be next, if there is one
} StreaksSettings;

// Shows the streak and the next ship, in another color while a different one is selected
void streaksRenderHangar(ShipBuilder* sb);
