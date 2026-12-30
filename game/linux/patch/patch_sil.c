#include "ftl/ftl.h"
#include "ftl/sil.h"
#include "hook/hook.h"
#include "ospatchlist.h"
#include "patch/patch.h"
#include "subspacegame.h"

// SIL marks a texture as empty until something is loaded into it, and gives only zeros for one that is.
// Drawing to a framebuffer doesn't clear the mark of its texture.
int subspace_sys_texture_lock_pre(void* texture, int lock_mode, int x, int y, int w, int h)
{
    if (gs.renderingScreenshot)
        SysTexture_empty(texture) = 0;
    return 1;
}

static bool patch_sil_texture_lock(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, sys_texture_lock, subspace_sys_texture_lock_pre, NULL);
}

Patch patch_SILTextureLock = {
    .relevant        = AlwaysRequired,
    .apply           = patch_sil_texture_lock,
    .requiredSymbols = { &SYM(sys_texture_lock), &SYM(SysTexture_empty_offset), 0 }
};
