// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "run/summarytracker.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "control/controlserver.h"
#include "gamedata/blueprint.h"
#include "gamedata/gamedata.h"
#include "run/runinfo.h"

// Every ship of the player's has this much, unless a mod changes it
#define DEFAULT_HULL 30

static const char* summaryLogs[] = { "Start",     "Sector",    "Event",      "Store",
                                     "Scrap",     "Resource",  "HullDamage", "InvAdd",
                                     "InvMove",   "InvRemove", "SystemAdd",  "CrewHire",
                                     "CrewAdd",   "CrewRemove", "CrewRename", "Victory",
                                     "Defeat",    "Upgrade" };

_objfactory_guaranteed SummaryLine*
SummaryLine_create(SummaryKind kind, _In_opt_ strref type, _In_opt_ strref name)
{
    SummaryLine* self;
    self = objInstCreate(SummaryLine);

    self->kind = kind;
    strDup(&self->type, type);
    strDup(&self->name, name);

    objInstInit(self);
    return self;
}

_objfactory_guaranteed SummaryUpgrade* SummaryUpgrade_create(_In_opt_ strref name, int32 from)
{
    SummaryUpgrade* self;
    self = objInstCreate(SummaryUpgrade);

    strDup(&self->name, name);
    self->from = self->to = from;

    objInstInit(self);
    return self;
}

