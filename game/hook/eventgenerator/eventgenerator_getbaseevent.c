#include "feature/seededruns.h"
#include "ftl/eventgenerator.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

static bool scoped;   // it never calls itself

int subspace_EventGenerator_GetBaseEvent_pre(EventGenerator* self, basic_string* name,
                                             int worldLevel, bool isUnique, int seed)
{
    scoped = seededRunBeginLoadEvent(name, seed);
    return 1;
}

LocationEvent*
subspace_EventGenerator_GetBaseEvent_post(LocationEvent* ret, EventGenerator* self,
                                          basic_string* name, int worldLevel, bool isUnique, int seed)
{
    if (scoped)
        seededRunEndScope();
    scoped = false;
    return ret;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        EventGenerator_GetBaseEvent,
                        subspace_EventGenerator_GetBaseEvent_pre,
                        subspace_EventGenerator_GetBaseEvent_post);
}

Patch patch_EventGenerator_GetBaseEvent = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(EventGenerator_GetBaseEvent), 0 }
};
