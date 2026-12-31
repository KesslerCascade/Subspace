#include "seededruns.h"

#include <cx/format.h>
#include <cx/math/pcg.h>

#include <stddef.h>
#include "control.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/eventgenerator.h"
#include "ftl/filehelper.h"
#include "ftl/graphics/colors.h"
#include "ftl/graphics/csurface.h"
#include "ftl/graphics/freetype.h"
#include "ftl/location.h"
#include "ftl/misc.h"
#include "ftl/settings.h"
#include "ftl/starmap.h"
#include "ftl/storebox.h"
#include "ftl/worldmanager.h"
#include "lang.h"
#include "log/gamelog.h"
#include "patch/patchlist.h"

// In a stable run, everything that comes from random numbers follows from the seed of the run and
// from where it happens, not from what was done before.
//
// The game has only one generator, and particles, animations and fights use it all the time. So it
// is seeded again wherever something of the run is made. FTL does that by itself for the sector map
// and for enemy ships.
//
// The numbers in here, and the order of the arguments of seedFor, must never change: they are what
// a seed means.

typedef enum SeedFor {
    SEED_SECTOR = 1,
    SEED_LEAVE,
    SEED_ARRIVE,
    SEED_CHOICE,
    SEED_FIGHT,
    SEED_STORE,
    SEED_STORE_SECTION,
    SEED_FLEET_BEACON,
    SEED_FLEET_MOVE,
    SEED_QUEST,
} SeedFor;

// This is saved, so add members only at the end
typedef struct SeededRun {
    uint32_t stable;
    uint32_t seed;
    uint64_t id;         // tells apart runs with the same seed
    PcgState rng;
    int32_t beacon;      // index of the current beacon
    int32_t visits;      // number of times that it was visited
    int32_t waits;       // number of times that the player waited there
    int32_t choices;     // number of events since arriving or waiting
} SeededRun;

#define MAX_SCOPE 8

#define HANGAR_FONT 13
#define HANGAR_X    958
#define HANGAR_Y    18

static SeededRun run;
static SeededRun loaded;

static PcgState outer[MAX_SCOPE];   // the generator outside of each scope
static int scope;
static bool makingSector;
static bool waiting;
static bool ftlSeeded;   // FTL's own generator started from the seed of a run

static uint64_t mix(uint64_t h, uint32_t val)
{
    // the finalizer of SplitMix64
    h = (h ^ val) + 0x9e3779b97f4a7c15ULL;
    h = (h ^ (h >> 30)) * 0xbf58476d1ce4e5b9ULL;
    h = (h ^ (h >> 27)) * 0x94d049bb133111ebULL;
    return h ^ (h >> 31);
}

static uint32_t seedFor(SeedFor what, uint32_t from, uint32_t a, uint32_t b, uint32_t c)
{
    uint64_t h = mix(what, from);
    h          = mix(h, a);
    h          = mix(h, b);
    h          = mix(h, c);
    return (uint32_t)(h >> 33);   // as many bits as FTL's own seeds
}

static uint32_t hashName(basic_string* name)
{
    // FNV-1a
    uint32_t h = 0x811c9dc5;
    for (unsigned long i = 0; name && i < name->len; i++)
        h = (h ^ (uint8_t)name->buf[i]) * 0x01000193;
    return h;
}

// All of the run's content below the sector comes from the sector's own seed
static uint32_t sectorSeed(void)
{
    WorldManager* world = theApp ? CApp_world(theApp) : NULL;
    StarMap* map        = world ? WorldManager_starMap(world) : NULL;
    return map ? StarMap_currentSectorSeed(map) : 0;
}

static uint32_t beaconSeed(SeedFor what)
{
    return seedFor(what, sectorSeed(), run.beacon, run.visits, run.waits << 16 | run.choices);
}

static int beaconIndex(StarMap* map, Location* loc)
{
    vector* locs = StarMap_locations(map);
    Location** l = locs->start;
    for (int i = 0; l != locs->finish; i++, l++) {
        if (*l == loc)
            return i;
    }
    return -1;
}

static void beginScope(uint32_t seed)
{
    if (scope < MAX_SCOPE)
        outer[scope] = run.rng;
    scope++;
    seededRunSetSeed(seed);
}

void seededRunEndScope(void)
{
    if (!run.stable || scope == 0)
        return;

    scope--;
    if (scope < MAX_SCOPE)
        run.rng = outer[scope];
}

