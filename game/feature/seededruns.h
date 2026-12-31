#pragma once

#include "control.h"
#include "feature.h"
#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "subspacegame.h"
#include "util/savedata.h"

typedef struct SeededRunsSettings {
    int seed;       // for the next new run, or 0 for a random one
    bool stable;    // whether new runs are stable, or ordinary ones that only start from the seed
} SeededRunsSettings;

extern SaveDataModule SeededRuns_savedata;

// Whether the current run is a stable one. It remains one if the feature is turned off.
bool seededRunActive(void);
void seededRunFormatSeed(string* out, int seed, bool stable);   // the text to show for a seed

// Adds what the main process should know to a message about a new or loaded game
void seededRunDescribe(ControlMsg* msg);

// Shows which seed the next run will have, unless it is like without Subspace
void seededRunRenderHangar(void);

// FTL's random numbers in a stable run
int32_t seededRunRandom(void);
void seededRunSetSeed(uint32_t seed);

// These are called for any run, and do nothing if it isn't a stable one

void seededRunNew(bool tutorial);
void seededRunEnd(void);
void seededRunSave(strref savefile);
void seededRunBeginLoad(strref savefile);
void seededRunEndLoad(void);

void seededRunSectorMap(StarMap* map);
void seededRunBeginSector(StarMap* map);
void seededRunLoadSector(void);   // begins one of a saved game, which has the seed
void seededRunEndSector(StarMap* map);
void seededRunLeaveSector(StarMap* map);
void seededRunSortTexts(EventGenerator* gen);

void seededRunArrive(StarMap* map, Location* loc);
void seededRunChoice(void);
void seededRunFight(void);

// From begin to end the random numbers follow from what is asked for alone, and what comes after is
// as if nothing happened

void seededRunBeginStore(void);
void seededRunInitStore(Store* store);
void seededRunBeginStoreSection(int type);
void seededRunBeginFleetBeacon(StarMap* map, Location* loc);
void seededRunBeginFleetMove(StarMap* map);
void seededRunEndFleetMove(StarMap* map);
void seededRunBeginQuest(basic_string* name);
void seededRunBeginCrewName(void);
void seededRunEndScope(void);

// An event that is made while a game loads, returns whether to end a scope afterwards
bool seededRunBeginLoadEvent(basic_string* name, int seed);
