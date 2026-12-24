#include "control/runlog.h"
#include "feature/feature.h"
#include "feature/runtracker.h"
#include "ftl/blueprintmanager.h"
#include "ftl/storebox.h"
#include "hook/hook.h"
#include "inventory/inventory.h"
#include "inventory/resources.h"
#include "inventory/systems.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

// Everything that a store sells

static EventSource storesrc_scrap;
static EventSource storesrc_inv;
static EventSource storesrc_res;
static EventSource storesrc_damage;

// SystemStoreBox::Confirm may call SystemStoreBox::Purchase
static int depth;

static void scan(void)
{
    if (RunTracker_feature.enabled) {
        invScan();
        resourceScan();
        systemScan();
    }
}

static void purchaseBegin(strref scrapsrc)
{
    if (depth++ > 0)
        return;

    // log anything else that changed first
    scan();

    eventSourceSet(Scrap, &storesrc_scrap, scrapsrc);
    eventSourceSet(Inv, &storesrc_inv, _S"Store");
    eventSourceSet(Resource, &storesrc_res, _S"Store");
    eventSourceSet(Damage, &storesrc_damage, _S"Store");
}

static void purchaseEnd(void)
{
    if (--depth > 0)
        return;

    scan();

    eventSourceFinish(Scrap, &storesrc_scrap);
    eventSourceFinish(Inv, &storesrc_inv);
    eventSourceFinish(Resource, &storesrc_res);
    eventSourceFinish(Damage, &storesrc_damage);
}

// ---- Hooks ----------------

int subspace_AugmentStoreBox_Purchase_pre(AugmentStoreBox* self)
{
    purchaseBegin(_S"Store");
    return 1;
}

void subspace_AugmentStoreBox_Purchase_post(AugmentStoreBox* self)
{
    purchaseEnd();
}

int subspace_DroneStoreBox_Purchase_pre(DroneStoreBox* self)
{
    purchaseBegin(_S"Store");
    return 1;
}

void subspace_DroneStoreBox_Purchase_post(DroneStoreBox* self)
{
    purchaseEnd();
}

int subspace_ItemStoreBox_Purchase_pre(ItemStoreBox* self)
{
    purchaseBegin(_S"Store");
    return 1;
}

void subspace_ItemStoreBox_Purchase_post(ItemStoreBox* self)
{
    purchaseEnd();
}

int subspace_RepairStoreBox_Purchase_pre(RepairStoreBox* self)
{
    purchaseBegin(_S"Repair");
    return 1;
}

void subspace_RepairStoreBox_Purchase_post(RepairStoreBox* self)
{
    purchaseEnd();
}

int subspace_SystemStoreBox_Purchase_pre(SystemStoreBox* self)
{
    purchaseBegin(_S"StoreSystem");
    return 1;
}

void subspace_SystemStoreBox_Purchase_post(SystemStoreBox* self)
{
    purchaseEnd();
}

int subspace_WeaponStoreBox_Purchase_pre(WeaponStoreBox* self)
{
    purchaseBegin(_S"Store");
    return 1;
}

void subspace_WeaponStoreBox_Purchase_post(WeaponStoreBox* self)
{
    purchaseEnd();
}

int subspace_CrewStoreBox_Purchase_pre(CrewStoreBox* self)
{
    purchaseBegin(_S"StoreCrew");
    if (RunTracker_feature.enabled)
        runLogSend(&Log_CrewHire, Blueprint_name(CrewStoreBox_blueprint(self))->buf);
    return 1;
}

void subspace_CrewStoreBox_Purchase_post(CrewStoreBox* self)
{
    purchaseEnd();
}

// Systems are bought here after the player confirms it
int subspace_SystemStoreBox_Confirm_pre(SystemStoreBox* self, bool val)
{
    purchaseBegin(_S"StoreSystem");
    return 1;
}

void subspace_SystemStoreBox_Confirm_post(SystemStoreBox* self, bool val)
{
    purchaseEnd();
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        AugmentStoreBox_Purchase,
                        subspace_AugmentStoreBox_Purchase_pre,
                        subspace_AugmentStoreBox_Purchase_post) &&
        hookFunction(base,
                     CrewStoreBox_Purchase,
                     subspace_CrewStoreBox_Purchase_pre,
                     subspace_CrewStoreBox_Purchase_post) &&
        hookFunction(base,
                     DroneStoreBox_Purchase,
                     subspace_DroneStoreBox_Purchase_pre,
                     subspace_DroneStoreBox_Purchase_post) &&
        hookFunction(base,
                     ItemStoreBox_Purchase,
                     subspace_ItemStoreBox_Purchase_pre,
                     subspace_ItemStoreBox_Purchase_post) &&
        hookFunction(base,
                     RepairStoreBox_Purchase,
                     subspace_RepairStoreBox_Purchase_pre,
                     subspace_RepairStoreBox_Purchase_post) &&
        hookFunction(base,
                     SystemStoreBox_Purchase,
                     subspace_SystemStoreBox_Purchase_pre,
                     subspace_SystemStoreBox_Purchase_post) &&
        hookFunction(base,
                     WeaponStoreBox_Purchase,
                     subspace_WeaponStoreBox_Purchase_pre,
                     subspace_WeaponStoreBox_Purchase_post) &&
        hookFunction(base,
                     SystemStoreBox_Confirm,
                     subspace_SystemStoreBox_Confirm_pre,
                     subspace_SystemStoreBox_Confirm_post);
}

Patch patch_StoreBox_Purchase = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(AugmentStoreBox_Purchase),
                        &SYM(CrewStoreBox_Purchase),
                        &SYM(DroneStoreBox_Purchase),
                        &SYM(ItemStoreBox_Purchase),
                        &SYM(RepairStoreBox_Purchase),
                        &SYM(SystemStoreBox_Purchase),
                        &SYM(WeaponStoreBox_Purchase),
                        &SYM(SystemStoreBox_Confirm),
                        &SYM(CrewStoreBox_blueprint_offset),
                        0 }
};
