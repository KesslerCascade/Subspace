// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/quantumslipstream/modbuild.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/digest.h>
#include <cx/format.h>
#include <mod/overlay.h>
#include "creditsmusic.h"
#include "screenshotsound.h"

#define CACHEDIR  _S"/cache"
#define PREFIX    _S"mods-"
#define COMPLETE  _S".dat"
#define PARTIAL   _S"-partial.dat"   // the reasons why have to be found again the next time
#define FLUSHED   _S".ok"            // an empty file: the complete one was written to the disk
#define SOUNDS    _S"data/sounds.xml"
#define SHOTSOUND _S"subspace:/screenshot.ogg"
#define MAX_SOUND 0x10000000

// Part of the key: has to change when the same mods would give a different overlay
#define BUILD_VERSION _S"1"

_objinit_guaranteed bool ModBuild_init(_In_ ModBuild* self)
{
    // Autogen begins -----
    saInit(&self->mods, string, 1);
    htInit(&self->errors, string, string, 16);
    htInit(&self->warnings, string, string, 16);
    return true;
    // Autogen ends -------
}

static void hashString(Digest* digest, strref str)
{
    // with the 0 at the end, so that what follows can't be taken for a part of it
    digestUpdate(digest, (const uint8*)strC(str), strLen(str) + 1);
}

static void hashFile(Digest* digest, VFS* vfs, strref path)
{
    FSStat stat = { 0 };
    hashString(digest, path);
    if (vfsStat(vfs, path, &stat) != FS_File)
        stat = (FSStat) { 0 };
    digestUpdate(digest, (const uint8*)&stat.size, sizeof(stat.size));
    digestUpdate(digest, (const uint8*)&stat.modified, sizeof(stat.modified));
}

static void makeKey(ModBuild* self)
{
    Digest digest;
    uint8 hash[32];
    string path = 0;

    digestInit(&digest, DIGEST_SHA256);
    hashString(&digest, BUILD_VERSION);
    hashFile(&digest, self->ss->rootfs, self->ftldat);
    foreach (sarray, idx, string, mod, self->mods) {
        pathJoin(&path, self->dir, mod);
        hashFile(&digest, self->ss->rootfs, path);
    }
    hashString(&digest, _S"credits");
    if (!strEmpty(self->credits))
        hashFile(&digest, self->ss->rootfs, self->credits);
    hashString(&digest, _S"sounds");
    if (self->sounds)
        hashFile(&digest, self->ss->fs, SHOTSOUND);
    digestFinish(&digest, hash);
    strDestroy(&path);

    strClear(&self->key);
    for (int i = 0; i < 2; i++) {
        uint32 part;
        memcpy(&part, hash + i * 4, 4);
        strFormat(&path, _S"${uint(hex,min:8)}", stvar(uint32, part));
        strAppend(&self->key, path);
    }
    strDestroy(&path);
}

_objfactory_guaranteed ModBuild* ModBuild_create(Subspace* ss, _In_opt_ strref ftldat, _In_opt_ strref dir, sa_string mods, _In_opt_ strref credits, bool sounds)
{
    ModBuild* self;
    self = objInstCreate(ModBuild);

    self->ss = ss;
    strDup(&self->ftldat, ftldat);
    strDup(&self->dir, dir);
    strDup(&self->credits, credits);
    self->sounds = sounds;

    objInstInit(self);
    foreach (sarray, idx, string, mod, mods) {
        saPush(&self->mods, string, mod);
    }
    makeKey(self);
    return self;
}

static void overlayName(ModBuild* self, string* out, strref ext)
{
    strNConcat(out, CACHEDIR, _S"/", PREFIX, self->key, ext);
}

// Whether there is anything that the user chose. Subspace's own sounds aren't worth an error.
static bool hasChoices(ModBuild* self)
{
    return saSize(self->mods) > 0 || !strEmpty(self->credits);
}

bool ModBuild_reuse(_In_ ModBuild* self)
{
    string name = 0, flushed = 0;
    if (!hasChoices(self) && !self->sounds) {
        self->ok = true;
    } else {
        overlayName(self, &name, COMPLETE);
        overlayName(self, &flushed, FLUSHED);
        self->ok = vfsIsFile(self->ss->fs, name) && vfsIsFile(self->ss->fs, flushed) &&
            vfsGetFSPath(&self->file, self->ss->fs, name);
        strDestroy(&name);
        strDestroy(&flushed);
    }
    return self->ok;
}

