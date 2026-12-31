#include "feature/feature.h"
#include "feature/tweaks.h"
#include "ftl/soundcontrol.h"
#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

void subspace_SoundControl_StartPlaylist(SoundControl* self, vector* playlist)
{
    if (Tweaks_feature.enabled && tweaksOverrideGameOverMusic(self))
        return;

    soundStartPlaylist(self, playlist);
}

// ---- Patch ----------------

static bool validate(addr_t base, Patch* p, PatchState* ps)
{
    return soundFindStartPlaylist(base);
}

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    if (SYM(SoundControl_StartPlaylist).resolved)
        return replaceFunction(base,
                               SoundControl_StartPlaylist,
                               subspace_SoundControl_StartPlaylist);

    // Any of the classes may be the one in use. The one without sound isn't worth a hook, and its
    // empty function may be shared with others.
    bool ret = true;
    if (SYM(SoundControlBASS_StartPlaylist).resolved)
        ret &= replaceFunction(base,
                               SoundControlBASS_StartPlaylist,
                               subspace_SoundControl_StartPlaylist);
    if (SYM(SoundControlSIL_StartPlaylist).resolved)
        ret &= replaceFunction(base,
                               SoundControlSIL_StartPlaylist,
                               subspace_SoundControl_StartPlaylist);
    return ret;
}

Patch patch_SoundControl_StartPlaylist = {
    .relevant        = AlwaysRequired,
    .validate        = validate,
    .apply           = apply,
    .requiredSymbols = { 0 }
};
