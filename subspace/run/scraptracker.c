// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "run/scraptracker.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "control/controlserver.h"
#include "run/runinfo.h"

_objfactory_guaranteed ScrapItem*
ScrapItem_create(_In_opt_ strref type, _In_opt_ strref name, _In_opt_ strref location,
                 int64 sectorpoint, int64 savepoint)
{
    ScrapItem* self;
    self = objInstCreate(ScrapItem);

    strDup(&self->type, type);
    strDup(&self->name, name);
    strDup(&self->location, location);
    self->sectorpoint = sectorpoint;
    self->savepoint   = savepoint;

    objInstInit(self);

    return self;
}

_objfactory_guaranteed ScrapTracker* ScrapTracker_create(RunInfo* run)
{
    ScrapTracker* self;
    self = objInstCreate(ScrapTracker);

    self->ss  = run->ss;
    self->run = objGetWeak(RunInfo, run);

    objInstInit(self);

    // size so these top out at around 50% occupancy
    htInit(&self->beacons, int64, opaque(ScrapTotals), 200);
    htInit(&self->sectors, int64, opaque(ScrapTotals), 16);

    logrelaySubscribe(self->ss->runlog, self, _S"Scrap");
    logrelaySubscribe(self->ss->runlog, self, _S"InvAdd");
    logrelaySubscribe(self->ss->runlog, self, _S"InvValue");
    logrelaySubscribe(self->ss->runlog, self, _S"InvUse");
    logrelaySubscribe(self->ss->runlog, self, _S"InvMove");
    logrelaySubscribe(self->ss->runlog, self, _S"InvRemove");
    logrelaySubscribe(self->ss->runlog, self, _S"Sector");
    logrelaySubscribe(self->ss->runlog, self, _S"Jump");
    logrelaySubscribe(self->ss->runlog, self, _S"Wait");

    return self;
}

_objfactory_guaranteed ScrapTracker* ScrapTracker_createDetached(Subspace* ss)
{
    ScrapTracker* self;
    self = objInstCreate(ScrapTracker);

    self->ss       = ss;
    self->detached = true;

    objInstInit(self);

    htInit(&self->beacons, int64, opaque(ScrapTotals), 200);
    htInit(&self->sectors, int64, opaque(ScrapTotals), 16);

    return self;
}

_objinit_guaranteed bool ScrapTracker_init(_In_ ScrapTracker* self)
{
    // Autogen begins -----
    rwlockInit(&self->lock);
    saInit(&self->items, object, 1);
    return true;
    // Autogen ends -------
}

void ScrapTracker_reset(_In_ ScrapTracker* self)
{
    withWriteLock (&self->lock) {
        htClear(&self->beacons);
        htClear(&self->sectors);
        saClear(&self->items);
        memset(&self->total, 0, sizeof(self->total));
    }
    if (!self->detached)
        ssuiNotify(self->ss->ui, _S"Scrap_Reset", stvNone);
}

bool ScrapTracker_getTotal(_In_ ScrapTracker* self, ScrapTotals* out)
{
    withReadLock (&self->lock) {
        memcpy(out, &self->total, sizeof(ScrapTotals));
    }
    return true;
}

bool ScrapTracker_getBeacon(_In_ ScrapTracker* self, int64 savepoint, ScrapTotals* out)
{
    bool ret = false;
    withReadLock (&self->lock) {
        ret = htFind(self->beacons, int64, savepoint, opaque, out);
    }
    return ret;
}

bool ScrapTracker_getSector(_In_ ScrapTracker* self, int64 sectorpoint, ScrapTotals* out)
{
    bool ret = false;
    withReadLock (&self->lock) {
        ret = htFind(self->sectors, int64, sectorpoint, opaque, out);
    }
    return ret;
}

static void ScrapTotalAggregate(ScrapTotals* dest, ScrapTotals* src)
{
    dest->rewards += src->rewards;
    dest->rawrewards += src->rawrewards;
    dest->eventloss += src->eventloss;

    dest->dropvalue += src->dropvalue;
    dest->rawdropvalue += src->rawdropvalue;

    dest->storesold += src->storesold;
    dest->storebought += src->storebought;
    dest->storerepair += src->storerepair;

    dest->sysupg += src->sysupg;
    dest->powerupg += src->powerupg;
}

