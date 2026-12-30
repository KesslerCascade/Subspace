#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

extern DisasmTrace StarMap_OnRender_sector_title_trace;
extern DisasmTrace StarMap_NewGame_trace;
extern DisasmTrace StarMap_NewGame_START_GAME_trace;
extern DisasmTrace StarMap_GenerateMap_Rock_Crystal_Beacon_trace;
extern DisasmTrace StarMap_GenerateMap_Clear_trace;
extern DisasmTrace StarMap_GetNewLocation_trace;

// FTL functions & wrappers below

typedef void (*FUNCTYPE(StarMap_StartSecretSector))(StarMap* self);
DECLFUNC(StarMap_StartSecretSector);

typedef void (*FUNCTYPE(StarMap_RenderSectorName))(StarMap* self, Sector* sector, GL_Color color);
DECLFUNC(StarMap_RenderSectorName);

typedef Location* (*FUNCTYPE(StarMap_NewGame))(StarMap* self, bool tutorial);
DECLFUNC(StarMap_NewGame);

typedef void (*FUNCTYPE(StarMap_GenerateSectorMap))(StarMap* self);
DECLFUNC(StarMap_GenerateSectorMap);

typedef Location* (*FUNCTYPE(StarMap_GenerateMap))(StarMap* self, bool bTutorial, bool useOldSeed);
DECLFUNC(StarMap_GenerateMap);

typedef void (*FUNCTYPE(StarMap_DeleteMap))(StarMap* self);
DECLFUNC(StarMap_DeleteMap);

typedef void (*FUNCTYPE(StarMap_GenerateEvents))(StarMap* self, bool bTutorial);
DECLFUNC(StarMap_GenerateEvents);

typedef bool (*FUNCTYPE(StarMap_CheckGameOver))(StarMap* self);
DECLFUNC(StarMap_CheckGameOver);
#define StarMap_CheckGameOver(map) FCALL(ftlbase, StarMap_CheckGameOver, map)

typedef Location* (*FUNCTYPE(StarMap_GetNewLocation))(StarMap* self);
DECLFUNC(StarMap_GetNewLocation);

typedef Location* (*FUNCTYPE(StarMap_GetWaitLocation))(StarMap* self);
DECLFUNC(StarMap_GetWaitLocation);

typedef void (*FUNCTYPE(StarMap_UpdateDangerZone))(StarMap* self);
DECLFUNC(StarMap_UpdateDangerZone);

typedef void (*FUNCTYPE(StarMap_TurnIntoFleetLocation))(StarMap* self, Location* loc);
DECLFUNC(StarMap_TurnIntoFleetLocation);

// The string is a copy that belongs to the caller
// Returns whether the quest is on the current map; if not, it is for the next sector
typedef bool (*FUNCTYPE(StarMap_AddQuest))(StarMap* self, basic_string* name, bool force);
DECLFUNC(StarMap_AddQuest);

typedef void (*FUNCTYPE(StarMap_AdvanceWorldLevel))(StarMap* self);
DECLFUNC(StarMap_AdvanceWorldLevel);

DECLSYM(StarMap_bSecretSector_offset);
DECLSYM(StarMap_currentSector_offset);
DECLSYM(StarMap_secretSector_offset);
DECLSYM(StarMap_sectorMapSeed_offset);
DECLSYM(StarMap_currentSectorSeed_offset);
DECLSYM(StarMap_worldLevel_offset);
DECLSYM(StarMap_locations_offset);
DECLSYM(StarMap_waiting_running_offset);

#define StarMap_worldLevel(starmap)    (*(&MEMBER(ftlbase, StarMap, starmap, int, worldLevel)))
#define StarMap_locations(starmap)     (&MEMBER(ftlbase, StarMap, starmap, vector, locations))
#define StarMap_bSecretSector(starmap) (*(&MEMBER(ftlbase, StarMap, starmap, bool, bSecretSector)))
#define StarMap_currentSector(starmap) *(&MEMBER(ftlbase, StarMap, starmap, Sector*, currentSector))
#define StarMap_sectorMapSeed(starmap) *(&MEMBER(ftlbase, StarMap, starmap, int, sectorMapSeed))
#define StarMap_currentSectorSeed(starmap) \
    *(&MEMBER(ftlbase, StarMap, starmap, int, currentSectorSeed))

// actually inside the AnimationTracker
#define StarMap_waiting_running(starmap) \
    (*(&MEMBER(ftlbase, StarMap, starmap, bool, waiting_running)))

DECLSYM(Sector_description_type_offset);
#define Sector_description_type(sector) \
    (&MEMBER(ftlbase, Sector, sector, basic_string, description_type))

DECLSYM(Sector_description_shortName_offset);
#define Sector_description_shortName(sector) \
    (&MEMBER(ftlbase, Sector, sector, TextString, description_shortName))
