#include "feature/feature.h"
#include "feature/runtracker.h"
#include "ftl/crewmember.h"
#include "hook/hook.h"
#include "inventory/crew.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

static EventSource crewsrc_inv;

// ---- Hooks ----------------

// The player dismisses someone on the crew screen
int subspace_CrewEquipBox_RemoveItem_pre(CrewEquipBox* self)
{
    if (RunTracker_feature.enabled)
        crewScan();
    eventSourceSet(Inv, &crewsrc_inv, _S"Dismissed");
    return 1;
}

void subspace_CrewEquipBox_RemoveItem_post(CrewEquipBox* self)
{
    if (RunTracker_feature.enabled)
        crewScan();
    eventSourceFinish(Inv, &crewsrc_inv);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        CrewEquipBox_RemoveItem,
                        subspace_CrewEquipBox_RemoveItem_pre,
                        subspace_CrewEquipBox_RemoveItem_post);
}

Patch patch_CrewEquipBox_RemoveItem = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(CrewEquipBox_RemoveItem), 0 }
};
