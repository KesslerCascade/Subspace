#include "ftl/ftl.h"
#include "hook/hook.h"
#include "patch/patch.h"

#include "ftl/globals.h"

#ifdef WIN32
double g_TargetFrameTimeMS;
#else
static double unusedFrameTime;
double* p_TargetFrameTimeMS = &unusedFrameTime;
#endif
double g_DefaultFrameTimeMS;

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    // Relocate the global variable out of rdata into writable memory
#ifndef WIN32
    double* mem = cgAllocData(sizeof(double));
    if (!mem)
        return false;
    p_TargetFrameTimeMS = mem;
#endif
    // Copy value first
    g_TargetFrameTimeMS = *(double*)symAddr(base, TargetFrameTimeMS);
    g_DefaultFrameTimeMS = g_TargetFrameTimeMS;
    return replaceVariable(base, symAddr(base, TargetFrameTimeMS), &g_TargetFrameTimeMS);
}

Patch patch_CFPS_TargetFrameTime = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(TargetFrameTimeMS), 0 }
};
