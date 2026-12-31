#pragma once

#include <cx/buffer.h>
#include <cx/string.h>

// What the first part of continue.sav says
typedef struct SaveGameInfo {
    int32 difficulty;
    int32 ships;
    int32 beacons;
    int32 scrap;
    int32 crew;
    int32 sector;
    string shipName;
    string shipType;
} SaveGameInfo;

bool savegameRead(_Out_ SaveGameInfo* out, _In_opt_ Buffer data);
void savegameDestroy(_Inout_ SaveGameInfo* info);

// How many ships are unlocked in a profile, not counting their other layouts, or -1 if that can't be told
int32 profileShips(_In_opt_ Buffer data);
