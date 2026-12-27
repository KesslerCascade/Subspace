#include "combat.h"
#include "control/controlclient.h"
#include "feature/feature.h"
#include "feature/runtracker.h"
#include "ftl/blueprintmanager.h"
#include "ftl/bossship.h"
#include "ftl/capp.h"
#include "ftl/completeship.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "ftl/spacemanager.h"
#include "ftl/worldmanager.h"

bool combatLogging;
CombatFight combatFight;

// set when logging starts, for a fight that is already going on
static bool resync = true;

static bool shouldLog(void)
{
    return CombatLog_feature.enabled && runTrackerRecording() && !gs.practiceMode &&
        controlClientConnected();
}

int combatShip(Ship* ship)
{
    CompleteShip* player = WorldManager_playerShip(CApp_world(theApp));
    ShipManager* mgr     = player ? CompleteShip_shipManager(player) : NULL;
    return mgr && ship == ShipManager_ship(mgr) ? COMBAT_PLAYER : COMBAT_ENEMY;
}

static int shipHull(CompleteShip* ship)
{
    ShipManager* mgr = ship ? CompleteShip_shipManager(ship) : NULL;
    return mgr ? Ship_hullIntegrity(ShipManager_ship(mgr)) : 0;
}

static int shipHullMax(CompleteShip* ship)
{
    ShipManager* mgr = ship ? CompleteShip_shipManager(ship) : NULL;
    return mgr ? Ship_hullIntegrityMax(ShipManager_ship(mgr)) : 0;
}

static void addHazard(string* out, bool active, strref name)
{
    if (active)
        strNConcat(out, *out, strEmpty(*out) ? _S"" : _S",", name);
}

static void fightStart(WorldManager* world, CompleteShip* player, CompleteShip* enemy)
{
    SpaceManager* space = WorldManager_space(world);
    BossShip* boss      = WorldManager_bossShip(world);
    basic_string* name  = ShipBlueprint_blueprintName(
        ShipManager_myBlueprint(CompleteShip_shipManager(enemy)));

    string hazard = 0;
    addHazard(&hazard, SpaceManager_asteroids(space), _S"Asteroids");
    addHazard(&hazard, SpaceManager_sunLevel(space), _S"Sun");
    addHazard(&hazard, SpaceManager_pulsarLevel(space), _S"Pulsar");
    addHazard(&hazard, SpaceManager_bPDS(space), _S"Battery");
    // there is a nebula in every storm
    addHazard(&hazard,
              SpaceManager_bNebula(space) && !SpaceManager_bStorm(space),
              _S"Nebula");
    addHazard(&hazard, SpaceManager_bStorm(space), _S"Storm");

    combatAdd(&Log_FightStart,
              (strref)name->buf,
              shipHull(player),
              shipHullMax(player),
              shipHull(enemy),
              shipHullMax(enemy),
              (void*)enemy == (void*)boss ? BossShip_currentStage(boss) : 0,
              hazard,
              resync ? 1 : 0);
    strDestroy(&hazard);

    // everything as it is now
    stateSnapshot();
    crewStateSnapshot();

    combatFight.active = true;
    combatFight.enemy  = enemy;
    combatFight.ended  = NULL;
}

static void fightEnd(strref result, CompleteShip* enemy)
{
    combatAdd(&Log_FightEnd,
              result,
              shipHull(WorldManager_playerShip(CApp_world(theApp))),
              shipHull(enemy));

    combatFight.active = false;
    // a ship that gave up can turn hostile again
    combatFight.ended = strEq(result, _S"Surrender") ? NULL : enemy;
}

static bool isDestroyed(CompleteShip* ship)
{
    ShipManager* mgr = CompleteShip_shipManager(ship);
    return !mgr || ShipManager_bDestroyed(mgr) || Ship_hullIntegrity(ShipManager_ship(mgr)) <= 0;
}

static void fightScan(WorldManager* world, CompleteShip* player)
{
    CompleteShip* enemy = CompleteShip_enemyShip(player);
    ShipManager* mgr    = enemy ? CompleteShip_shipManager(enemy) : NULL;
    if (!mgr)
        enemy = NULL;

    if (combatFight.active && enemy != combatFight.enemy) {
        // the old one may be deleted already
        fightEnd(_S"Escaped", NULL);
    }

    if (combatFight.active) {
        if (isDestroyed(enemy))
            fightEnd(_S"Destroyed", enemy);
        else if (CompleteShip_DeadCrew(enemy))
            fightEnd(_S"CrewKilled", enemy);
        else if (!ShipManager_hostile(mgr))
            fightEnd(_S"Surrender", enemy);
    } else if (enemy && enemy != combatFight.ended && ShipManager_hostile(mgr) &&
               !isDestroyed(enemy) && !isDestroyed(player) && !CompleteShip_DeadCrew(enemy)) {
        fightStart(world, player, enemy);
    }
}

static void scanAll(CompleteShip* player)
{
    CompleteShip* enemy = combatFight.active ? CompleteShip_enemyShip(player) : NULL;
    if (enemy && (enemy != combatFight.enemy || isDestroyed(enemy)))
        enemy = NULL;

    if (!isDestroyed(player)) {
        stateScan(CompleteShip_shipManager(player), enemy ? CompleteShip_shipManager(enemy) : NULL);
        crewStateScan();
    }
}

void combatScan(WorldManager* world)
{
    bool log = shouldLog();
    if (log != combatLogging) {
        combatReset();
        combatLogging = log;
    }
    if (!log)
        return;

    CompleteShip* player = WorldManager_playerShip(world);
    if (!player || !CompleteShip_shipManager(player))
        return;

    shotsScan();
    // what ended a fight comes before its end, and the state it starts with after its start
    scanAll(player);
    bool active = combatFight.active;
    fightScan(world, player);
    if (combatFight.active && !active)
        scanAll(player);
    resync = false;
}

void combatReset(void)
{
    memset(&combatFight, 0, sizeof(combatFight));
    shotsReset();
    stateReset();
    crewStateReset();
    resync = true;
}

void combatClearLocation(void)
{
    memset(&combatFight, 0, sizeof(combatFight));
    shotsReset();
    crewStateForgetEnemy();
}

void combatNewShip(void)
{
    crewStateForgetEnemy();
    combatFight.ended = NULL;
}

void combatJump(bool player)
{
    // FTL counts an enemy as destroyed as soon as it is gone
    if (combatLogging && combatFight.active)
        fightEnd(player ? _S"PlayerJumped" : _S"Escaped", combatFight.enemy);
}

void combatGameOver(bool victory)
{
    if (!combatLogging)
        return;
    if (combatScans & SCAN_CREW)
        crewStateGameOver();
    if (combatFight.active)
        fightEnd(victory ? _S"Destroyed" : _S"Defeat", combatFight.enemy);
}