// ---- The generator ----------------

bool seededRunActive(void)
{
    return run.stable;
}

int32_t seededRunRandom(void)
{
    return pcgRandom(&run.rng) >> 1;
}

void seededRunSetSeed(uint32_t seed)
{
    pcgSeed(&run.rng, seed, run.seed);
}

// ---- The run ----------------

static void reset(void)
{
    memset(&run, 0, sizeof(run));
    scope        = 0;
    makingSector = false;
    waiting      = false;
}

void seededRunNew(bool tutorial)
{
    SeededRunsSettings* settings = SeededRuns_feature.settings;

    PcgState gen;
    pcgAutoSeed(&gen);

    reset();
    if (ftlSeeded) {
        // or this run would follow from the seed of the last one
        ftlSeeded = false;
        srandom32(pcgRandom(&gen));
    }
    if (!SeededRuns_feature.enabled || tutorial)
        return;

    run.seed = settings->seed;
    if (!settings->stable)
        return;

    // as many bits as FTL's own seeds
    while (run.seed == 0) run.seed = pcgRandom(&gen) >> 1;

    run.id     = pcgRandom64(&gen);
    run.stable = true;
    seededRunSetSeed(run.seed);
}

void seededRunEnd(void)
{
    reset();
}

void seededRunDescribe(ControlMsg* msg)
{
    cfieldSet(msg, _S"stableid", int64, (int64_t)run.id);
    cfieldSet(msg, _S"ae", bool, Settings_GetDlcEnabled());
}

void seededRunFormatSeed(string* out, int seed, bool stable)
{
    string num = 0;
    strFormat(&num, _S"${string}${int}", stvar(strref, stable ? _S"S-" : NULL), stvar(int32, seed));
    strFormat(out, langGet(_S"game_seed", _S"Seed: ${string}"), stvar(string, num));
    strDestroy(&num);
}

void seededRunRenderHangar(void)
{
    SeededRunsSettings* settings = SeededRuns_feature.settings;
    if (!SeededRuns_feature.enabled || (settings->seed == 0 && !settings->stable))
        return;

    string line = 0;
    if (settings->seed == 0)
        strDup(&line, langGet(_S"game_seed_random", _S"Seed: Random (S)"));
    else
        seededRunFormatSeed(&line, settings->seed, settings->stable);

    // left of the difficulty, where no tooltip covers it
    GL_Color color = { 1, 0.86f, 0.67f, 1 };
    basic_string text;
    basic_string_set_str(&text, line);
    strDestroy(&line);
    CSurface_GL_SetColor(color);
    easy_printRightAlign(HANGAR_FONT, HANGAR_X, HANGAR_Y, &text);
    basic_string_destroy(&text);
    CSurface_GL_SetColor(COLOR_WHITE);
}

void seededRunSave(strref savefile)
{
    if (SeededRuns_feature.available)
        saveDataWrite(savefile);
}

void seededRunBeginLoad(strref savefile)
{
    reset();
    memset(&loaded, 0, sizeof(loaded));
    if (!SeededRuns_feature.available)
        return;

    // A game that was saved without Subspace has a map from FTL's own random numbers, so it has to
    // continue as an ordinary run
    if (saveDataLoad(savefile) == SAVEDATA_CHANGED)
        logStr(Warn, _S"The saved game was changed without Subspace, so it can't be a stable run");
    run = loaded;
}

void seededRunEndLoad(void)
{
    // everything was made again along the way, which used random numbers
    if (run.stable) {
        reset();
        run = loaded;
    }
}

static bool seededRun_Save(void)
{
    loaded = run;
    return run.stable;
}

static void seededRun_Load(void)
{
    // PCG needs an odd number here
    if (!(loaded.rng.inc & 1))
        loaded.stable = false;
}

SaveDataModule SeededRuns_savedata = { .id   = 0x44454553,   // SEED
                                       .size = sizeof(SeededRun),
                                       .data = &loaded,
                                       .save = seededRun_Save,
                                       .load = seededRun_Load };

// ---- Sectors ----------------

void seededRunSectorMap(StarMap* map)
{
    if (!gc.creatingGame || run.seed == 0)
        return;

    StarMap_sectorMapSeed(map) = run.seed;
    if (run.stable) {
        seededRunSetSeed(run.seed);
    } else {
        ftlSeeded = true;
        srandom32(run.seed);
    }
}