bool ModBuild_isVorbis(VFS* vfs, _In_opt_ strref path)
{
    // the first page of the file has only the header of the first stream
    uint8 head[35];
    size_t didread = 0;
    VFSFile* file  = vfsOpen(vfs, path, FS_Read);
    if (!file)
        return false;

    bool ret = vfsRead(file, head, sizeof(head), &didread) && didread == sizeof(head) &&
        memcmp(head, "OggS", 4) == 0 && memcmp(head + 28, "\1vorbis", 7) == 0;
    fileClose(&file);
    return ret;
}

static bool readFile(VFS* vfs, strref path, Buffer* out)
{
    FSStat stat;
    size_t didread = 0;
    VFSFile* file  = NULL;
    if (vfsStat(vfs, path, &stat) != FS_File || stat.size > MAX_SOUND ||
        !(file = vfsOpen(vfs, path, FS_Read)))
        return false;

    uint8* data = bufReserve(out, (size_t)stat.size + 1);
    bool ret    = vfsRead(file, data, (size_t)stat.size, &didread) && didread == stat.size;
    (*out)->len = didread;
    fileClose(&file);
    return ret;
}

static bool addCredits(ModBuild* self, Overlay* overlay)
{
    Buffer data = NULL;
    if (!ModBuild_isVorbis(self->ss->rootfs, self->credits) ||
        !readFile(self->ss->rootfs, self->credits, &data)) {
        bufDestroy(&data);
        strDup(&self->creditserr, _S"tweaks_creditsfile_bad");
        return false;
    }

    // a mod may have added such a track already
    return overlayAddFile(overlay, _S"" CREDITS_MUSIC_PATH, &data, &self->creditserr) &&
        overlayAddPatch(overlay,
                        SOUNDS,
                        _S"<mod:findLike type=\"music\">"
                        "<mod:findWithChildLike type=\"track\" child-type=\"name\">"
                        "<mod:selector>credits</mod:selector><mod:removeTag/></mod:findWithChildLike>"
                        "<mod-append:track><name>credits</name><explore>" CREDITS_MUSIC_FILE "</explore>"
                        "</mod-append:track></mod:findLike>",
                        &self->creditserr);
}

static bool addSounds(ModBuild* self, Overlay* overlay, string* err)
{
    Buffer data = NULL;
    if (!readFile(self->ss->fs, SHOTSOUND, &data)) {
        bufDestroy(&data);
        strDup(err, _S"it can't be read");
        return false;
    }

    // the game process looks for the file, so it goes last
    bool ret = overlayAddPatch(overlay,
                               SOUNDS,
                               _S"<" SCREENSHOT_SOUND_NAME " volume=\"10\">" SCREENSHOT_SOUND_FILE
                                 "</" SCREENSHOT_SOUND_NAME ">",
                               err) &&
        overlayAddFile(overlay, _S"" SCREENSHOT_SOUND_PATH, &data, err);
    bufDestroy(&data);
    return ret;
}

static void addMod(ModBuild* self, Overlay* overlay, strref mod)
{
    static const strref hyperspace = _S"data/hyperspace.xml";
    string path = 0, err = 0;
    sa_string warnings;
    saInit(&warnings, string, 4);

    pathJoin(&path, self->dir, mod);
    bool had    = htHasKey(overlay->files, strref, hyperspace);
    bool needed = false;
    if (!vfsIsFile(self->ss->rootfs, path)) {
        strDup(&err, _S"quantumslipstream_missing");
    } else if (overlayAddMod(overlay, self->ss->rootfs, path, &warnings, &err)) {
        if (!had && htHasKey(overlay->files, strref, hyperspace))
            needed = true;
    }

    if (!strEmpty(err)) {
        logFmt(Warn, _S"Mod ${string}: ${string}", stvar(strref, mod), stvar(string, err));
        htInsertC(&self->errors, strref, mod, string, &err);
    } else if (needed) {
        htInsert(&self->warnings, strref, mod, strref, _S"quantumslipstream_hyperspace");
    } else if (saSize(warnings) > 0) {
        string text = 0;
        strJoin(&text, warnings, _S"\n");
        htInsertC(&self->warnings, strref, mod, string, &text);
    }

    saDestroy(&warnings);
    strDestroy(&path);
    strDestroy(&err);
}

