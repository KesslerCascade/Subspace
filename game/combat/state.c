#include "combat.h"
#include "ftl/blueprintmanager.h"
#include "ftl/drone.h"
#include "ftl/dronesystem.h"
#include "ftl/hackingsystem.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "inventory/systems.h"

#define MAX_SYSTEMS 32
#define MAX_DRONES  16
#define MAX_ROOMS   128

enum SYSTEM_ID_ENUM { SYS_SHIELDS = 0, SYS_CLOAKING = 10, SYS_BATTERY = 12, SYS_HACKING = 15 };

typedef struct SystemState {
    ShipSystem* system;
    int health;
    int maxHealth;
    int ion;
    int power;
    bool on;         // cloak and battery
    bool attached;   // hacking
    bool pulse;
    int hacked;      // the type of the system
    int hackedRoom;
} SystemState;

typedef struct DroneState {
    Drone* drone;
    bool launched;   // in this fight
    strref state;
} DroneState;

typedef struct ShipState {
    ShipManager* mgr;
    bool known;      // the rest is what was logged last
    int hull;
    ShieldPower shields;
    SystemState systems[MAX_SYSTEMS];
    DroneState drones[MAX_DRONES];
    bool fire[MAX_ROOMS];
    bool breach[MAX_ROOMS];
} ShipState;

int combatScans;
static ShipState ships[2];

// A fight starts with everything as it is. Outside of one, only what changes is logged.
static bool shouldAdd(ShipState* st)
{
    return st->known || combatFight.active;
}

static void scanShields(ShipState* st, int ship, ShipSystem* system)
{
    ShieldPower* power = Shields_power((Shields*)system);
    if (st->known && power->layers == st->shields.layers &&
        power->maxLayers == st->shields.maxLayers && power->super == st->shields.super)
        return;

    st->shields = *power;
    if (shouldAdd(st))
        combatAdd(&Log_Shields, ship, power->layers, power->maxLayers, power->super);
}

static void scanSwitch(ShipState* st, int ship, SystemState* sys, LogEntSpec* spec, bool on)
{
    if (on != sys->on && shouldAdd(st))
        combatAdd(spec, ship, on);
    sys->on = on;
}

static void scanHacking(ShipState* st, int ship, SystemState* sys)
{
    HackingSystem* hacking = (HackingSystem*)sys->system;
    ShipSystem* target     = HackingSystem_currentSystem(hacking);
    bool attached = target && HackingSystem_bHacking(hacking) &&
        HackingDrone_arrived(HackingSystem_drone(hacking));
    bool pulse = attached && ShipSystem_iLockCount(sys->system) == -1;
    bool add   = shouldAdd(st);

    if (attached) {
        sys->hacked     = ShipSystem_iSystemType(target);
        sys->hackedRoom = ShipSystem_roomId(target);
    }
    strref name = (strref)systemName(sys->hacked);

    if (add && attached && !sys->attached)
        combatAdd(&Log_Hack, ship, name, sys->hackedRoom, _S"Attached");
    if (add && pulse != sys->pulse)
        combatAdd(&Log_Hack, ship, name, sys->hackedRoom, pulse ? _S"Pulse" : _S"Ended");
    if (add && !attached && sys->attached)
        combatAdd(&Log_Hack, ship, name, sys->hackedRoom, _S"Detached");

    sys->attached = attached;
    sys->pulse    = pulse;
}

static void scanSystems(ShipState* st, int ship)
{
    vector* systems = ShipManager_vSystemList(st->mgr);
    int count       = (int)((ShipSystem**)systems->finish - (ShipSystem**)systems->start);

    for (int i = 0; i < min(count, MAX_SYSTEMS); i++) {
        ShipSystem* system = ((ShipSystem**)systems->start)[i];
        SystemState* sys   = &st->systems[i];
        int type           = ShipSystem_iSystemType(system);
        strref name        = (strref)systemName(type);
        int room           = ShipSystem_roomId(system);
        int health         = ShipSystem_health(system);
        int maxHealth      = ShipSystem_maxHealth(system);
        int ion            = ShipSystem_iLockCount(system);
        int power = combatScans & SCAN_POWER ? ShipSystem_GetEffectivePower(system) : 0;
        bool isnew         = !st->known || sys->system != system;

        if (isnew) {
            memset(sys, 0, sizeof(*sys));
            sys->system = system;
        }

        if ((isnew || health != sys->health || maxHealth != sys->maxHealth || ion != sys->ion) &&
            shouldAdd(st))
            combatAdd(&Log_System, ship, name, room, health, maxHealth, ion);
        if (combatScans & SCAN_POWER && (isnew || power != sys->power) && shouldAdd(st))
            combatAdd(&Log_Power, ship, name, room, power);

        sys->health    = health;
        sys->maxHealth = maxHealth;
        sys->ion       = ion;
        sys->power     = power;

        if (type == SYS_SHIELDS && combatScans & SCAN_SHIELDS)
            scanShields(st, ship, system);
        else if (type == SYS_CLOAKING && combatScans & SCAN_CLOAK)
            scanSwitch(st, ship, sys, &Log_Cloak, CloakingSystem_bTurnedOn(system));
        else if (type == SYS_BATTERY && combatScans & SCAN_BATTERY)
            scanSwitch(st, ship, sys, &Log_Battery, BatterySystem_bTurnedOn(system));
        else if (type == SYS_HACKING && combatScans & SCAN_HACKING)
            scanHacking(st, ship, sys);
    }
}