_objfactory_guaranteed SummarySector* SummarySector_create(int64 sectorpoint)
{
    SummarySector* self;
    self = objInstCreate(SummarySector);

    self->sectorpoint = sectorpoint;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool SummarySector_init(_In_ SummarySector* self)
{
    // Autogen begins -----
    saInit(&self->lines, object, 1);
    saInit(&self->upgrades, object, 1);
    return true;
    // Autogen ends -------
}

_objfactory_guaranteed SummaryDeal* SummaryDeal_create(int32 amount, int64 sectorpoint,
                                                       int64 savepoint)
{
    SummaryDeal* self;
    self = objInstCreate(SummaryDeal);

    self->amount      = amount;
    self->sectorpoint = sectorpoint;
    self->savepoint   = savepoint;

    objInstInit(self);
    return self;
}

_objfactory_guaranteed SummaryTracker* SummaryTracker_create(RunInfo* run)
{
    SummaryTracker* self;
    self = objInstCreate(SummaryTracker);

    self->ss = run->ss;

    objInstInit(self);

    for (int i = 0; i < sizeof(summaryLogs) / sizeof(summaryLogs[0]); i++) {
        logrelaySubscribe(self->ss->runlog, self, (strref)summaryLogs[i]);
    }

    return self;
}

_objfactory_guaranteed SummaryTracker* SummaryTracker_createDetached(Subspace* ss)
{
    SummaryTracker* self;
    self = objInstCreate(SummaryTracker);

    self->ss       = ss;
    self->detached = true;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool SummaryTracker_init(_In_ SummaryTracker* self)
{
    // Autogen begins -----
    rwlockInit(&self->lock);
    saInit(&self->sectors, object, 1);
    saInit(&self->start, object, 1);
    saInit(&self->aboard, object, 1);
    saInit(&self->deals, object, 1);
    return true;
    // Autogen ends -------
}

void SummaryTracker_clear(_In_ SummaryTracker* self)
{
    withWriteLock (&self->lock) {
        saClear(&self->sectors);
        saClear(&self->start);
        saClear(&self->aboard);
        saClear(&self->deals);
        self->spentstore = self->spentsystem = self->spentcrew = 0;
        self->storepoint = 0;
    }
}

static Blueprint* findBlueprint(SummaryTracker* self, strref type, strref name)
{
    GameData* data = subspaceData(self->ss);
    Blueprint* ret = data ? gamedataGetBlueprint(data, type, name) : NULL;
    objRelease(&data);
    return ret;
}

// Gets the totals of a sector, which go on from those of the one before if it's new
static SummarySector* findSector(SummaryTracker* self, int64 sectorpoint)
{
    for (int i = saSize(self->sectors) - 1; i >= 0; --i) {
        if (self->sectors.a[i]->sectorpoint == sectorpoint)
            return self->sectors.a[i];
    }

    SummarySector* sec = summarysectorCreate(sectorpoint);
    if (saSize(self->sectors) > 0) {
        SummaryTotals* last      = &self->sectors.a[saSize(self->sectors) - 1]->totals;
        sec->totals.haveresources = last->haveresources;
        sec->totals.havestores    = last->havestores;
        sec->totals.havehull      = last->havehull;
        sec->totals.hull          = last->hull;
        sec->totals.hullmax       = last->hullmax;

        sec->totals.fuel.start = sec->totals.fuel.end = last->fuel.end;
        sec->totals.missiles.start = sec->totals.missiles.end = last->missiles.end;
        sec->totals.drones.start = sec->totals.drones.end = last->drones.end;
    }
    saPush(&self->sectors, object, sec);

    SummarySector* ret = sec;   // the array keeps it
    objRelease(&sec);
    return ret;
}

static void addLine(SummaryTracker* self, sa_SummaryLine* list, SummaryLine** line, bool follow)
{
    saPush(list, object, *line);
    if (follow)
        saPush(&self->aboard, object, *line);
    objRelease(line);
}

// Finds a payment or an income of that amount at the last few beacons. Older logs have a purchase or
// a sale only when the next beacon is reached.
static bool takeDeal(SummaryTracker* self, int32 amount, int64 savepoint, int64* sectorpoint)
{
    if (amount == 0)
        return false;

    foreach (sarray, idx, SummaryDeal*, deal, self->deals) {
        if (deal->amount == amount && SPOINT_NUM(deal->savepoint) >= SPOINT_NUM(savepoint) - 2) {
            *sectorpoint = deal->sectorpoint;
            saRemove(&self->deals, idx);
            return true;
        }
    }
    return false;
}

static void processScrap(SummaryTracker* self, LogEnt* ent, SummaryTotals* tot)
{
    strref source = cfieldString(ent->params, _S"source");
    int32 amount  = cfieldValD(int32, ent->params, _S"amount", 0);

    if (amount < 0)
        tot->scrapspent -= amount;
    else if (strEq(source, _S"Event"))
        tot->scrapcollected += amount;
    else
        tot->scrapsold += amount;

    if (strEq(source, _S"Store")) {
        self->spentstore = -amount;
    } else if (strEq(source, _S"StoreSystem")) {
        self->spentsystem = -amount;
    } else if (strEq(source, _S"StoreCrew")) {
        self->spentcrew = -amount;
    } else if (strEq(source, _S"Sell")) {
        // comes right after what was sold is removed
        foreach (sarray, idx, SummaryLine*, line, self->aboard) {
            if (line->fate == SUMFATE_Sold) {
                line->soldfor = amount;
                saRemove(&self->aboard, idx);
                break;
            }
        }
    } else if (strEq(source, _S"Other")) {
        SummaryDeal* deal = summarydealCreate(amount, ent->sectorpoint, ent->savepoint);
        saPushC(&self->deals, object, &deal);
    }
}

static void processResource(LogEnt* ent, SummaryTotals* tot)
{
    strref type  = cfieldString(ent->params, _S"type");
    int32 amount = cfieldValD(int32, ent->params, _S"amount", 0);
    int32 total  = cfieldValD(int32, ent->params, _S"total", 0);

    SummaryResource* res;
    if (strEq(type, _S"Fuel"))
        res = &tot->fuel;
    else if (strEq(type, _S"Missiles"))
        res = &tot->missiles;
    else if (strEq(type, _S"Drones"))
        res = &tot->drones;
    else
        return;

    if (strEq(cfieldString(ent->params, _S"source"), _S"Starting")) {
        *res = (SummaryResource){ .start = total, .end = total };
    } else {
        // what the log didn't have before, such as when it only starts in the middle of a run
        res->start += total - amount - res->end;
        if (amount > 0)
            res->gained += amount;
        else
            res->used -= amount;
        res->end = total;
    }
    tot->haveresources = true;
}

static void processHull(LogEnt* ent, SummaryTotals* tot)
{
    int32 amount = cfieldValD(int32, ent->params, _S"amount", 0);
    if (amount > 0)
        tot->damage += amount;
    else
        tot->repaired -= amount;
    tot->hull = clamp(tot->hull - amount, 0, tot->hullmax);
}

static SummaryFate locationFate(strref location)
{
    return strEq(location, _S"Weapons") || strEq(location, _S"Drones") ||
            strEq(location, _S"Augments") ?
        SUMFATE_Installed :
        SUMFATE_Cargo;
}

// Finds the most recently added item of that name and location, or anywhere if it isn't there, as
// the game process does
static int findItem(SummaryTracker* self, LogEnt* ent, strref location)
{
    strref type = cfieldString(ent->params, _S"type");
    strref name = cfieldString(ent->params, _S"name");
    int ret     = -1;

    for (int i = saSize(self->aboard) - 1; i >= 0; --i) {
        SummaryLine* line = self->aboard.a[i];
        if (line->kind != SUMMARY_Item || line->fate >= SUMFATE_Sold || !strEq(line->type, type) ||
            !strEq(line->name, name))
            continue;
        if (strEq(line->location, location))
            return i;
        if (ret < 0)
            ret = i;
    }
    return ret;
}

static int32 blueprintCost(SummaryTracker* self, LogEnt* ent)
{
    Blueprint* bp = findBlueprint(self,
                                  cfieldString(ent->params, _S"type"),
                                  cfieldString(ent->params, _S"name"));
    int32 ret     = bp ? bp->cost : 0;
    objRelease(&bp);
    return ret;
}

static void processItemAdd(SummaryTracker* self, LogEnt* ent, SummarySector* sec)
{
    strref source     = cfieldString(ent->params, _S"source");
    strref location   = cfieldString(ent->params, _S"location");
    SummaryLine* line = summarylineCreate(SUMMARY_Item,
                                          cfieldString(ent->params, _S"type"),
                                          cfieldString(ent->params, _S"name"));
    strDup(&line->location, location);
    line->fate = locationFate(location);

    if (strEq(source, _S"Starting")) {
        addLine(self, &self->start, &line, true);
        return;
    }

    if (strEq(source, _S"Store")) {
        line->bought     = true;
        line->paid       = self->spentstore;
        self->spentstore = 0;
    } else if (strEq(source, _S"Other")) {
        int32 cost = blueprintCost(self, ent);
        int64 where;
        if (takeDeal(self, -cost, ent->savepoint, &where)) {
            line->bought = true;
            line->paid   = cost;
            sec          = findSector(self, where);
        }
    }
    addLine(self, &sec->lines, &line, true);
}

static void processItemRemove(SummaryTracker* self, LogEnt* ent)
{
    int idx = findItem(self, ent, cfieldString(ent->params, _S"location"));
    if (idx < 0)
        return;

    SummaryLine* line = self->aboard.a[idx];
    strref disp       = cfieldString(ent->params, _S"disp");
    line->fatesector  = ent->sectorpoint;
    if (strEq(disp, _S"Sell")) {
        line->fate = SUMFATE_Sold;
        return;   // still needs its price
    }

    line->fate = SUMFATE_Lost;
    if (strEq(disp, _S"Other")) {
        // stores buy for half of the price
        int32 price = blueprintCost(self, ent) / 2;
        if (takeDeal(self, price, ent->savepoint, &line->fatesector)) {
            line->fate    = SUMFATE_Sold;
            line->soldfor = price;
        }
    }
    saRemove(&self->aboard, idx);
}

static int findCrew(SummaryTracker* self, strref race, strref name, int32 number)
{
    foreach (sarray, idx, SummaryLine*, line, self->aboard) {
        if (line->kind == SUMMARY_Crew && strEq(line->type, race) && strEq(line->name, name) &&
            --number <= 0)
            return idx;
    }
    return -1;
}

static void processCrewAdd(SummaryTracker* self, LogEnt* ent, SummarySector* sec)
{
    strref source     = cfieldString(ent->params, _S"source");
    SummaryLine* line = summarylineCreate(SUMMARY_Crew,
                                          cfieldString(ent->params, _S"race"),
                                          cfieldString(ent->params, _S"name"));
    if (strEq(source, _S"Starting")) {
        // stores are in the log if the crew is
        sec->totals.havestores = true;
        addLine(self, &self->start, &line, true);
        return;
    }

    if (strEq(source, _S"Store")) {
        line->bought    = true;
        line->paid      = self->spentcrew;
        self->spentcrew = 0;
    }
    addLine(self, &sec->lines, &line, true);
}

static void processCrewRemove(SummaryTracker* self, LogEnt* ent)
{
    int idx = findCrew(self,
                       cfieldString(ent->params, _S"race"),
                       cfieldString(ent->params, _S"name"),
                       cfieldValD(int32, ent->params, _S"number", 1));
    if (idx < 0)
        return;

    SummaryLine* line = self->aboard.a[idx];
    line->fatesector  = ent->sectorpoint;
    line->fate        = strEq(cfieldString(ent->params, _S"source"), _S"Dismissed") ?
               SUMFATE_Dismissed :
               SUMFATE_Died;
    saRemove(&self->aboard, idx);
}

static void processUpgrade(LogEnt* ent, SummarySector* sec)
{
    strref name         = cfieldString(ent->params, _S"name");
    SummaryUpgrade* upg = NULL;
    foreach (sarray, idx, SummaryUpgrade*, u, sec->upgrades) {
        if (strEq(u->name, name))
            upg = u;
    }
    if (!upg) {
        SummaryUpgrade* add = summaryupgradeCreate(name, cfieldValD(int32, ent->params, _S"from", 0));
        upg                 = add;   // the array keeps it
        saPushC(&sec->upgrades, object, &add);
    }
    upg->to = max(upg->to, cfieldValD(int32, ent->params, _S"to", 0));
    upg->cost += cfieldValD(int32, ent->params, _S"cost", 0);
}

static void process(SummaryTracker* self, LogEnt* ent)
{
    SummarySector* sec = findSector(self, ent->sectorpoint);
    SummaryTotals* tot = &sec->totals;

    if (ent->spec == &Log_Start) {
        // without this, the log doesn't have the run from its beginning, so the hull isn't known
        Blueprint* bp = findBlueprint(self, _S"Ship", cfieldString(ent->params, _S"ship"));
        tot->havehull = true;
        tot->hullmax  = bp && bp->health > 0 ? bp->health : DEFAULT_HULL;
        tot->hull     = tot->hullmax;
        objRelease(&bp);
    } else if (ent->spec == &Log_Sector) {
        strDup(&sec->type, cfieldString(ent->params, _S"type"));
    } else if (ent->spec == &Log_Store) {
        tot->havestores = true;
        // FTL can make the store of a beacon again when it loads a saved game
        if (ent->savepoint != self->storepoint)
            tot->stores++;
        self->storepoint = ent->savepoint;
    } else if (ent->spec == &Log_Scrap) {
        processScrap(self, ent, tot);
    } else if (ent->spec == &Log_Resource) {
        processResource(ent, tot);
    } else if (ent->spec == &Log_HullDamage) {
        processHull(ent, tot);
    } else if (ent->spec == &Log_InvAdd) {
        processItemAdd(self, ent, sec);
    } else if (ent->spec == &Log_InvMove) {
        int idx = findItem(self, ent, cfieldString(ent->params, _S"from"));
        if (idx >= 0) {
            SummaryLine* line = self->aboard.a[idx];
            strDup(&line->location, cfieldString(ent->params, _S"to"));
            line->fate = locationFate(line->location);
        }
    } else if (ent->spec == &Log_InvRemove) {
        processItemRemove(self, ent);
    } else if (ent->spec == &Log_SystemAdd) {
        strref source = cfieldString(ent->params, _S"source");
        if (strEq(source, _S"Starting"))
            return;

        SummaryLine* line = summarylineCreate(SUMMARY_System,
                                              NULL,
                                              cfieldString(ent->params, _S"name"));
        if (strEq(source, _S"Store")) {
            line->bought      = true;
            line->paid        = self->spentsystem;
            self->spentsystem = 0;
        }
        addLine(self, &sec->lines, &line, false);
    } else if (ent->spec == &Log_Upgrade) {
        processUpgrade(ent, sec);
    } else if (ent->spec == &Log_CrewHire) {
        SummaryLine* line = summarylineCreate(SUMMARY_Crew,
                                              cfieldString(ent->params, _S"race"),
                                              NULL);
        line->bought      = true;
        line->paid        = self->spentcrew;
        self->spentcrew   = 0;
        addLine(self, &sec->lines, &line, false);
    } else if (ent->spec == &Log_CrewAdd) {
        processCrewAdd(self, ent, sec);
    } else if (ent->spec == &Log_CrewRemove) {
        processCrewRemove(self, ent);
    } else if (ent->spec == &Log_CrewRename) {
        int idx = findCrew(self,
                           cfieldString(ent->params, _S"race"),
                           cfieldString(ent->params, _S"from"),
                           cfieldValD(int32, ent->params, _S"number", 1));
        if (idx >= 0)
            strDup(&self->aboard.a[idx]->name, cfieldString(ent->params, _S"to"));
    } else if (ent->spec == &Log_Victory || ent->spec == &Log_Defeat) {
        SummaryLine* line = summarylineCreate(
            ent->spec == &Log_Victory ? SUMMARY_Victory : SUMMARY_Defeat,
            NULL,
            NULL);
        addLine(self, &sec->lines, &line, false);
    }
}

void SummaryTracker_logNotify(_In_ SummaryTracker* self, LogEnt* ent, bool replay)
{
    withWriteLock (&self->lock) {
        process(self, ent);
    }

    if (!replay && !self->detached)
        ssuiNotify(self->ss->ui, _S"Summary_Update", stvNone);
}

void SummaryTracker_logReset(_In_ SummaryTracker* self)
{
    summarytrackerClear(self);
    if (!self->detached)
        ssuiNotify(self->ss->ui, _S"Summary_Update", stvNone);
}

void SummaryTracker_logReplayComplete(_In_ SummaryTracker* self)
{
    if (!self->detached)
        ssuiNotify(self->ss->ui, _S"Summary_Update", stvNone);
}

void SummaryLine_destroy(_In_ SummaryLine* self)
{
    // Autogen begins -----
    strDestroy(&self->type);
    strDestroy(&self->name);
    strDestroy(&self->location);
    // Autogen ends -------
}

void SummarySector_destroy(_In_ SummarySector* self)
{
    // Autogen begins -----
    strDestroy(&self->type);
    saDestroy(&self->lines);
    saDestroy(&self->upgrades);
    // Autogen ends -------
}

void SummaryTracker_destroy(_In_ SummaryTracker* self)
{
    // Autogen begins -----
    rwlockDestroy(&self->lock);
    saDestroy(&self->sectors);
    saDestroy(&self->start);
    saDestroy(&self->aboard);
    saDestroy(&self->deals);
    // Autogen ends -------
}

void SummaryUpgrade_destroy(_In_ SummaryUpgrade* self)
{
    // Autogen begins -----
    strDestroy(&self->name);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "run/summarytracker.auto.inc"
// clang-format on
// Autogen ends -------
