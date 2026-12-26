#include "control/runlog.h"
#include "feature/feature.h"
#include "feature/runtracker.h"
#include "ftl/commandgui.h"
#include "hook/hook.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

// ---- Hooks ----------------

// Called when a store appears, but not on returning to it or loading a game there
Store* subspace_CommandGui_CreateNewStore_post(Store* ret, CommandGui* self, int worldLevel)
{
    if (RunTracker_feature.enabled)
        runLogSend(&Log_Store);
    return ret;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        CommandGui_CreateNewStore,
                        NULL,
                        subspace_CommandGui_CreateNewStore_post);
}

Patch patch_CommandGui_CreateNewStore = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(CommandGui_CreateNewStore), 0 }
};
