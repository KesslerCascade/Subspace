#include "combat.h"
#include "ftl/crewmember.h"
#include "ftl/textlibrary.h"

// FTL changes the health a little in every frame, so an entry is made when it has changed by this much...
#define HEALTH_STEP 10
// ... or hasn't for this long, in seconds
#define HEALTH_STILL 2.0

typedef struct CrewState {
    CrewMember* member;   // may already be deleted, look for it in the factory first
    int num;
    int ship;             // that they belong to
    int onShip;
    int health;
    int logged;           // health in the last entry
    double changed;       // when the health did, last
    strref cause;         // and why
    bool shot;            // since the last scan
    bool controlled;
    bool dead;
    bool introduced;      // there is a Crew entry for them in this fight
} CrewState;

static struct {
    bool init;
    sa_opaque list;
    int lastNum;
} crew;

#define getCrew(idx) (&((CrewState*)crew.list.a)[idx])

// ShipManager::DamageCrew that is going on
static struct {
    CrewMember* member;
    int health;
} hit;

static int healthLeft(CrewMember* member)
{
    // it takes them a moment to die
    if (CrewMember_bDead(member) || CrewMember_health(member) <= 0)
        return 0;
    // some are alive with less than 1
    return max((int)CrewMember_health(member), 1);
}

static CrewState* findCrew(CrewMember* member)
{
    for (int i = 0; i < saSize(crew.list); i++) {
        if (getCrew(i)->member == member)
            return getCrew(i);
    }
    return NULL;
}

static bool inFactory(CrewMember* member)
{
    vector* members = CrewMemberFactory_crewMembers(CrewFactory);
    for (CrewMember** m = members->start; m < (CrewMember**)members->finish; m++) {
        if (*m == member)
            return true;
    }
    return false;
}

// Their name and race, before the first entry that has their number
static void introduce(CrewState* c)
{
    if (c->introduced)
        return;
    c->introduced = true;

    TextString* name = CrewMember_crewNameLong(c->member);
    strref race      = (strref)CrewMember_species(c->member)->buf;
    if (name->isLiteral) {
        combatAdd(&Log_Crew, c->ship, c->num, (strref)name->data.buf, race);
    } else {
        basic_string text;
        basic_string_reset(&text);
        GetText(&name->data, &text);
        combatAdd(&Log_Crew, c->ship, c->num, (strref)text.buf, race);
        basic_string_destroy(&text);
    }
}

static void addHealth(CrewState* c)
{
    introduce(c);
    combatAdd(&Log_CrewHealth, c->ship, c->num, c->health, c->cause);
    c->logged = c->health;
}

static void addCrew(CrewMember* member)
{
    if (!crew.init) {
        saInit(&crew.list, opaque(CrewState), 16);
        crew.init = true;
    }

    CrewState c = { .member = member,
                    .num    = ++crew.lastNum,
                    .ship   = CrewMember_iShipId(member),
                    .onShip = CrewMember_currentShipId(member),
                    .health = healthLeft(member),
                    .cause  = _S"Other",
                    .dead   = CrewMember_bDead(member) };
    c.logged    = c.health;
    // in a fight, both are logged if they aren't the usual
    if (combatFight.active)
        c.onShip = c.ship;
    else
        c.controlled = CrewMember_bMindControlled(member);
    saPush(&crew.list, opaque, c);
}

static strref healthCause(CrewState* c, int before)
{
    if (c->health > before)
        return before == 0 ? _S"Clone" : _S"Heal";
    if (c->shot)
        return _S"Shot";
    if (CrewMember_iOnFire(c->member) > 0)
        return _S"Fire";
    if (CrewMember_bSuffocating(c->member))
        return _S"Air";
    if (CrewMember_bFighting(c->member))
        return _S"Fight";
    return _S"Other";
}

