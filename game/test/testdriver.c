#include "testdriver.h"

#ifdef SUBSPACE_TEST

#include "control/controlclient.h"
#include "ftl/capp.h"
#include "ftl/cfps.h"
#include "ftl/commandgui.h"
#include "ftl/completeship.h"
#include "ftl/location.h"
#include "ftl/misc.h"
#include "ftl/projectilefactory.h"
#include "ftl/scorekeeper.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "ftl/starmap.h"
#include "ftl/stdlib.h"
#include "ftl/weaponsystem.h"
#include "ftl/worldmanager.h"
#include "feature/seededruns.h"
#include "input/keybinds.h"
#include "win32/msvcrt_overrides.h"
#include "control.h"

static CommandGui* gameGui(void)
{
    // the console commands need a ship
    CommandGui* gui = theApp ? CApp_gui(theApp) : NULL;
    return gui && CommandGui_ship(gui) ? gui : NULL;
}

static void cmdTestCommand(ControlMsg* msg, hashtable fields)
{
    CommandGui* gui = gameGui();
    bool ok         = gui && SYM(CommandGui_RunCommand).resolved;

    if (ok) {
        basic_string cmd;
        basic_string_set_str(&cmd, cfieldString(fields, _S"cmd"));
        CommandGui_RunCommand(gui, &cmd);
        basic_string_destroy(&cmd);
    }

    ControlMsg* rmsg = controlMsgCreate(_S"TestCommand");
    cfieldSet(rmsg, _S"ok", bool, ok);
    controlClientQueue(rmsg);
}

static void cmdTestShot(ControlMsg* msg, hashtable fields)
{
    gs.screenshotNow = true;
}

static void cmdTestPause(ControlMsg* msg, hashtable fields)
{
    CommandGui* gui = gameGui();
    bool paused     = false;
    if (gui && cfieldVal(bool, fields, _S"paused", &paused))
        CommandGui_SetPaused(gui, paused, false);
}

// ---- Benchmark ----------------

static int benchSteps, benchDone;
static int64 benchStart;

static void seedRandom(hashtable fields)
{
    int32 seed = 0;
    if (cfieldVal(int32, fields, _S"seed", &seed)) {
        ftl_srand(seed);
        srandom32(seed);
    }
}

static void cmdTestSeed(ControlMsg* msg, hashtable fields)
{
    seedRandom(fields);
}

static void cmdTestBench(ControlMsg* msg, hashtable fields)
{
    CommandGui* gui = gameGui();
    if (!gui || !cfieldVal(int32, fields, _S"steps", &benchSteps))
        return;

    seedRandom(fields);
    CommandGui_SetPaused(gui, false, false);
    benchDone       = 0;
    benchStart      = 0;
    gs.frameAdvStep = true;   // makes each step that of 60 FPS, from this one on
}

bool testBenchStep(void)
{
    if (benchSteps == 0)
        return false;

    LARGE_INTEGER now, freq;
    QueryPerformanceCounter(&now);
    if (benchStart == 0) {
        benchStart = now.QuadPart;   // the first step began before this and isn't counted
        return true;
    }

    CommandGui* gui = gameGui();
    if (++benchDone < benchSteps && gui && !CommandGui_IsPaused(gui))
        return true;

    QueryPerformanceFrequency(&freq);
    ControlMsg* rmsg = controlMsgCreate(_S"TestBench");
    cfieldSet(rmsg, _S"steps", int32, benchDone);
    cfieldSet(rmsg,
              _S"ms",
              float64,
              (double)(now.QuadPart - benchStart) * 1000 / freq.QuadPart);
    controlClientQueue(rmsg);
    benchSteps      = 0;
    gs.frameAdvStep = false;
    if (gui)
        CommandGui_SetPaused(gui, true, false);
    return false;
}

// ---- Weapons ----------------

static int shotsLaunched;
static int volleys;

static int queued(ProjectileFactory* pf)
{
    vector* v = ProjectileFactory_queuedProjectiles(pf);
    return (int)((void**)v->finish - (void**)v->start);
}

void testWeaponFrame(WeaponSystem* ws, bool after)
{
    static int before[8];
    static int charge[8];
    vector* v              = WeaponSystem_weapons(ws);
    ProjectileFactory** pf = v->start;

    for (int i = 0; i < 8 && pf != v->finish; i++, pf++) {
        // projectiles leave between one update of the weapon system and the next
        if (!after && queued(*pf) < before[i])
            shotsLaunched += before[i] - queued(*pf);
        // and a complete volley uses up the charge of a weapon with power
        if (!after)
            charge[i] = ProjectileFactory_powered(*pf) ? ProjectileFactory_chargeLevel(*pf) : 0;
        else if (charge[i] > 0 && ProjectileFactory_powered(*pf) &&
                 ProjectileFactory_chargeLevel(*pf) == 0)
            volleys++;
        before[i] = queued(*pf);
    }
}