static void ScrapTotalAddToHash(hashtable* tbl, int64 key, ScrapTotals* src)
{
    htelem elem = htFind(*tbl, int64, key, none, NULL);
    if (!elem) {
        ScrapTotals nt = { 0 };
        elem           = htInsert(tbl, int64, key, opaque, nt);
    }

    ScrapTotals* dest = hteValPtr(*tbl, opaque, elem);
    ScrapTotalAggregate(dest, src);
}

static void addDelta(ScrapTracker* self, int64 sectorpoint, int64 savepoint, ScrapTotals* delta,
                     bool replay)
{
    withWriteLock (&self->lock) {
        ScrapTotalAddToHash(&self->beacons, savepoint, delta);
        ScrapTotalAddToHash(&self->sectors, sectorpoint, delta);
        ScrapTotalAggregate(&self->total, delta);
    }

    if (!self->detached)
        ssuiNotify(self->ss->ui,
                   _S"Scrap_Update",
                   stvar(int64, savepoint),
                   stvar(int64, sectorpoint),
                   stvar(bool, replay));
}

// Finds the most recently added item of that name and location, or anywhere if it isn't there. The
// game process picks the one to move or remove in the same way.
static int findItem(ScrapTracker* self, LogEnt* ent, strref location)
{
    strref type = cfieldString(ent->params, _S"type");
    strref name = cfieldString(ent->params, _S"name");
    int ret     = -1;

    for (int i = saSize(self->items) - 1; i >= 0; --i) {
        ScrapItem* item = self->items.a[i];
        if (!strEq(item->type, type) || !strEq(item->name, name))
            continue;
        if (strEq(item->location, location))
            return i;
        if (ret < 0)
            ret = i;
    }
    return ret;
}

// Finds the item that an InvUse is about
static int findUsed(ScrapTracker* self, LogEnt* ent)
{
    strref type     = cfieldString(ent->params, _S"type");
    strref name     = cfieldString(ent->params, _S"name");
    strref location = cfieldString(ent->params, _S"location");
    int32 number    = cfieldValD(int32, ent->params, _S"number", 1);

    foreach (sarray, idx, ScrapItem*, item, self->items) {
        if (strEq(item->type, type) && strEq(item->name, name) && strEq(item->location, location) &&
            --number <= 0)
            return idx;
    }
    return findItem(self, ent, location);
}

// Finds the most recently added item of that name that doesn't have a price yet
static int findUnpriced(ScrapTracker* self, LogEnt* ent)
{
    strref type = cfieldString(ent->params, _S"type");
    strref name = cfieldString(ent->params, _S"name");

    for (int i = saSize(self->items) - 1; i >= 0; --i) {
        ScrapItem* item = self->items.a[i];
        if (item->price == 0 && strEq(item->type, type) && strEq(item->name, name))
            return i;
    }
    return -1;
}

static bool itemInstalled(ScrapItem* item)
{
    return strEq(item->location, _S"Weapons") || strEq(item->location, _S"Drones") ||
        strEq(item->location, _S"Augments");
}

// What an item that is still on the ship counts for
static int32 itemValue(ScrapItem* item)
{
    return (item->used || (!item->useslogged && itemInstalled(item))) ? item->price : 0;
}

// Changes what an item counts for, at the beacon where it was found
static void countItem(ScrapTracker* self, ScrapItem* item, int32 value, bool replay)
{
    ScrapTotals delta = { .dropvalue = value - item->counted };
    item->counted     = value;

    if (delta.dropvalue != 0)
        addDelta(self, item->sectorpoint, item->savepoint, &delta, replay);
}

