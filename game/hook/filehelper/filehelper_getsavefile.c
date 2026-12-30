#include "ftl/filehelper.h"
#include "hook/hook.h"
#include "patch/patchlist.h"
#include "subspacegame.h"

basic_string* saveFilePath(basic_string* out)
{
    if (strEmpty(settings.saveOverride))
        return FileHelper_getSaveFile(out);

    string path = 0;
    strConcat(&path, settings.saveOverride, _S"continue.sav");
    basic_string_set_str(out, path);
    strDestroy(&path);
    return out;
}

// ---- Hooks ----------------

basic_string* subspace_FileHelper_getSaveFile(basic_string* out)
{
    if (!strEmpty(gs.saveFileOverride)) {
        basic_string_set_str(out, gs.saveFileOverride);
        return out;
    }

    return saveFilePath(out);
}

// ---- Patch ----------------

static bool apply(addr_t base, Patch* p, PatchState* ps)
{
    return replaceFunction(base, FileHelper_getSaveFile, subspace_FileHelper_getSaveFile);
}

Patch patch_FileHelper_getSaveFile = {
    .relevant        = AlwaysRequired,
    .apply           = apply,
    .requiredSymbols = { &SYM(FileHelper_getSaveFile), 0 }
};
