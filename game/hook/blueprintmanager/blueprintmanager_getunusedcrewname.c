#include "feature/seededruns.h"
#include "ftl/blueprintmanager.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_BlueprintManager_GetUnusedCrewName_pre(basic_string* out, BlueprintManager* self,
                                                    bool* isMale)
{
    seededRunBeginCrewName();
    return 1;
}

basic_string*
subspace_BlueprintManager_GetUnusedCrewName_post(basic_string* ret, basic_string* out,
                                                 BlueprintManager* self, bool* isMale)
{
    seededRunEndScope();
    return ret;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        BlueprintManager_GetUnusedCrewName,
                        subspace_BlueprintManager_GetUnusedCrewName_pre,
                        subspace_BlueprintManager_GetUnusedCrewName_post);
}

Patch patch_BlueprintManager_GetUnusedCrewName = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(BlueprintManager_GetUnusedCrewName), 0 }
};