void ScrapTracker_logNotify(_In_ ScrapTracker* self, LogEnt* ent, bool replay)
{
    if (ent->spec == &Log_Scrap) {
        ScrapTotals delta = { 0 };

        strref source = cfieldString(ent->params, _S"source");
        int amount    = cfieldValD(int32, ent->params, _S"amount", 0);
        int rawamount = cfieldValD(int32, ent->params, _S"rawamount", 0);

        if (strEq(source, _S"Event")) {
            if (amount > 0) {
                delta.rewards    = amount;
                delta.rawrewards = rawamount;
            } else if (amount < 0) {
                delta.eventloss = -amount;
            }
        } else if (strEq(source, _S"Store") || strEq(source, _S"StoreSystem") ||
                   strEq(source, _S"StoreCrew")) {
            delta.storebought = -amount;
        } else if (strEq(source, _S"Sell")) {
            delta.storesold = amount;
        } else if (strEq(source, _S"Repair")) {
            delta.storerepair = -amount;
        } else if (strEq(source, _S"SystemUpgrade")) {
            delta.sysupg = -amount;
        } else if (strEq(source, _S"PowerUpgrade")) {
            delta.powerupg = -amount;
        }

        addDelta(self, ent->sectorpoint, ent->savepoint, &delta, replay);
    } else if (ent->spec == &Log_InvAdd) {
        ScrapItem* item = scrapitemCreate(cfieldString(ent->params, _S"type"),
                                          cfieldString(ent->params, _S"name"),
                                          cfieldString(ent->params, _S"location"),
                                          ent->sectorpoint,
                                          ent->savepoint);
        saPushC(&self->items, object, &item);
    } else if (ent->spec == &Log_InvValue) {
        int idx = findUnpriced(self, ent);
        if (idx >= 0) {
            ScrapItem* item = self->items.a[idx];
            item->price     = cfieldValD(int32, ent->params, _S"value", 0);
            // a bool in the message, but an int from the database
            item->useslogged = cfieldValD(int32, ent->params, _S"useslogged", 0) != 0;

            ScrapTotals delta = { .rawdropvalue = item->price };
            addDelta(self, item->sectorpoint, item->savepoint, &delta, replay);
            countItem(self, item, itemValue(item), replay);
        }
    } else if (ent->spec == &Log_InvUse) {
        int idx = findUsed(self, ent);
        if (idx >= 0) {
            ScrapItem* item = self->items.a[idx];
            item->used      = true;
            countItem(self, item, itemValue(item), replay);
        }
    } else if (ent->spec == &Log_InvMove) {
        int idx = findItem(self, ent, cfieldString(ent->params, _S"from"));
        if (idx >= 0) {
            ScrapItem* item = self->items.a[idx];
            strDup(&item->location, cfieldString(ent->params, _S"to"));
            countItem(self, item, itemValue(item), replay);
        }
    } else if (ent->spec == &Log_InvRemove) {
        int idx = findItem(self, ent, cfieldString(ent->params, _S"location"));
        if (idx >= 0) {
            ScrapItem* item = self->items.a[idx];
            // stores buy for half of the price
            if (strEq(cfieldString(ent->params, _S"disp"), _S"Sell"))
                countItem(self, item, item->price / 2, replay);
            else
                countItem(self, item, item->used ? item->price : 0, replay);
            saRemove(&self->items, idx);
        }
    } else if (ent->spec == &Log_Jump || ent->spec == &Log_Wait) {
        // Items are often put in a free slot when they are found, so being installed only counts as
        // use for good when the ship leaves with them.
        foreach (sarray, idx, ScrapItem*, item, self->items) {
            if (!item->useslogged && itemInstalled(item))
                item->used = true;
        }
    } else if (ent->spec == &Log_Sector) {
        // when entering a new sector, pre-create the aggregate entries in the hashes so they
        // already exist
        ScrapTotals delta = { 0 };
        withWriteLock (&self->lock) {
            ScrapTotalAddToHash(&self->sectors, ent->sectorpoint, &delta);
        }

        // this helps keep the UI updated
        if (!self->detached)
            ssuiNotify(self->ss->ui,
                       _S"Scrap_Update",
                       stvar(int64, ent->savepoint),
                       stvar(int64, ent->sectorpoint),
                       stvar(bool, replay));
    }
}

void ScrapTracker_logReset(_In_ ScrapTracker* self)
{
    scraptrackerReset(self);
}

void ScrapTracker_logReplayComplete(_In_ ScrapTracker* self)
{
    if (!self->detached)
        ssuiNotify(self->ss->ui, _S"Scrap_Refresh", stvNone);
}

void ScrapTracker_destroy(_In_ ScrapTracker* self)
{
    // Autogen begins -----
    objDestroyWeak(&self->run);
    rwlockDestroy(&self->lock);
    htDestroy(&self->sectors);
    htDestroy(&self->beacons);
    saDestroy(&self->items);
    // Autogen ends -------
}

void ScrapItem_destroy(_In_ ScrapItem* self)
{
    // Autogen begins -----
    strDestroy(&self->type);
    strDestroy(&self->name);
    strDestroy(&self->location);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "run/scraptracker.auto.inc"
// clang-format on
// Autogen ends -------