static void scanDrones(ShipState* st, int ship)
{
    DroneSystem* ds = ShipManager_droneSystem(st->mgr);
    vector* drones  = ds ? DroneSystem_drones(ds) : NULL;
    int count       = drones ? (int)((Drone**)drones->finish - (Drone**)drones->start) : 0;

    for (int i = 0; i < MAX_DRONES; i++) {
        Drone* drone    = i < count ? ((Drone**)drones->start)[i] : NULL;
        DroneState* old = &st->drones[i];
        if (!drone) {
            old->drone = NULL;
            continue;
        }

        if (old->drone != drone || !st->known)
            old->launched = false;

        strref state = _S"Off";
        // so are those that weren't launched yet
        if (Drone_bDead(drone))
            state = old->launched ? _S"Destroyed" : _S"Off";
        else if (Drone_deployed(drone) && Drone_powered(drone))
            state = _S"Deployed";
        if (strEq(state, _S"Deployed"))
            old->launched = true;

        strref before = st->known && old->drone == drone ? old->state : _S"Off";
        if (!strEq(state, before) && shouldAdd(st)) {
            combatAdd(&Log_Drone,
                      ship,
                      i + 1,
                      (strref)Blueprint_name(Drone_blueprint(drone))->buf,
                      state);
        }
        old->drone = drone;
        old->state = state;
    }
}

// Drones and some events repair it without a function that could be hooked
static void scanHull(ShipState* st, int ship)
{
    int hull = max(Ship_hullIntegrity(ShipManager_ship(st->mgr)), 0);
    int lost = st->hull - hull;
    if (st->known && lost != 0)
        combatAdd(&Log_Hit, ship, 0, lost < 0 ? _S"Repair" : _S"Other", -1, NULL, lost, 0, 0);
    st->hull = hull;
}

void stateHullHit(int ship, int hull)
{
    ships[ship].hull -= hull;
}

static void scanRooms(ShipState* st, int ship, LogEntSpec* spec, bool* old, bool* rooms)
{
    for (int i = 0; i < MAX_ROOMS; i++) {
        if (rooms[i] != (st->known && old[i]) && shouldAdd(st))
            combatAdd(spec, ship, i, rooms[i]);
        old[i] = rooms[i];
    }
}

static void scanFires(ShipState* st, int ship)
{
    vector* counts        = FireSpreader_roomCount(ShipManager_fireSpreader(st->mgr));
    int count             = (int)((int*)counts->finish - (int*)counts->start);
    bool rooms[MAX_ROOMS] = { 0 };

    for (int i = 0; i < min(count, MAX_ROOMS); i++) rooms[i] = ((int*)counts->start)[i] > 0;
    scanRooms(st, ship, &Log_RoomFire, st->fire, rooms);
}

static void scanBreaches(ShipState* st, int ship)
{
    Ship* sh              = ShipManager_ship(st->mgr);
    vector* walls         = Ship_vOuterWalls(sh);
    bool rooms[MAX_ROOMS] = { 0 };

    for (Repairable** w = walls->start; w < (Repairable**)walls->finish; w++) {
        if (Repairable_fDamage(*w) <= 0)
            continue;

        // the middle of a square is always inside of the room
        Point* loc = Repairable_pLoc(*w);
        int room   = Ship_GetSelectedRoomId(sh, loc->x + 17, loc->y + 17, false);
        if (room >= 0 && room < MAX_ROOMS)
            rooms[room] = true;
    }
    scanRooms(st, ship, &Log_Breach, st->breach, rooms);
}

static void scanShip(int ship, ShipManager* mgr)
{
    ShipState* st = &ships[ship];
    if (st->mgr != mgr) {
        st->mgr   = mgr;
        st->known = false;
    }
    if (!mgr)
        return;

    scanHull(st, ship);
    scanSystems(st, ship);
    if (combatScans & SCAN_DRONES)
        scanDrones(st, ship);
    if (combatScans & SCAN_FIRES)
        scanFires(st, ship);
    if (combatScans & SCAN_BREACHES)
        scanBreaches(st, ship);
    st->known = true;
}

void stateScan(ShipManager* player, ShipManager* enemy)
{
    scanShip(COMBAT_PLAYER, player);
    scanShip(COMBAT_ENEMY, enemy);
}

void stateSnapshot(void)
{
    ships[COMBAT_PLAYER].known = false;
    ships[COMBAT_ENEMY].known  = false;
}

void stateReset(void)
{
    memset(ships, 0, sizeof(ships));
}
