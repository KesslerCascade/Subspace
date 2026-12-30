#include "crew.h"
#include "control/runlog.h"
#include "ftl/crewmember.h"
#include "ftl/textlibrary.h"
#include "subspacegame.h"

typedef struct Crew {
    CrewMember* member;   // may already be deleted, look for it in the factory first
    string race;
    string name;
    string nameData;      // what the name was made from
    bool nameLiteral;
} Crew;

// in the same order as in the factory
static Crew* crew;
static int numCrew;
static int maxCrew;

static bool inFactory(vector* members, CrewMember* member)
{
    for (CrewMember** m = members->start; m < (CrewMember**)members->finish; m++) {
        if (*m == member)
            return true;
    }
    return false;
}

static bool isLost(CrewMember* member)
{
    return CrewMember_bDead(member) && !CrewMember_clone_ready(member);
}

static bool nameChanged(Crew* c)
{
    TextString* name = CrewMember_crewNameLong(c->member);
    return name->isLiteral != c->nameLiteral || !strEq(c->nameData, (strref)name->data.buf);
}

static void readName(Crew* c)
{
    TextString* name = CrewMember_crewNameLong(c->member);
    strDup(&c->nameData, (strref)name->data.buf);
    c->nameLiteral = name->isLiteral;

    if (name->isLiteral) {
        strDup(&c->name, c->nameData);
    } else {
        basic_string text;
        basic_string_reset(&text);
        GetText(&name->data, &text);
        strDup(&c->name, (strref)text.buf);
        basic_string_destroy(&text);
    }
}

// Which one it is of the crew with the same race and name, starting at 1. A saved game keeps their
// order, so this still finds the right one after loading it.
static int crewNumber(int idx)
{
    int num = 1;
    for (int i = 0; i < idx; i++) {
        if (strEq(crew[i].race, crew[idx].race) && strEq(crew[i].name, crew[idx].name))
            num++;
    }
    return num;
}

static void crewDestroy(Crew* c)
{
    strDestroy(&c->race);
    strDestroy(&c->name);
    strDestroy(&c->nameData);
}

static void crewAdd(CrewMember* member)
{
    if (numCrew == maxCrew) {
        maxCrew += 16;
        xaResize(&crew, maxCrew * sizeof(Crew));
    }

    Crew* c = &crew[numCrew++];
    memset(c, 0, sizeof(Crew));
    c->member = member;
    strDup(&c->race, (strref)CrewMember_species(member)->buf);
    readName(c);
}

static void crewRemove(int idx)
{
    crewDestroy(&crew[idx]);
    numCrew--;
    memmove(&crew[idx], &crew[idx + 1], (numCrew - idx) * sizeof(Crew));
}

static bool isTracked(CrewMember* member)
{
    for (int i = 0; i < numCrew; i++) {
        if (crew[i].member == member)
            return true;
    }
    return false;
}

void crewReset(void)
{
    for (int i = 0; i < numCrew; i++) crewDestroy(&crew[i]);
    numCrew = 0;
}

static void logLost(int idx, strref source)
{
    runLogSend(&Log_CrewRemove, source, crew[idx].race, crew[idx].name, crewNumber(idx));
}

void crewAllDied(void)
{
    while (numCrew > 0) {
        logLost(0, _S"Died");
        crewRemove(0);
    }
}

void crewScan(void)
{
    // everyone is deleted and created again while the ship is replaced
    if (gc.replacingShip || gc.creatingGame)
        return;

    vector* members = CrewMemberFactory_crewMembers(CrewFactory);

    for (int i = 0; i < numCrew;) {
        if (inFactory(members, crew[i].member) && !isLost(crew[i].member)) {
            i++;
            continue;
        }

        if (!gc.loadingGame)
            logLost(i, gc.curInvSource ? gc.curInvSource : _S"Died");
        crewRemove(i);
    }

    for (int i = 0; i < numCrew; i++) {
        if (!nameChanged(&crew[i]))
            continue;

        int num        = crewNumber(i);
        string oldname = 0;
        strDup(&oldname, crew[i].name);
        readName(&crew[i]);
        if (!gc.loadingGame && !strEq(oldname, crew[i].name))
            runLogSend(&Log_CrewRename, crew[i].race, oldname, crew[i].name, num);
        strDestroy(&oldname);
    }

    for (CrewMember** m = members->start; m < (CrewMember**)members->finish; m++) {
        if (CrewMember_iShipId(*m) != 0 || CrewMember_isDrone(*m) || isLost(*m) || isTracked(*m))
            continue;

        crewAdd(*m);
        if (!gc.loadingGame) {
            runLogSend(&Log_CrewAdd,
                       gc.curInvSource ? gc.curInvSource : _S"Other",
                       crew[numCrew - 1].race,
                       crew[numCrew - 1].name);
        }
    }
}
