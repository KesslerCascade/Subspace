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

// What is unlocked in a profile; all -1 if that can't be told
typedef struct ProfileInfo {
    int32 ships;          // not counting their other layouts
    int32 achievements;   // those that the game shows
} ProfileInfo;

bool profileRead(_Out_ ProfileInfo* out, _In_opt_ Buffer data);
