#pragma once
#include "feature.h"
#include "subspacegame.h"

// order within the list
typedef struct InfoBlockSettings {
    int ssver;
    int ftlver;
    int fps;
    int sector;
    int seed;
} InfoBlockSettings;

void infoBlockRender(void);
