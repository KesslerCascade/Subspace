#include "testdriver.h"

#ifdef SUBSPACE_TEST

#include "control/controlclient.h"
#include "ftl/capp.h"
#include "ftl/commandgui.h"
#include "ftl/completeship.h"
#include "ftl/scorekeeper.h"
#include "ftl/shipmanager.h"
#include "ftl/starmap.h"
#include "ftl/worldmanager.h"
#include "input/keybinds.h"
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
    }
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
}

#endif
