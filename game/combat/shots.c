#include "combat.h"
#include "ftl/blueprintmanager.h"
#include "ftl/capp.h"
#include "ftl/completeship.h"
#include "ftl/projectile.h"
#include "ftl/ship.h"
#include "ftl/shipmanager.h"
#include "ftl/weaponsystem.h"
#include "ftl/worldmanager.h"
#include "hook/vtable.h"

// FTL can leave out a projectile when it checks them all: the one after another that it deletes
#define MAX_UNSEEN_FRAMES 5

typedef struct Shot {
    Projectile* proj;
    WeaponBlueprint* blueprint;
    int source;   // SHOT_FROM_ENUM
    int slot;
    int num;      // 0 until it leaves the weapon
    int selfId;   // FTL's number for it, from then on
    int ship;
    int shotclass;
    int seen;     // frame in which it was checked last
    int chance;   // percentage to hit, or -1 before FTL rolls for it
    bool hit;     // for a beam, which goes on after that
    bool ended;
} Shot;

static struct {
    bool init;
    sa_opaque list;
    int lastNum;
    int lastFound;   // the checks of a projectile come one after another
    int frame;
} shots;

#define getShot(idx) (&((Shot*)shots.list.a)[idx])

// where the next projectile comes from
static int fromSource;
static void* fromOrigin;

// the check going on
static struct {
    Projectile* proj;
    Collideable* other;
    int shotclass;
    int shot;        // index of the shot, or -1
    bool missed;     // before the check
    bool died;       // and this too
    bool damaging;   // it got as far as damaging a ship
    bool inRoom;     // and there is a room where it did
    bool damaged;
} check = { .shot = -1 };

bool shotSeesRolls;

static int findShot(void* proj)
{
    int count = saSize(shots.list);
    if (shots.lastFound < count && getShot(shots.lastFound)->proj == proj)
        return shots.lastFound;
    for (int i = 0; i < count; i++) {
        if (getShot(i)->proj == proj) {
            shots.lastFound = i;
            return i;
        }
    }
    return -1;
}

static void endShot(Shot* shot, strref result, int by)
{
    if (shot->num == 0 || shot->ended)
        return;
    shot->ended = true;
    combatAdd(&Log_ShotEnd, shot->ship, shot->num, result, by, shot->chance);
}

static void removeShot(int idx)
{
    Shot* shot = getShot(idx);
    if (shot->shotclass == SHOT_BEAM)
        endShot(shot, shot->hit ? _S"Hit" : _S"Absorbed", 0);
    else
        endShot(shot, _S"Missed", 0);
    saRemove(&shots.list, idx);
}

// ---- Launch ----------------

void shotFrom(int source, void* origin)
{
    fromSource = source;
    fromOrigin = origin;
}

ProjectileFactory* shotWeapon(void)
{
    return fromSource == SHOT_FROM_WEAPON ? (ProjectileFactory*)fromOrigin : NULL;
}

// Counts from 1. Returns 0 if the weapon isn't in the weapon system of the ship.
static int weaponSlot(CompleteShip* ship, ProjectileFactory* weapon)
{
    ShipManager* mgr = ship ? CompleteShip_shipManager(ship) : NULL;
    WeaponSystem* ws = mgr ? ShipManager_weaponSystem(mgr) : NULL;
    if (!ws)
        return 0;

    vector* weapons           = WeaponSystem_weapons(ws);
    ProjectileFactory** first = (ProjectileFactory**)weapons->start;
    ProjectileFactory** last  = (ProjectileFactory**)weapons->finish;
    for (ProjectileFactory** p = first; p < last; p++) {
        if (*p == weapon)
            return (int)(p - first) + 1;
    }
    return 0;
}

void shotInit(Projectile* proj, WeaponBlueprint* blueprint)
{
    if (!combatLogging || !blueprint)
        return;

    if (!shots.init) {
        saInit(&shots.list, opaque(Shot), 32);
        shots.init = true;
    }

    Shot shot = { .proj = proj, .blueprint = blueprint, .source = fromSource, .chance = -1 };
    if (fromSource == SHOT_FROM_WEAPON) {
        CompleteShip* player = WorldManager_playerShip(CApp_world(theApp));
        shot.slot            = weaponSlot(player, fromOrigin);
        if (shot.slot == 0 && player)
            shot.slot = weaponSlot(CompleteShip_enemyShip(player), fromOrigin);
        if (shot.slot == 0)
            shot.source = SHOT_FROM_ARTILLERY;
    } else if (fromSource == SHOT_FROM_CRYSTAL) {
        shot.ship = combatShip(ShipManager_ship((ShipManager*)fromOrigin));
    }

    // whatever was at the same address before is gone
    int idx = findShot(proj);
    if (idx >= 0)
        removeShot(idx);
    saPush(&shots.list, opaque, shot);
}

static void launch(Shot* shot, int shotclass)
{
    shot->num       = ++shots.lastNum;
    // crystals have no owner
    if (shot->source != SHOT_FROM_CRYSTAL)
        shot->ship = Projectile_ownerId(shot->proj);
    shot->selfId    = Projectile_selfId(shot->proj);
    shot->shotclass = shotclass;

    strref source;
    switch (shot->source) {
    case SHOT_FROM_WEAPON:
        source = _S"Weapon";
        break;
    case SHOT_FROM_ARTILLERY:
        source = _S"Artillery";
        break;
    case SHOT_FROM_DRONE:
        source = _S"Drone";
        break;
    case SHOT_FROM_CRYSTAL:
        source = _S"Crystal";
        break;
    default:
        // these two are made directly
        source = shotclass == SHOT_BATTERY ? _S"Battery" : _S"Surge";
    }

    basic_string* name = Blueprint_name(shot->blueprint);
    combatAdd(&Log_Shoot, shot->ship, shot->num, source, (strref)name->buf, shot->slot);
}

