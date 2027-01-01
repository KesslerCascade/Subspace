#include "feature/seededruns.h"
#include "feature/streaks.h"
#include "ftl/shipbuilder.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

void subspace_ShipBuilder_OnRender_post(ShipBuilder* self)
{
    if (!ShipBuilder_shipSelect_bOpen(self)) {
        seededRunRenderHangar();
        streaksRenderHangar(self);
    }
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, ShipBuilder_OnRender, NULL, subspace_ShipBuilder_OnRender_post);
}

Patch patch_ShipBuilder_OnRender = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(ShipBuilder_OnRender), &SYM(ShipBuilder_shipSelect_bOpen_offset), 0 }
};