void seededRunBeginSector(StarMap* map)
{
    makingSector = true;

    // The first random number is the seed of the sector, or it is loaded from a saved game. The
    // secret sector has the same number as the one before it.
    if (run.stable)
        seededRunSetSeed(seedFor(SEED_SECTOR,
                                 run.seed,
                                 StarMap_worldLevel(map),
                                 StarMap_bSecretSector(map),
                                 0));
}

void seededRunEndSector(StarMap* map)
{
    makingSector = false;
}

void seededRunLeaveSector(StarMap* map)
{
    // the way out of the secret sector is random
    if (run.stable)
        seededRunSetSeed(seedFor(SEED_LEAVE, run.seed, StarMap_worldLevel(map), 0, 0));
}

static int compareStrings(basic_string* a, basic_string* b)
{
    int ret = memcmp(a->buf, b->buf, min(a->len, b->len));
    return ret ? ret : (int)a->len - (int)b->len;
}

static int compareTexts(EventText* a, EventText* b)
{
    int ret = compareStrings(&a->text.data, &b->text.data);
    ret     = ret ? ret : compareStrings(&a->planet, &b->planet);
    return ret ? ret : compareStrings(&a->back, &b->back);
}

static void swapStrings(basic_string* a, basic_string* b)
{
    basic_string tmp = *a;
    *a               = *b;
    *b               = tmp;

    // short ones are in the structure itself
    if (a->buf == b->stackbuf)
        a->buf = a->stackbuf;
    if (b->buf == a->stackbuf)
        b->buf = b->stackbuf;
}

void seededRunSortTexts(EventGenerator* gen)
{
    if (!run.stable)
        return;

    // The texts of events, and the backdrops that come with them, are dealt from lists. Those that
    // were used go back to the start of the list for the next sector, which leaves it in an order
    // that depends on everything since FTL was started.
    for (EventTextNode* node = EventGenerator_textLists(gen)->first; node; node = node->next) {
        EventText* start = node->texts.start;
        for (EventText* i = start; i != node->texts.finish; i++) {
            for (EventText* t = i; t != start && compareTexts(t - 1, t) > 0; t--) {
                bool literal          = t->text.isLiteral;
                t->text.isLiteral     = t[-1].text.isLiteral;
                t[-1].text.isLiteral  = literal;
                swapStrings(&t->text.data, &t[-1].text.data);
                swapStrings(&t->planet, &t[-1].planet);
                swapStrings(&t->back, &t[-1].back);
            }
        }
    }
}

// ---- Beacons ----------------

void seededRunArrive(StarMap* map, Location* loc)
{
    if (!run.stable || !loc)
        return;

    int beacon = beaconIndex(map, loc);
    int visits = Location_visited(loc);
    if (beacon != run.beacon || visits != run.visits)
        run.waits = 0;
    run.beacon  = beacon;
    run.visits  = visits;
    run.choices = 0;
    seededRunSetSeed(beaconSeed(SEED_ARRIVE));
}

void seededRunChoice(void)
{
    if (!run.stable)
        return;

    run.choices++;
    seededRunSetSeed(beaconSeed(SEED_CHOICE));
}

void seededRunFight(void)
{
    // An event uses more or fewer random numbers depending on the ship. After this the fight starts
    // the same anyway.
    if (run.stable)
        seededRunSetSeed(beaconSeed(SEED_FIGHT));
}

void seededRunBeginStore(void)
{
    if (run.stable)
        beginScope(seedFor(SEED_STORE, sectorSeed(), run.beacon, 0, 0));
}

void seededRunInitStore(Store* store)
{
    // FTL compares each new section with all of the others, also with those it hasn't set yet. What
    // they happen to hold is in memory from before, and decides what the store sells.
    if (run.stable) {
        for (int i = 0; i < STORE_SECTIONS; i++) Store_types(store)[i] = STORE_SECTION_NONE;
    }
}

void seededRunBeginStoreSection(int type)
{
    // what one section has depends on the ship, and it must not affect the next one
    if (run.stable)
        beginScope(seedFor(SEED_STORE_SECTION, sectorSeed(), run.beacon, type, 0));
}

// ---- The fleet ----------------