// ---- Outcome ----------------

static bool isShip(Collideable* obj)
{
    return !strcmp(objClassName(obj), "11ShipManager");
}

void shotRoll(ShipManager* target, int evasion)
{
    if (check.shot < 0)
        return;

    // FTL also rolls for a bomb that is sent to the own ship, but pays no attention to it
    Shot* shot = getShot(check.shot);
    if (combatShip(ShipManager_ship(target)) != shot->ship)
        shot->chance = 100 - clamp(evasion, 0, 100);
}

static void dodged(Shot* shot)
{
    // nothing hits a ship that is jumping away or not hostile, without a roll
    if (shotSeesRolls && shot->chance < 0)
        shot->chance = 0;
    endShot(shot, _S"Dodged", 0);
}

static bool hasMissed(Projectile* proj, int shotclass)
{
    return shotclass == SHOT_BOMB ? BombProjectile_bMissed(proj) : Projectile_missed(proj);
}

void shotCheckBegin(Projectile* proj, int shotclass, Collideable* other)
{
    check.proj      = proj;
    check.other     = other;
    check.shotclass = shotclass;
    check.shot      = combatLogging ? findShot(proj) : -1;
    if (check.shot < 0)
        return;

    Shot* shot = getShot(check.shot);
    // Asteroids aren't shots, but can get the address of one that is gone
    if (shot->num == 0 ? !strcmp(objClassName(proj), "8Asteroid") :
                         shot->selfId != Projectile_selfId(proj)) {
        removeShot(check.shot);
        check.shot = -1;
        return;
    }
    if (shot->num == 0)
        launch(shot, shotclass);
    shot->seen = shots.frame;

    check.missed   = hasMissed(proj, shotclass);
    check.died     = Projectile_startedDeath(proj);
    check.damaging = false;
    check.inRoom   = false;
    check.damaged  = false;
}

// Both projectiles blow up, no matter which of them was being checked
static void collide(Shot* shot)
{
    int idx     = findShot(check.other);
    Shot* other = idx >= 0 ? getShot(idx) : NULL;
    if (other && (other->num == 0 || other->ended))
        other = NULL;

    bool drone      = shot->source == SHOT_FROM_DRONE;
    bool otherDrone = other && other->source == SHOT_FROM_DRONE;
    if (other && drone && !otherDrone) {
        endShot(other, _S"ShotDown", shot->num);
        endShot(shot, _S"Collided", other->num);
    } else if (otherDrone && !drone) {
        endShot(shot, _S"ShotDown", other->num);
        endShot(other, _S"Collided", shot->num);
    } else {
        endShot(shot, _S"Collided", other ? other->num : 0);
        if (other)
            endShot(other, _S"Collided", shot->num);
    }
}

void shotCheckEnd(void)
{
    if (check.shot >= 0) {
        Projectile* proj = check.proj;
        Shot* shot       = getShot(check.shot);
        bool missed      = !check.missed && hasMissed(proj, check.shotclass);
        bool died        = !check.died && Projectile_startedDeath(proj);

        if (check.shotclass == SHOT_BEAM) {
            // it ends when it is gone
            shot->hit |= check.damaged;
        } else if (check.damaged) {
            endShot(shot, _S"Hit", 0);
        } else if (check.shotclass == SHOT_BOMB) {
            if (missed)
                dodged(shot);
            else if (BombProjectile_bSuperShield(proj))
                endShot(shot, _S"Absorbed", 0);
            else if (check.damaging)
                endShot(shot, _S"Missed", 0);
        } else if (check.shotclass == SHOT_BATTERY) {
            if (check.damaging)
                endShot(shot, _S"Missed", 0);
        } else if (died) {
            if (isShip(check.other))
                endShot(shot, _S"Absorbed", 0);
            else
                collide(shot);
        } else if (missed) {
            if (check.damaging && !check.inRoom)
                endShot(shot, _S"Missed", 0);
            else
                dodged(shot);
        }
    }

    check.proj = NULL;
    check.shot = -1;
}

void shotDamagesArea(Ship* ship, Pointf location)
{
    if (check.shot < 0)
        return;
    check.damaging = true;
    check.inRoom   = Ship_GetSelectedRoomId(ship, (int)location.x, (int)location.y, true) >= 0;
}

void shotDamaged(bool hit)
{
    check.damaged |= hit;
}

strref shotDamageSource(void)
{
    if (!check.proj)
        return NULL;

    switch (check.shotclass) {
    case SHOT_BOMB:
        return _S"Missile";
    case SHOT_BEAM:
        return _S"Beam";
    case SHOT_BATTERY:
        return _S"ASB";
    }

    const char* name = objClassName(check.proj);
    if (!strcmp(name, "8Asteroid"))
        return _S"Asteroid";
    // the crystals that a ship shoots back are of the same class
    if (!strcmp(name, "7Missile") && !Projectile_damage(check.proj)->crystalShard)
        return _S"Missile";
    return _S"Projectile";
}

int shotCurrent(void)
{
    return check.shot >= 0 ? getShot(check.shot)->num : 0;
}

// ---- Scan ----------------

void shotsScan(void)
{
    for (int i = saSize(shots.list) - 1; i >= 0; i--) {
        Shot* shot = getShot(i);
        if (shot->num > 0 && shots.frame - shot->seen > MAX_UNSEEN_FRAMES)
            removeShot(i);
    }
    shots.frame++;
}

void shotsReset(void)
{
    if (shots.init)
        saClear(&shots.list);
    shots.lastNum = 0;
    check.shot    = -1;
}