static void weaponState(ControlMsg* rmsg, ShipManager* sm)
{
    WeaponSystem* ws = ShipManager_weaponSystem(sm);
    if (!ws)
        return;

    // power, Zoltan power, charges, targets, queued projectiles
    char buf[256] = "";
    int len       = 0;
    vector* v     = WeaponSystem_weapons(ws);
    for (ProjectileFactory** pf = v->start; pf != v->finish && len < 200; pf++) {
        vector* t = ProjectileFactory_targets(*pf);
        len += ftl_snprintf(buf + len,
                            sizeof(buf) - len,
                            "%d/%d/%d/%d/%d ",
                            ProjectileFactory_powered(*pf),
                            ProjectileFactory_iBonusPower(*pf),
                            ProjectileFactory_chargeLevel(*pf),
                            (int)((Pointf*)t->finish - (Pointf*)t->start),
                            queued(*pf));
    }
    cfieldSet(rmsg, _S"weapons", strref, (strref)buf);
    cfieldSet(rmsg, _S"manned", int32, ShipSystem_iActiveManned(ws));
    cfieldSet(rmsg, _S"locked", bool, ShipSystem_GetLocked((ShipSystem*)ws));
    cfieldSet(rmsg, _S"launched", int32, shotsLaunched);
    cfieldSet(rmsg, _S"volleys", int32, volleys);
}

static void cmdTestState(ControlMsg* msg, hashtable fields)
{
    CommandGui* gui  = gameGui();
    ControlMsg* rmsg = controlMsgCreate(_S"TestState");
    cfieldSet(rmsg, _S"ship", bool, !!gui);

    if (gui) {
        ShipManager* sm     = CommandGui_ship(gui);
        WorldManager* world = CApp_world(theApp);

        cfieldSet(rmsg, _S"paused", bool, CommandGui_IsPaused(gui));
        cfieldSet(rmsg, _S"gameover", bool, CommandGui_IsGameOver(gui));
        cfieldSet(rmsg, _S"jumping", bool, ShipManager_GetIsJumping(sm));
        cfieldSet(rmsg, _S"scrap", int32, ShipManager_currentScrap(sm));
        cfieldSet(rmsg, _S"fuel", int32, ShipManager_fuel_count(sm));
        cfieldSet(rmsg, _S"missiles", int32, ShipManager_GetMissileCount(sm));
        cfieldSet(rmsg, _S"drones", int32, ShipManager_GetDroneCount(sm));
        cfieldSet(rmsg, _S"sector", int32, WorldManager_worldLevel(world) + 1);
        cfieldSet(rmsg, _S"beacons", int32, ScoreKeeper_stats(SKeeper)[1].current);
        cfieldSet(rmsg, _S"enemy", bool, !!CompleteShip_enemyShip(WorldManager_playerShip(world)));
        cfieldSet(rmsg, _S"warp", float32, gs.timeWarpActive ? gs.warpFactor : 1);
        // seconds played at this beacon, and frames drawn and processed in the last second
        cfieldSet(rmsg, _S"time", float64, gs.gameTime);
        cfieldSet(rmsg, _S"fps", int32, gs.lastRender1s);
        cfieldSet(rmsg, _S"steps", int32, gs.lastFrame1s);
        weaponState(rmsg, sm);
    }
    cfieldSet(rmsg, _S"foreign", int32, foreignBlocks);
    cfieldSet(rmsg, _S"heap", bool, ftlHeapOverridden());
    controlClientQueue(rmsg);
}

// The beacons of the sector: position, visits, event and text of each
static void cmdTestMap(ControlMsg* msg, hashtable fields)
{
    ControlMsg* rmsg = controlMsgCreate(_S"TestMap");
    string beacons   = 0;

    if (gameGui()) {
        StarMap* map = WorldManager_starMap(CApp_world(theApp));
        vector* locs = StarMap_locations(map);
        for (Location** l = locs->start; l != locs->finish; l++) {
            char buf[256];
            Pointf* pos      = (Pointf*)*l;   // the first member
            LocationEvent* e = Location_event(*l);
            ftl_snprintf(buf,
                         sizeof(buf),
                         "%d,%d,%d,%s,%s",
                         (int)pos->x,
                         (int)pos->y,
                         Location_visited(*l),
                         e ? LocationEvent_eventName(e)->buf : "",
                         e ? ((basic_string*)e)->buf : "");   // the first member too
            // some texts are literal, long and with lines of their own
            buf[sizeof(buf) - 1] = 0;
            for (char* c = buf; *c; c++) {
                if (*c < 32 || *c > 126)
                    *c = '_';
            }
            strAppend(&beacons, (strref)buf);
            strAppend(&beacons, _S"\n");
        }
        cfieldSet(rmsg, _S"mapseed", int32, StarMap_sectorMapSeed(map));
        cfieldSet(rmsg, _S"sectorseed", int32, StarMap_currentSectorSeed(map));
        cfieldSet(rmsg, _S"stable", bool, seededRunActive());
    }
    cfieldSet(rmsg, _S"beacons", string, beacons);
    strDestroy(&beacons);
    controlClientQueue(rmsg);
}

void testDriverInit(void)
{
    symResolve(ftlbase, CommandGui_RunCommand);
}

void registerTestCmds(void)
{
    controlClientRegister(_S"TestCommand", cmdTestCommand);
    controlClientRegister(_S"TestShot", cmdTestShot);
    controlClientRegister(_S"TestPause", cmdTestPause);
    controlClientRegister(_S"TestState", cmdTestState);
    controlClientRegister(_S"TestMap", cmdTestMap);
    controlClientRegister(_S"TestSeed", cmdTestSeed);
    controlClientRegister(_S"TestBench", cmdTestBench);
}

#endif