static void scanCrew(CrewState* c)
{
    int before = c->health;
    bool dead  = CrewMember_bDead(c->member);
    c->health  = healthLeft(c->member);
    if (c->health != before) {
        c->cause   = healthCause(c, before);
        c->changed = gs.gameTime;
    }
    c->shot = false;

    if (dead && !c->dead) {
        introduce(c);
        combatAdd(&Log_CrewDeath, c->ship, c->num, CrewMember_iRoomId(c->member), c->cause);
        c->logged = 0;
    } else if (c->health != c->logged &&
               (abs(c->health - c->logged) >= HEALTH_STEP || c->health == 0 || c->dead ||
                gs.gameTime - c->changed >= HEALTH_STILL)) {
        addHealth(c);
    }

    // someone who dies on the other ship is cloned on their own
    int onShip = CrewMember_currentShipId(c->member);
    if (onShip != c->onShip && !dead && !c->dead) {
        introduce(c);
        combatAdd(&Log_Teleport, c->ship, c->num, onShip, CrewMember_iRoomId(c->member));
    }
    c->onShip = onShip;
    c->dead   = dead;

    bool controlled = CrewMember_bMindControlled(c->member);
    if (controlled != c->controlled) {
        introduce(c);
        combatAdd(&Log_MindControl, c->ship, c->num, controlled);
        c->controlled = controlled;
    }
}

void crewStateScan(void)
{
    if (!(combatScans & SCAN_CREW))
        return;

    for (int i = saSize(crew.list) - 1; i >= 0; i--) {
        if (!inFactory(getCrew(i)->member))
            saRemove(&crew.list, i);
    }

    vector* members = CrewMemberFactory_crewMembers(CrewFactory);
    for (CrewMember** m = members->start; m < (CrewMember**)members->finish; m++) {
        if (CrewMember_isDrone(*m))
            continue;
        // boarders can come from an event, too, without a ship to fight
        if (!combatFight.active && CrewMember_iShipId(*m) != COMBAT_PLAYER &&
            CrewMember_currentShipId(*m) != COMBAT_PLAYER)
            continue;

        CrewState* c = findCrew(*m);
        if (!c) {
            if (CrewMember_bDead(*m) && !CrewMember_clone_ready(*m))
                continue;
            addCrew(*m);
            c = getCrew(saSize(crew.list) - 1);
        }

        if (combatFight.active && !c->introduced && !CrewMember_bDead(*m)) {
            c->health = healthLeft(*m);
            c->cause  = _S"Start";
            addHealth(c);
        }
        scanCrew(c);
    }
}

void crewStateGameOver(void)
{
    crewStateScan();
    for (int i = 0; i < saSize(crew.list); i++) {
        CrewState* c = getCrew(i);
        if (c->health > 0 || c->dead)
            continue;
        introduce(c);
        combatAdd(&Log_CrewDeath, c->ship, c->num, CrewMember_iRoomId(c->member), c->cause);
        c->dead = true;
    }
}

void crewStateSnapshot(void)
{
    for (int i = 0; i < saSize(crew.list); i++) {
        getCrew(i)->introduced = false;
        getCrew(i)->controlled = false;
        // where they are is logged if it isn't their own ship
        getCrew(i)->onShip = getCrew(i)->ship;
    }
}

void crewStateForgetEnemy(void)
{
    for (int i = saSize(crew.list) - 1; i >= 0; i--) {
        if (getCrew(i)->ship != COMBAT_PLAYER)
            saRemove(&crew.list, i);
    }
}

void crewStateReset(void)
{
    if (crew.init)
        saClear(&crew.list);
    crew.lastNum = 0;
}

void crewHitBegin(CrewMember* member)
{
    hit.member = combatLogging && combatScans & SCAN_CREW ? member : NULL;
    if (hit.member)
        hit.health = healthLeft(member);
}

void crewHitEnd(void)
{
    if (!hit.member)
        return;

    // drones aren't in the list
    CrewState* c = findCrew(hit.member);
    int amount   = hit.health - healthLeft(hit.member);
    if (c && amount != 0) {
        c->shot = true;
        introduce(c);
        combatAdd(&Log_CrewHit,
                  c->ship,
                  shotCurrent(),
                  c->num,
                  CrewMember_iRoomId(c->member),
                  amount);
    }
    hit.member = NULL;
}
