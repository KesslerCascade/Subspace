#include "control/controlclient.h"
#include "control/savefiles.h"
#include "feature/seededruns.h"
#include "feature/tweaks.h"
#include "ftl/filehelper.h"
#include "ftl/worldmanager.h"
#include "proto.h"

#include "hook/hook.h"
#include "patch/patchlist.h"

// ---- Hooks ----------------

int subspace_WorldManager_SaveGame_pre(WorldManager* self)
{
    if (gs.practiceMode)
        return 0;   // never save game when in practice mode

    if (Tweaks_feature.enabled && !gs.autoSaveInProgress)
        tweaksPrepareSave();

    return 1;
}

void subspace_WorldManager_SaveGame_post(WorldManager* self)
{
    if (Tweaks_feature.enabled && !gs.autoSaveInProgress)
        tweaksFinalizeSave();

    if (!gs.practiceMode) {
        basic_string sfile;
        basic_string_reset(&sfile);
        saveFilePath(&sfile);
        seededRunSave((strref)sfile.buf);
        basic_string_destroy(&sfile);

        // not for our copies, or for a run that is over
        if (!gs.autoSaveInProgress && !gs.postGameSaveInProgress)
            saveFilesSend(false);
    }
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base,
                        WorldManager_SaveGame,
                        subspace_WorldManager_SaveGame_pre,
                        subspace_WorldManager_SaveGame_post);
}

Patch patch_WorldManager_SaveGame = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(WorldManager_SaveGame), &SYM(FileHelper_getSaveFile), 0 }
};
