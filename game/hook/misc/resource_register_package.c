#include "feature/quantumslipstream.h"
#include "ftl/sil.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_resource_register_package_pre(PackageModuleInfo* module)
{
    quantumSlipstreamRegister(module);
    return 1;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        resource_register_package,
                        subspace_resource_register_package_pre,
                        NULL);
}

Patch patch_resource_register_package = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(resource_register_package), 0 }
};
