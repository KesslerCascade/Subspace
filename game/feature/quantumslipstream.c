#include "quantumslipstream.h"

#include "creditsmusic.h"
#include "feature/feature.h"
#include "ftl/sil.h"
#include "lang.h"
#include "log/gamelog.h"
#include "osdep.h"
#include "patch/patchlist.h"
#include "screenshotsound.h"

// The main process puts the files that mods change or add in a package of their own, the overlay.
// FTL has only one package and stops at the first whose prefix fits, so it can't just be given
// another one. Instead, the functions of ftl.dat look in the overlay first. FTL's own code then reads
// the files, wherever they are.

static PackageModuleInfo* overlay;

static PackageFileInfoFunc datFileInfo;
static PackageListStartFunc datListStart;
static PackageListNextFunc datListNext;
static bool hasCredits;
static bool hasScreenshotSound;
static bool listingDat;   // the files of the overlay have all been listed

// Where files were found in the overlay. Music is played from ftl.dat at an offset and has to be
// recognized by that.
typedef struct OverlayRange {
    int64 off;
    int64 len;
} OverlayRange;
saDeclare(OverlayRange);
static sa_OverlayRange ranges;
static Mutex rangeslock;

static int fileInfo(PackageModuleInfo* module, const char* path, SysFile** file, int64_t* pos,
                    int* len, int* comp, int* size)
{
    if (!PackageModuleInfo_file_info(overlay)(overlay, path, file, pos, len, comp, size))
        return datFileInfo(module, path, file, pos, len, comp, size);

    if (strBeginsWithi((strref)path, _S"audio/music/")) {
        OverlayRange range = { .off = *pos, .len = *len };
        withMutex (&rangeslock) {
            saPush(&ranges, opaque, range);
        }
    }
    return 1;
}

static void listStart(PackageModuleInfo* module)
{
    listingDat = false;
    PackageModuleInfo_list_files_start(overlay)(overlay);
    datListStart(module);
}

static bool inOverlay(const char* path)
{
    SysFile* file;
    int64_t pos;
    int len, comp, size;
    return PackageModuleInfo_file_info(overlay)(overlay, path, &file, &pos, &len, &comp, &size);
}

static const char* listNext(PackageModuleInfo* module)
{
    const char* path;

    if (!listingDat) {
        path = PackageModuleInfo_list_files_next(overlay)(overlay);
        if (path)
            return path;
        listingDat = true;
    }

    do {
        path = datListNext(module);
    } while (path && inOverlay(path));
    return path;
}

void quantumSlipstreamRegister(PackageModuleInfo* module)
{
    if (overlay || strEmpty(settings.overlay))
        return;

    // this is done before there is any package, so the path is that of a real file
    string path = 0;
    strConcat(&path, _S"host:", settings.overlay);
    PackageModuleInfo* pkg = pkg_create_instance(strC(path), "");
    strDestroy(&path);

    if (!pkg || !PackageModuleInfo_init(pkg)(pkg)) {
        logFmt(Error, _S"Failed to open overlay ${string}", stvar(string, settings.overlay));
        osShowError(strC(langGet(_S"game_overlay_failed",
                                 _S"Mod overlay could not be loaded, running unmodded.")));
        return;
    }

    mutexInit(&rangeslock);
    saInit(&ranges, opaque(OverlayRange), 8);
    overlay            = pkg;
    hasCredits         = inOverlay(CREDITS_MUSIC_PATH);
    hasScreenshotSound = inOverlay(SCREENSHOT_SOUND_PATH);

    datFileInfo  = PackageModuleInfo_file_info(module);
    datListStart = PackageModuleInfo_list_files_start(module);
    datListNext  = PackageModuleInfo_list_files_next(module);

    PackageModuleInfo_file_info(module)        = fileInfo;
    PackageModuleInfo_list_files_start(module) = listStart;
    PackageModuleInfo_list_files_next(module)  = listNext;

    logFmt(Info, _S"Quantum Slipstream: Using overlay ${string}", stvar(string, settings.overlay));
}

bool quantumSlipstreamIsOverlay(int64 off, int64 len)
{
    bool ret = false;

    if (!overlay)
        return false;

    withMutex (&rangeslock) {
        for (int32 i = 0; i < saSize(ranges) && !ret; i++) {
            ret = (ranges.a[i].off == off && ranges.a[i].len == len);
        }
    }
    return ret;
}

bool quantumSlipstreamHasCredits()
{
    return hasCredits;
}

bool quantumSlipstreamHasScreenshotSound()
{
    return hasScreenshotSound;
}

// ---- Patching ----------------

Patch* QuantumSlipstream_patches[] = { &patch_resource_register_package, 0 };

SubspaceFeature QuantumSlipstream_feature = {
    .name            = _S"QuantumSlipstream",
    .requiredPatches = QuantumSlipstream_patches,
    .requiredSymbols = { &SYM(pkg_create_instance),
                        &SYM(PackageModuleInfo_init_offset),
                        &SYM(PackageModuleInfo_file_info_offset),
                        &SYM(PackageModuleInfo_list_files_start_offset),
                        &SYM(PackageModuleInfo_list_files_next_offset),
                        0 }
};
