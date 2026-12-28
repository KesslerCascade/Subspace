#include "weaponuse.h"
#include <cx/container.h>
#include "combat/combat.h"
#include "control/runlog.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/completeship.h"
#include "ftl/projectilefactory.h"
#include "ftl/shipmanager.h"
#include "ftl/weaponsystem.h"
#include "ftl/worldmanager.h"
#include "hook/vtable.h"

typedef struct Queued {
    Projectile* proj;
    ProjectileFactory* weapon;
} Queued;

typedef struct Fired {
    ProjectileFactory* weapon;
    WeaponBlueprint* blueprint;   // another weapon can get the same address
} Fired;

static bool init;
static sa_opaque queued;   // shots of weapons that weren't fired yet
static sa_opaque fired;

#define getQueued(idx) (&((Queued*)queued.a)[idx])
#define getFired(idx)  (&((Fired*)fired.a)[idx])

static vector* playerWeapons(void)
{
    CompleteShip* player = WorldManager_playerShip(CApp_world(theApp));
    ShipManager* mgr     = player ? CompleteShip_shipManager(player) : NULL;
    WeaponSystem* ws     = mgr ? ShipManager_weaponSystem(mgr) : NULL;
    return ws ? WeaponSystem_weapons(ws) : NULL;
}

static bool isInstalled(ProjectileFactory* weapon)
{
    vector* weapons = playerWeapons();
    if (!weapons)
        return false;

    for (ProjectileFactory** p = weapons->start; p != weapons->finish; p++) {
        if (*p == weapon)
            return true;
    }
    return false;
}

static bool wasFired(ProjectileFactory* weapon)
{
    for (int i = 0; i < saSize(fired); i++) {
        if (getFired(i)->weapon == weapon &&
            getFired(i)->blueprint == ProjectileFactory_blueprint(weapon))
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

static void logUse(ProjectileFactory* weapon)
{
    WeaponBlueprint* blueprint = ProjectileFactory_blueprint(weapon);
    Fired entry                = { .weapon = weapon, .blueprint = blueprint };
    saPush(&fired, opaque, entry);

    // Which of several is which isn't known, so they count in the order they are fired
    int number      = 0;
    vector* weapons = playerWeapons();
    for (ProjectileFactory** p = weapons->start; p != weapons->finish; p++) {
        if (*p && ProjectileFactory_blueprint(*p) == blueprint && wasFired(*p))
            number++;
    }

    if (!runLogSend(&Log_InvUse,
                    InventoryTypeNames[INVT_Weapon],
                    Blueprint_name(blueprint)->buf,
                    InventoryLocationNames[INVL_Weapons],
                    number))
        saRemove(&fired, saSize(fired) - 1);
}

void weaponUseQueued(Projectile* proj)
{
    if (!init) {
        saInit(&queued, opaque(Queued), 8);
        saInit(&fired, opaque(Fired), 8);
        init = true;
    }

    // whatever was at the same address before is gone
    for (int i = saSize(queued) - 1; i >= 0; i--) {
        if (getQueued(i)->proj == proj)
            saRemove(&queued, i);
    }

    ProjectileFactory* weapon = shotWeapon();
    if (!weapon || !isInstalled(weapon) || wasFired(weapon))
        return;

    Queued entry = { .proj = proj, .weapon = weapon };
    saPush(&queued, opaque, entry);
}

void weaponUseCheck(Projectile* proj)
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
            if (isInstalled(weapon))
                logUse(weapon);
        }
        return;
    }
}

void weaponUseForget(strref name)
{
    if (!init)
        return;

    for (int i = saSize(fired) - 1; i >= 0; i--) {
        if (strEq((strref)Blueprint_name(getFired(i)->blueprint)->buf, name))
            saRemove(&fired, i);
    }
}

void weaponUseReset(void)
{
    if (!init)
        return;

    saClear(&queued);
    saClear(&fired);
}