void seededRunBeginFleetBeacon(StarMap* map, Location* loc)
{
    if (run.stable)
        beginScope(seedFor(SEED_FLEET_BEACON,
                           StarMap_currentSectorSeed(map),
                           beaconIndex(map, loc),
                           0,
                           0));
}

void seededRunBeginFleetMove(StarMap* map)
{
    if (!run.stable)
        return;

    // This runs every frame while the player waits. At the end of it, it may make the next event.
    if (StarMap_waiting_running(map) && !waiting)
        run.waits++;

    beginScope(seedFor(SEED_FLEET_MOVE, sectorSeed(), run.beacon, run.visits, run.waits));
}

void seededRunEndFleetMove(StarMap* map)
{
    // It isn't called again after the wait, so this has to notice the end
    waiting = StarMap_waiting_running(map);
    seededRunEndScope();
}

// ---- Events ----------------

void seededRunBeginQuest(basic_string* name)
{
    if (run.stable)
        beginScope(seedFor(SEED_QUEST, sectorSeed(), hashName(name), 0, 0));
}

static bool startsWith(basic_string* name, const char* prefix)
{
    size_t len = strlen(prefix);
    return name->len >= len && !memcmp(name->buf, prefix, len);
}

bool seededRunBeginLoadEvent(basic_string* name, int seed)
{
    // The events of quests are made again when a game loads. AddQuest starts with this, so it is
    // the same event.
    if (!run.stable || !gc.loadingGame || makingSector || scope > 0 || seed != -1)
        return false;

    // So is the one from waiting without fuel, but FTL has saved a seed for that and just set it
    if (startsWith(name, "NO_FUEL") || startsWith(name, "FUEL_ESCAPE"))
        return false;

    seededRunBeginQuest(name);
    return true;
}

void seededRunBeginCrewName(void)
{
    // It tries again if someone on board has the name already. That must not affect what comes
    // after.
    if (run.stable)
        beginScope(seededRunRandom());
}

// ---- Patching ----------------

Patch* SeededRuns_patches[] = { &patch_BlueprintManager_GetUnusedCrewName,
                                &patch_CommandGui_CreateNewStore,
                                &patch_EventGenerator_Clear,
                                &patch_EventGenerator_GetBaseEvent,
                                &patch_FileHelper_deleteFile,
                                &patch_MainMenu_Open,
                                &patch_Misc_random32,
                                &patch_ShipBuilder_OnRender,
                                &patch_StarMap_AddQuest,
                                &patch_StarMap_AdvanceWorldLevel,
                                &patch_StarMap_GenerateMap,
                                &patch_StarMap_GenerateSectorMap,
                                &patch_StarMap_TurnIntoFleetLocation,
                                &patch_StarMap_UpdateDangerZone,
                                &patch_Store_CreateStoreBoxes,
                                &patch_Store_OnInit,
                                &patch_WorldManager_CreateLocation,
                                &patch_WorldManager_CreateNewGame,
                                &patch_WorldManager_LoadGame,
                                &patch_WorldManager_SaveGame,
                                &patch_WorldManager_UpdateLocation,
                                0 };

FeatureSettingsSpec SeededRuns_spec = {
    .size = sizeof(SeededRunsSettings),
    .ent  = { { .name = _S"seed", .type = CF_INT, .off = offsetof(SeededRunsSettings, seed) },
             { .name = _S"stable", .type = CF_BOOL, .off = offsetof(SeededRunsSettings, stable) },
             { 0 } }
};

SubspaceFeature SeededRuns_feature = {
    .name            = _S"SeededRuns",
    .settingsspec    = &SeededRuns_spec,
    .requiredPatches = SeededRuns_patches,
    .requiredSymbols = { &SYM(CApp_world_offset),
                        &SYM(CSurface_GL_SetColor),
                        &SYM(EventGenerator_textLists_offset),
                        &SYM(FileHelper_getSaveFile),
                        &SYM(freetype_easy_printRightAlign),
                        &SYM(Location_visited_offset),
                        &SYM(StarMap_bSecretSector_offset),
                        &SYM(StarMap_currentSectorSeed_offset),
                        &SYM(StarMap_locations_offset),
                        &SYM(StarMap_sectorMapSeed_offset),
                        &SYM(StarMap_waiting_running_offset),
                        &SYM(StarMap_worldLevel_offset),
                        &SYM(Store_types_offset),
                        &SYM(WorldManager_starMap_offset),
                        0 }
};
