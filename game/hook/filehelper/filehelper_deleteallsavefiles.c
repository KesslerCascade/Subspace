#include <cx/fs.h>

#include "ftl/filehelper.h"
#include "hook/hook.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

void deleteSaveFiles(void)
{
    if (strEmpty(settings.saveOverride)) {
        FileHelper_deleteAllSaveFiles();
        return;
    }

    string path = 0;
    strConcat(&path, settings.saveOverride, _S"continue.sav");
    pathFromPlatform(&path, path);
    fsDelete(path);
    strDestroy(&path);
}

// ---- Hooks ----------------

int subspace_FileHelper_deleteAllSaveFiles_pre()
{
    if (gs.ignoreFileDeletion || gs.practiceMode)
        return 0;

    deleteSaveFiles();
    return 0;
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return hookFunction(base, FileHelper_deleteAllSaveFiles, subspace_FileHelper_deleteAllSaveFiles_pre, NULL);
}

Patch patch_FileHelper_deleteAllSaveFiles = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(FileHelper_deleteAllSaveFiles), 0 }
};
