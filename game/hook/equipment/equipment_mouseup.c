#include "feature/runtracker.h"
#include "ftl/equipment.h"
#include "hook/hook.h"
#include "inventory/inventory.h"
#include "patch/patchlist.h"

static EventSource sellsrc_scrap;
static EventSource sellsrc_inv;

// ---- Hooks ----------------

int subspace_Equipment_MouseUp_pre(Equipment* self, int x, int y)
{
    if (RunTracker_feature.enabled)
        invScan();

    // An item that is moved rather than sold is neither added nor removed, so it isn't logged with
    // a source.
    eventSourceSet(Scrap, &sellsrc_scrap, _S"Sell");
    eventSourceSet(Inv, &sellsrc_inv, _S"Sell");

    return 1;
}

void subspace_Equipment_MouseUp_post(Equipment* self, int x, int y)
{
    if (RunTracker_feature.enabled)
        invScan();

    eventSourceFinish(Scrap, &sellsrc_scrap);
    eventSourceFinish(Inv, &sellsrc_inv);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        Equipment_MouseUp,
                        subspace_Equipment_MouseUp_pre,
                        subspace_Equipment_MouseUp_post);
}

Patch patch_Equipment_MouseUp = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(Equipment_MouseUp), 0 }
};
