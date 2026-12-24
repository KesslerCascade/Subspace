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
ScrapItem_create(_In_opt_ strref type, _In_opt_ strref name, int64 sectorpoint, int64 savepoint)
{
    ScrapItem* self;
    self = objInstCreate(ScrapItem);

    strDup(&self->type, type);
    strDup(&self->name, name);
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
    logrelaySubscribe(self->ss->runlog, self, _S"InvRemove");
    logrelaySubscribe(self->ss->runlog, self, _S"Sector");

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

    ssuiNotify(self->ss->ui,
               _S"Scrap_Update",
               stvar(int64, savepoint),
               stvar(int64, sectorpoint),
               stvar(bool, replay));
}

// Finds the most recently added item of that name, optionally only one without a value
static int findItem(ScrapTracker* self, strref type, strref name, bool novalue)
{
    for (int i = saSize(self->items) - 1; i >= 0; --i) {
        ScrapItem* item = self->items.a[i];
        if (strEq(item->type, type) && strEq(item->name, name) && !(novalue && item->value != 0))
            return i;
    }
    return -1;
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
                                          ent->sectorpoint,
                                          ent->savepoint);
        withWriteLock (&self->lock) {
            saPushC(&self->items, object, &item);
        }
    } else if (ent->spec == &Log_InvValue) {
        int value = cfieldValD(int32, ent->params, _S"value", 0);

        withWriteLock (&self->lock) {
            int idx = findItem(self,
                               cfieldString(ent->params, _S"type"),
                               cfieldString(ent->params, _S"name"),
                               true);
            if (idx >= 0)
                self->items.a[idx]->value = value;
        }

        ScrapTotals delta = { .dropvalue = value, .rawdropvalue = value };
        addDelta(self, ent->sectorpoint, ent->savepoint, &delta, replay);
    } else if (ent->spec == &Log_InvRemove) {
        ScrapTotals delta = { 0 };
        int64 sectorpoint = 0, savepoint = 0;

        withWriteLock (&self->lock) {
            int idx = findItem(self,
                               cfieldString(ent->params, _S"type"),
                               cfieldString(ent->params, _S"name"),
                               false);
            if (idx >= 0) {
                ScrapItem* item = self->items.a[idx];
                delta.dropvalue = -item->value;
                sectorpoint     = item->sectorpoint;
                savepoint       = item->savepoint;
                saRemove(&self->items, idx);
            }
        }

        // it no longer counts where it was found
        if (delta.dropvalue != 0)
            addDelta(self, sectorpoint, savepoint, &delta, replay);
    } else if (ent->spec == &Log_Sector) {
        // when entering a new sector, pre-create the aggregate entries in the hashes so they
        // already exist
        ScrapTotals delta = { 0 };
        withWriteLock (&self->lock) {
            ScrapTotalAddToHash(&self->sectors, ent->sectorpoint, &delta);
        }

        // this helps keep the UI updated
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
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "run/scraptracker.auto.inc"
// clang-format on
// Autogen ends -------