static bool writeOverlay(ModBuild* self, Overlay* overlay)
{
    VFS* fs     = self->ss->fs;
    string name = 0, temp = 0;
    bool ret    = false;

    vfsCreateDir(fs, CACHEDIR);
    overlayName(self, &name, modbuildComplete(self) ? COMPLETE : PARTIAL);
    strConcat(&temp, name, _S".tmp");
    if (overlayWrite(overlay, fs, temp)) {
        // a game that is running may still use the one that is there, which is the same
        if (vfsIsFile(fs, name) && !vfsDelete(fs, name))
            vfsDelete(fs, temp);
        else
            vfsRename(fs, temp, name);
        ret = vfsIsFile(fs, name) && vfsGetFSPath(&self->file, fs, name);
    } else {
        vfsDelete(fs, temp);
    }

    strDestroy(&name);
    strDestroy(&temp);
    return ret;
}

void ModBuild_run(_In_ ModBuild* self)
{
    int64 start  = clockTimer();
    VFSFile* dat = vfsOpen(self->ss->rootfs, self->ftldat, FS_Read);
    PkgFile* pkg = dat ? pkgfileOpen(dat) : NULL;
    if (!pkg) {
        self->ok = !hasChoices(self);
        if (!self->ok)
            strDup(&self->err, _S"quantumslipstream_noftldat");
        return;
    }

    Overlay* overlay = overlayCreate(pkg);
    foreach (sarray, idx, string, mod, self->mods) {
        addMod(self, overlay, mod);
    }
    if (!strEmpty(self->credits) && !addCredits(self, overlay))
        logFmt(Warn, _S"Credits music: ${string}", stvar(string, self->creditserr));

    string err = 0;
    if (self->sounds && !addSounds(self, overlay, &err))
        logFmt(Warn, _S"Screenshot sound: ${string}", stvar(string, err));
    strDestroy(&err);

    self->ok = htSize(overlay->files) == 0 || writeOverlay(self, overlay) || !hasChoices(self);
    if (!self->ok)
        strDup(&self->err, _S"quantumslipstream_nowrite");

    logFmt(Info,
           _S"Applied ${int} mods to ${int} files in ${int} ms",
           stvar(int32, saSize(self->mods) - (int32)htSize(self->errors)),
           stvar(int32, (int32)htSize(overlay->files)),
           stvar(int32, (int32)timeToMsec(clockTimer() - start)));
    objRelease(&overlay);
    objRelease(&pkg);
}

bool ModBuild_complete(_In_ ModBuild* self)
{
    return strEmpty(self->err) && strEmpty(self->creditserr) && htSize(self->errors) == 0 &&
        htSize(self->warnings) == 0;
}

void ModBuild_flush(_In_ ModBuild* self)
{
    VFS* fs     = self->ss->fs;
    string name = 0;
    if (!self->ok || strEmpty(self->file) || !modbuildComplete(self))
        return;

    overlayName(self, &name, FLUSHED);
    if (!vfsIsFile(fs, name)) {
        VFSFile* file = vfsOpen(self->ss->rootfs, self->file, FS_Read | FS_Write);
        bool flushed  = file && vfsFlush(file);
        if (file)
            fileClose(&file);

        file = flushed ? vfsOpen(fs, name, FS_Overwrite) : NULL;
        if (file)
            fileClose(&file);
    }
    strDestroy(&name);
}

void ModBuild_cleanup(_In_ ModBuild* self)
{
    string path = 0, flushed = 0;
    sa_string old;
    saInit(&old, string, 8);

    overlayName(self, &path, FLUSHED);
    vfsGetFSPath(&flushed, self->ss->fs, path);
    foreach (vfssearch, iter, self->ss->fs, CACHEDIR, _S"mods-*", FS_File, false) {
        pathJoin(&path, CACHEDIR, iter.name);
        string full = 0;
        if (vfsGetFSPath(&full, self->ss->fs, path) && !strEqi(full, self->file) &&
            !strEqi(full, flushed))
            saPush(&old, string, path);
        strDestroy(&full);
    }

    // those in use can't be deleted yet
    foreach (sarray, idx, string, name, old) {
        vfsDelete(self->ss->fs, name);
    }
    saDestroy(&old);
    strDestroy(&path);
    strDestroy(&flushed);
}

void ModBuild_destroy(_In_ ModBuild* self)
{
    // Autogen begins -----
    strDestroy(&self->ftldat);
    strDestroy(&self->dir);
    saDestroy(&self->mods);
    strDestroy(&self->credits);
    strDestroy(&self->key);
    strDestroy(&self->file);
    strDestroy(&self->err);
    strDestroy(&self->creditserr);
    htDestroy(&self->errors);
    htDestroy(&self->warnings);
    // Autogen ends -------
}
// Autogen begins -----
// clang-format off
#include "feature/quantumslipstream/modbuild.auto.inc"
// clang-format on
// Autogen ends -------
