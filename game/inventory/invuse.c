#include "invuse.h"
#include <cx/container.h>
#include "combat/combat.h"
#include "control/runlog.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/completeship.h"
#include "ftl/drone.h"
#include "ftl/dronesystem.h"
#include "ftl/projectilefactory.h"
#include "ftl/shipmanager.h"
#include "ftl/weaponsystem.h"
#include "ftl/worldmanager.h"
#include "hook/vtable.h"

typedef struct Queued {
    Projectile* proj;
    ProjectileFactory* weapon;
} Queued;

typedef struct Used {
    InventoryType typ;
    void* item;             // ProjectileFactory or Drone
    Blueprint* blueprint;   // another item can get the same address
} Used;

static bool init;
static sa_opaque queued;   // shots of weapons that weren't fired yet
static sa_opaque used;

#define getQueued(idx) (&((Queued*)queued.a)[idx])
#define getUsed(idx)   (&((Used*)used.a)[idx])

static void initUse(void)
{
    if (!init) {
        saInit(&queued, opaque(Queued), 8);
        saInit(&used, opaque(Used), 8);
        init = true;
    }
}

// The player's installed weapons or drones
static vector* installedItems(InventoryType typ)
{
    CompleteShip* player = WorldManager_playerShip(CApp_world(theApp));
    ShipManager* mgr     = player ? CompleteShip_shipManager(player) : NULL;
    if (!mgr)
        return NULL;

    if (typ == INVT_Weapon) {
        WeaponSystem* ws = ShipManager_weaponSystem(mgr);
        return ws ? WeaponSystem_weapons(ws) : NULL;
    }
    DroneSystem* ds = ShipManager_droneSystem(mgr);
    return ds ? DroneSystem_drones(ds) : NULL;
}

static Blueprint* itemBlueprint(InventoryType typ, void* item)
{
    return typ == INVT_Weapon ? (Blueprint*)ProjectileFactory_blueprint((ProjectileFactory*)item) :
                                (Blueprint*)Drone_blueprint((Drone*)item);
}

static bool isInstalled(InventoryType typ, void* item)
{
    vector* items = installedItems(typ);
    if (!items)
        return false;

    for (void** p = items->start; p != items->finish; p++) {
        if (*p == item)
            return true;
    }
    return false;
}

static bool wasUsed(InventoryType typ, void* item)
{
    for (int i = 0; i < saSize(used); i++) {
        if (getUsed(i)->typ == typ && getUsed(i)->item == item &&
            getUsed(i)->blueprint == itemBlueprint(typ, item))
            return true;
    }
    return false;
}

static void removeQueued(ProjectileFactory* weapon)
{
    for (int i = saSize(queued) - 1; i >= 0; i--) {
        if (getQueued(i)->weapon == weapon)
            saRemove(&queued, i);
    }
}

static void logUse(InventoryType typ, void* item)
{
    Blueprint* blueprint = itemBlueprint(typ, item);
    Used entry           = { .typ = typ, .item = item, .blueprint = blueprint };
    saPush(&used, opaque, entry);

    // Which of several is which isn't known, so they count in the order they are used
    int number    = 0;
    vector* items = installedItems(typ);
    for (void** p = items->start; p != items->finish; p++) {
        if (*p && itemBlueprint(typ, *p) == blueprint && wasUsed(typ, *p))
            number++;
    }

    if (!runLogSend(&Log_InvUse,
                    InventoryTypeNames[typ],
                    Blueprint_name(blueprint)->buf,
                    InventoryLocationNames[typ == INVT_Weapon ? INVL_Weapons : INVL_Drones],
                    number))
        saRemove(&used, saSize(used) - 1);
}

void invUseShotQueued(Projectile* proj)
{
    initUse();

    // whatever was at the same address before is gone
    for (int i = saSize(queued) - 1; i >= 0; i--) {
        if (getQueued(i)->proj == proj)
            saRemove(&queued, i);
    }

    ProjectileFactory* weapon = shotWeapon();
    if (!weapon || !isInstalled(INVT_Weapon, weapon) || wasUsed(INVT_Weapon, weapon))
        return;

    Queued entry = { .proj = proj, .weapon = weapon };
    saPush(&queued, opaque, entry);
}

void invUseShotCheck(Projectile* proj)
{
    if (!init)
        return;

    for (int i = 0; i < saSize(queued); i++) {
        if (getQueued(i)->proj != proj)
            continue;

        ProjectileFactory* weapon = getQueued(i)->weapon;
        // An asteroid can get the address of a projectile that is gone, and isn't initialized as one
        if (!strcmp(objClassName(proj), "8Asteroid")) {
            saRemove(&queued, i);
        } else {
            removeQueued(weapon);
            if (isInstalled(INVT_Weapon, weapon))
                logUse(INVT_Weapon, weapon);
        }
        return;
    }
}

void invUseDrone(Drone* drone)
{
    initUse();

    if (isInstalled(INVT_Drone, drone) && !wasUsed(INVT_Drone, drone))
        logUse(INVT_Drone, drone);
}

void invUseForget(InventoryType typ, strref name)
{
    if (!init)
        return;

    for (int i = saSize(used) - 1; i >= 0; i--) {
        if (getUsed(i)->typ == typ &&
            strEq((strref)Blueprint_name(getUsed(i)->blueprint)->buf, name))
            saRemove(&used, i);
    }
}

void invUseReset(void)
{
    if (!init)
        return;

    saClear(&queued);
    saClear(&used);
}
