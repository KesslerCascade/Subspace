#include "combat.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "ftl/shipsystem.h"
#include "inventory/systems.h"

static struct {
    int depth;
    Ship* ship;
    int hull;   // before
    int room;
    ShipSystem* system;
    int sysdamage;
    int ion;
} dmg;

// before ShipManager::DamageSystem
static int preHealth, preIon;

static int hullLeft(Ship* ship)
{
    return max(Ship_hullIntegrity(ship), 0);
}

static int ionLeft(ShipSystem* system)
{
    // it is -1 while the system is in use
    return max(ShipSystem_iLockCount(system), 0);
}

static ShipSystem* systemInRoom(ShipManager* mgr, int room)
{
    vector* systems   = ShipManager_vSystemList(mgr);
    ShipSystem** last = (ShipSystem**)systems->finish;
    for (ShipSystem** p = (ShipSystem**)systems->start; p < last; p++) {
        if (ShipSystem_roomId(*p) == room)
            return *p;
    }
    return NULL;
}

void damageBegin(Ship* ship)
{
    if (!combatLogging || dmg.depth++ > 0)
        return;

    dmg.ship      = ship;
    dmg.hull      = hullLeft(ship);
    dmg.room      = -1;
    dmg.system    = NULL;
    dmg.sysdamage = 0;
    dmg.ion       = 0;
}

void damageEnd(void)
{
    if (dmg.depth == 0 || --dmg.depth > 0)
        return;

    int hull = dmg.hull - hullLeft(dmg.ship);
    // a room can also be hit by something that does no damage to a ship
    if (hull == 0 && dmg.room < 0)
        return;

    strref source = shotDamageSource();
    if (!source)
        source = gc.curDamageSource;
    if (!source)
        source = hull < 0 ? _S"Repair" : _S"Other";

    int ship = combatShip(dmg.ship);
    stateHullHit(ship, hull);
    combatAdd(&Log_Hit,
              ship,
              shotCurrent(),
              source,
              dmg.room,
              dmg.system ? (strref)systemName(ShipSystem_iSystemType(dmg.system)) : NULL,
              hull,
              dmg.sysdamage,
              dmg.ion);
}

void damageSystemBegin(ShipManager* mgr, int room)
{
    if (!combatLogging)
        return;

    damageBegin(ShipManager_ship(mgr));
    dmg.room   = room;
    dmg.system = systemInRoom(mgr, room);
    if (dmg.system) {
        preHealth = ShipSystem_health(dmg.system);
        preIon    = ionLeft(dmg.system);
    }
}

void damageSystemEnd(void)
{
    if (dmg.depth > 0 && dmg.system) {
        dmg.sysdamage += preHealth - ShipSystem_health(dmg.system);
        dmg.ion += max(ionLeft(dmg.system) - preIon, 0);
    }
    damageEnd();
}
