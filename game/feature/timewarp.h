#pragma once
#include "ftl/commandgui.h"
#include "feature.h"
#include "subspacegame.h"

typedef struct TimeWarpSettings {
    int maxwarp;
    bool allowslowmo;
    int doubletap;
} TimeWarpSettings;

bool timeWarpBegin();
bool timeWarpIncrease();
bool timeWarpDecrease();
void timeWarpEnd();

void timeWarpRender();

float timeWarpAdjustSpeedFactor(float orig);
bool timeWarpNextStep();
// The speed factor in real time while drawing, for what shouldn't go by the time warp
float timeWarpRealSpeedFactor();
void timeWarpBeginFrame(CommandGui* gui);
