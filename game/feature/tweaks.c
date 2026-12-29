#include "ftl/stdlib.h"

#include <stddef.h>
#include "feature/feature.h"
#include "feature/quantumslipstream.h"
#include "ftl/capp.h"
#include "ftl/cfps.h"
#include "ftl/filehelper.h"
#include "ftl/globals.h"
#include "ftl/soundcontrol.h"
#include "ftl/worldmanager.h"
#include "input/keybinds.h"
#include "log/gamelog.h"
#include "patch/patchlist.h"
#include "seededruns.h"
#include "tweaks.h"

static basic_string creditsStr;
static vector creditsVec;

int tweaksGetTargetFPS()
{
    TweaksSettings* settings = Tweaks_feature.settings;

    return settings->targetfps;
}

void tweaksSetFrameTime()
{
    TweaksSettings* settings = Tweaks_feature.settings;

    g_TargetFrameTimeMS = (double)1000. / (double)settings->targetfps;
}

// Without the frame limiter there is no target frame time for a fixed step to match, so the game
// would run at the wrong speed
bool tweaksUseFixedStep()
{
    TweaksSettings* settings = Tweaks_feature.settings;

    return Tweaks_feature.enabled && settings->fixedstep && g_opt_framelimit;
}

float tweaksFixedSpeedFactor()
{
    return min((float)g_TargetFrameTimeMS * CFPS_SPEED_PER_MS, CFPS_MAX_SPEED_FACTOR);
}

bool tweaksPreserveLoad()
{
    TweaksSettings* settings = Tweaks_feature.settings;
    return settings->preserveload;
}

void tweaksPrepareSave()
{
    TweaksSettings* settings = Tweaks_feature.settings;
    if (settings->savecompat) {
        basic_string sfile;
        basic_string_reset(&sfile);
        FileHelper_getSaveFile(&sfile);

        strConcat(&gs.saveFileOverride, (strref)sfile.buf, _S".subspace-new");
        basic_string_destroy(&sfile);
    }
}

void tweaksFinalizeSave()
{
    // NOTE: We do NOT check settings here; once that check is performed in tweaksPrepareSave, we're
    // committed
    if (!strEmpty(gs.saveFileOverride)) {
        basic_string sfile;
        basic_string_reset(&sfile);
        FileHelper_getSaveFile(&sfile);

        basic_string nfile;
        basic_string_set_str(&nfile, gs.saveFileOverride);

        basic_string ofile;
        ofile.buf = ftl_malloc(sfile.len + 14);
        memcpy(ofile.buf, sfile.buf, sfile.len);
        memcpy(ofile.buf + sfile.len, ".subspace-old", 14);
        ofile.len = sfile.len + 13;

        // clear out any lingering old files that couldn't be deleted
        if (FileHelper_fileExists(&ofile)) {
            FileHelper_deleteFile(&ofile);
        }

        // double check that the overriden file was actually created
        if (FileHelper_fileExists(&nfile)) {
            // delete save file, rename newly created save into place.
            // interestingly, the game already does this for ae_prof.sav, just not continue.sav.
            // JUST IN CASE some other process has a read lock, rename the existing save instead of
            // deleting it (which might fail).
            FileHelper_renameFile(&sfile, &ofile);
            FileHelper_renameFile(&nfile, &sfile);
            FileHelper_deleteFile(&ofile);
        }

        basic_string_destroy(&sfile);
        basic_string_destroy(&ofile);
        basic_string_destroy(&nfile);

        strDestroy(&gs.saveFileOverride);
    }
}

void tweaksPostGameSave()
{
    TweaksSettings* settings = Tweaks_feature.settings;
    if (!settings->postgamesave || gs.practiceMode)
        return;

    tweaksPrepareSave();

    gs.postGameSaveInProgress = true;
    WorldManager* world       = CApp_world(theApp);
    WorldManager_SaveGame(world);
    gs.postGameSaveInProgress = false;

    tweaksFinalizeSave();

    basic_string sfile;
    basic_string_reset(&sfile);
    FileHelper_getSaveFile(&sfile);
    seededRunSave((strref)sfile.buf);
    basic_string_destroy(&sfile);

    gs.ignoreFileDeletion = true;   // the game keeps trying to delete the file every frame, don't
                                    // let it yet
    gs.deleteSaveOnMenu   = true;   // since we're not deleting it now, delete it when going bcak to
                                    // the menu
}

bool tweaksOverrideGameOverMusic(SoundControl* sounds)
{
    TweaksSettings* settings = Tweaks_feature.settings;

    if (gc.inGameOverLoop && settings->creditsmusic &&
        quantumSlipstreamHasCredits()) {
        if (creditsStr.len == 0) {
            basic_string_set(&creditsStr, "credits");
            creditsVec.start          = &creditsStr;
            creditsVec.finish         = (unsigned char*)&creditsStr + sizeof(basic_string);
            creditsVec.end_of_storage = creditsVec.finish;
            logStr(Verbose, _S"Overriding credits music");
        }

        SoundControl_StartPlaylist(sounds, &creditsVec);
        return true;
    }

    return false;
}

// ---- Patching ----------------

static bool tweaks_Enable(SubspaceFeature* feat, void* settings, bool enabled)
{
    gs.tweaksOverrideFPS = enabled;
    if (!enabled)
        g_TargetFrameTimeMS = g_DefaultFrameTimeMS;

    return enabled;
}

Patch* Tweaks_patches[] = {
    &patch_CFPS_OnLoop,
    &patch_CFPS_TargetFrameTime,
    &patch_CommandGui_IsGameOver,
    &patch_FileHelper_deleteAllSaveFiles,
    &patch_FileHelper_deleteFile,
    &patch_FileHelper_getSaveFile,
    &patch_GameOver_OnLoop,
    &patch_SoundControl_StartPlaylist,
    &patch_WorldManager_LoadGame,
    &patch_WorldManager_SaveGame,
    0
};

FeatureSettingsSpec Tweaks_spec = {
    .size = sizeof(TweaksSettings),
    .ent  = { { .name = _S"targetfps", .type = CF_INT, .off = offsetof(TweaksSettings, targetfps) },
             { .name = _S"fixedstep", .type = CF_BOOL, .off = offsetof(TweaksSettings, fixedstep) },
             { .name = _S"preserveload",
                .type = CF_BOOL,
                .off  = offsetof(TweaksSettings, preserveload) },
             { .name = _S"savecompat", .type = CF_BOOL, .off = offsetof(TweaksSettings, savecompat) },
             { .name = _S"postgamesave",
                .type = CF_BOOL,
                .off  = offsetof(TweaksSettings, postgamesave) },
             { .name = _S"creditsmusic",
                .type = CF_BOOL,
                .off  = offsetof(TweaksSettings, creditsmusic) },
             { 0 } }
};

SubspaceFeature Tweaks_feature = {
    .name            = _S"Tweaks",
    .enable          = tweaks_Enable,
    .settingsspec    = &Tweaks_spec,
    .requiredPatches = Tweaks_patches,
    .requiredSymbols = { &SYM(FileHelper_fileExists),
                        &SYM(FileHelper_renameFile),
                        &SYM(CApp_world_offset),
                        &SYM(WorldManager_SaveGame),
                        &SYM(opt_framelimit),
                        0 }
};
