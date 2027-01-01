// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "update/updater.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/digest.h>
#include <cx/format.h>
#include <cx/fs.h>
#include <cx/taskqueue.h>
#include <cx/time.h>
#include "gamemgr/gamemgr.h"
#include "ui/subspaceui.h"
#include "update/updatefetch.h"
#include "update/updaterun.h"
#include "version.h"

#define UPDATE_URL _S"https://kesslercascade.github.io/Subspace/update.txt"

#define CHECK_INTERVAL timeS(24 * 60 * 60)
#define RETRY_INTERVAL timeS(60 * 60)   // after a failure
#define STOP_WAIT      timeS(10)

#define MAX_INFO  65536
#define CACHEDIR  _S"/cache/update"
#define CACHEINFO _S"/cache/update/latest.txt"

#define SETTING_CHECK _S"updates/check"
#define SETTING_LAST  _S"updates/last"
#define SETTING_SKIP  _S"updates/skip"

static void readCache(Updater* self);

_objfactory_guaranteed Updater* Updater_create(Subspace* ss)
{
    Updater* self;
    self = objInstCreate(Updater);

    self->ss = ss;
    strDup(&self->url, strEmpty(ss->updateurl) ? UPDATE_URL : ss->updateurl);
    strDup(&self->key, ss->updatekey);
    strCopy(&self->current, (strref)subspace_version_str);

    objInstInit(self);
    readCache(self);
    // whatever is there without an update to install is of no more use
    self->cleanup = self->state == UPDATE_None;
    return self;
}

_objinit_guaranteed bool Updater_init(_In_ Updater* self)
{
    TaskQueueConfig conf;
    tqPresetSingle(&conf);
    self->queue = tqCreate(_S"Updater", &conf);
    if (self->queue)
        tqStart(self->queue);
    // Autogen begins -----
    rwlockInit(&self->lock);
    return true;
    // Autogen ends -------
}

// This branch has features that the releases don't, and an update to one would take them away. It only looks for
// updates when told where.
static bool released(Updater* self)
{
    return !strEmpty(self->ss->updateurl);
}

bool Updater_available(_In_ Updater* self)
{
    return self->queue && updateHasKey(self->key) && released(self);
}

static bool answered(Updater* self)
{
    // without an answer, it is whatever the default is
    return ssdVal(bool, self->ss->settings, SETTING_CHECK, true) ==
        ssdVal(bool, self->ss->settings, SETTING_CHECK, false);
}

static void changed(Updater* self)
{
    ssuiUpdateMain(self->ss->ui, NULL);
    ssuiUpdateSettings(self->ss->ui, _S"setup");
}

static void setState(Updater* self, int32 state)
{
    withWriteLock (&self->lock) {
        self->state = state;
    }
    changed(self);
}

// Changes the state unless it isn't what it's supposed to be anymore
static bool changeState(Updater* self, int32 from, int32 to)
{
    bool ret = false;
    withWriteLock (&self->lock) {
        if (self->state == from) {
            self->state = to;
            ret         = true;
        }
    }
    if (ret)
        changed(self);
    return ret;
}

/* ---------- Checking ---------- */

// Takes over what the file says, if it is about a newer version. Destroys info.
static bool offer(Updater* self, UpdateInfo* info, bool skipped)
{
    string skip = 0;
    if (!skipped)
        ssdStringOut(self->ss->settings, SETTING_SKIP, &skip);
    bool ret = versionCompare(info->version, self->current) > 0 && !strEq(info->version, skip);
    strDestroy(&skip);

    withWriteLock (&self->lock) {
        // it doesn't change under a download
        if (self->state == UPDATE_None || self->state == UPDATE_Available ||
            self->state == UPDATE_Failed) {
            if (ret) {
                updateInfoDestroy(&self->info);
                self->info = *info;
                *info      = (UpdateInfo) { 0 };
            }
            self->state = ret ? UPDATE_Available : UPDATE_None;
        }
    }
    updateInfoDestroy(info);
    return ret;
}

// A version that was found stays known until it is installed, without another check
static void readCache(Updater* self)
{
    string text     = 0;
    UpdateInfo info = { 0 };
    VFS* fs         = self->ss->fs;

    if (!updaterAvailable(self) || !vfsIsFile(fs, CACHEINFO))
        return;

    VFSFile* file = vfsOpen(fs, CACHEINFO, FS_Read);
    if (file) {
        size_t got = 0;
        char* buf  = strBuffer(&text, MAX_INFO);
        vfsRead(file, buf, MAX_INFO, &got);
        strSetLen(&text, (uint32)got);
        fileClose(&file);
    }

    if (updateInfoParse(&info, text, self->key))
        offer(self, &info, false);
    else
        updateInfoDestroy(&info);
    strDestroy(&text);
}

static bool writeFile(Updater* self, strref path, const void* data, size_t len)
{
    VFS* fs = self->ss->fs;
    if (!vfsIsDir(fs, CACHEDIR) && !vfsCreateAll(fs, CACHEDIR))
        return false;

    size_t wrote  = 0;
    VFSFile* file = vfsOpen(fs, path, FS_Overwrite);
    if (!file)
        return false;
    bool ret = vfsWrite(file, (void*)data, len, &wrote) && wrote == len;
    ret &= fileClose(&file);
    return ret;
}

static bool checkTask(stvlist* cvars, stvlist* args)
{
    Updater* self   = stvlNextPtr(cvars);
    bool asked      = false;
    Buffer body     = NULL;
    string text     = 0;
    UpdateInfo info = { 0 };
    int32 result    = UPCHECK_Failed;
    stvlNext(cvars, bool, &asked);

    if (updateFetch(&body, self->url, MAX_INFO, &self->stopping, NULL, NULL) && bufLen(body) > 0) {
        strFromBytes(&text, body->data, (uint32)bufLen(body));
        if (updateInfoParse(&info, text, self->key)) {
            string version = 0;
            strDup(&version, info.version);
            ssdSet(self->ss->settings, SETTING_LAST, true, stvar(int64, clockWall()));
            // someone who asks wants to know about one that was skipped, too
            if (offer(self, &info, asked)) {
                result = UPCHECK_Newer;
                writeFile(self, CACHEINFO, body->data, bufLen(body));
            } else {
                result = versionCompare(version, self->current) > 0 ? UPCHECK_Never : UPCHECK_Latest;
            }
            logFmt(Info, _S"The latest version is ${string}", stvar(string, version));
            strDestroy(&version);
        }
    }
    updateInfoDestroy(&info);
    bufDestroy(&body);
    strDestroy(&text);

    withWriteLock (&self->lock) {
        self->checked = result;
    }
    if (!atomicLoad(bool, &self->stopping, Acquire))
        changed(self);
    return true;
}

static void startCheck(Updater* self, bool asked)
{
    bool start = false;
    withWriteLock (&self->lock) {
        if (self->checked != UPCHECK_Checking) {
            self->checked = UPCHECK_Checking;
            start         = true;
        }
    }
    if (start) {
        tqCall(self->queue, closureCreate(checkTask, stvar(ptr, self), stvar(bool, asked)));
        changed(self);
    }
}

void Updater_check(_In_ Updater* self)
{
    if (updaterAvailable(self))
        startCheck(self, true);
}

void Updater_allow(_In_ Updater* self, bool yes)
{
    ssdSet(self->ss->settings, SETTING_CHECK, true, stvar(bool, yes));
    changed(self);
    // the main thread checks if it's time to
    eventSignal(&self->ss->notify);
}

void Updater_skip(_In_ Updater* self)
{
    withWriteLock (&self->lock) {
        ssdSet(self->ss->settings, SETTING_SKIP, true, stvar(string, self->info.version));
        self->state   = UPDATE_None;
        self->checked = UPCHECK_Never;
    }
    vfsDelete(self->ss->fs, CACHEINFO);
    changed(self);
}

/* ---------- Installing ---------- */

static void onDownload(uint64 done, int64 total, void* ctx)
{
    Updater* self = ctx;
    bool update   = false;
    withWriteLock (&self->lock) {
        int32 percent = (int32)(done * 100 / (uint64)max(self->info.size, 1));
        update        = percent != self->percent;
        self->percent = min(percent, 100);
    }
    if (update)
        ssuiUpdateMain(self->ss->ui, NULL);
}

static bool downloadTask(stvlist* cvars, stvlist* args)
{
    Updater* self   = stvlNextPtr(cvars);
    UpdateInfo info = { 0 };
    Buffer body     = NULL;
    uint8 hash[32];
    bool ok = false;

    withReadLock (&self->lock) {
        strDup(&info.url, self->info.url);
        info.size = self->info.size;
        memcpy(info.sha256, self->info.sha256, sizeof(info.sha256));
    }

    if (updateFetch(&body, info.url, (size_t)info.size, &self->cancel, onDownload, self)) {
        Digest digest;
        digestInit(&digest, DIGEST_SHA256);
        digestUpdate(&digest, body->data, (uint32)bufLen(body));
        digestFinish(&digest, hash);
        if (bufLen(body) != (size_t)info.size || memcmp(hash, info.sha256, sizeof(hash)) != 0)
            logStr(Error, _S"The download is not the file that was signed");
        else if (!writeFile(self, UPDATE_PROGRAM, body->data, bufLen(body)))
            logStr(Error, _S"The download could not be saved");
        else
            ok = true;
    }
    bufDestroy(&body);
    updateInfoDestroy(&info);

    if (atomicLoad(bool, &self->stopping, Acquire))
        return true;
    if (atomicLoad(bool, &self->cancel, Acquire))
        setState(self, UPDATE_Available);
    else
        setState(self, ok ? UPDATE_Waiting : UPDATE_Failed);
    eventSignal(&self->ss->notify);
    return true;
}

void Updater_install(_In_ Updater* self)
{
    if (!changeState(self, UPDATE_Available, UPDATE_Downloading) &&
        !changeState(self, UPDATE_Failed, UPDATE_Downloading))
        return;

    withWriteLock (&self->lock) {
        self->percent = 0;
    }
    atomicStore(bool, &self->cancel, false, Release);
    tqCall(self->queue, closureCreate(downloadTask, stvar(ptr, self)));
}

void Updater_cancelInstall(_In_ Updater* self)
{
    atomicStore(bool, &self->cancel, true, Release);
    changeState(self, UPDATE_Waiting, UPDATE_Available);
}

/* ---------- The main thread ---------- */

void Updater_tick(_In_ Updater* self)
{
    if (self->ss->exit)
        return;

    // the program that installed it may take a moment to end
    if (self->cleanup) {
        withReadLock (&self->lock) {
            self->cleanup = self->state == UPDATE_None;
        }
        if (self->cleanup && updateCleanup(self->ss)) {
            if (vfsIsFile(self->ss->fs, CACHEINFO))
                vfsDelete(self->ss->fs, CACHEINFO);
            self->cleanup = false;
        }
    }

    if (!updaterAvailable(self))
        return;

    SSDNode* settings = self->ss->settings;
    if (ssdVal(bool, settings, SETTING_CHECK, false) && clockTimer() >= self->retry) {
        int64 last = ssdVal(int64, settings, SETTING_LAST, 0);
        int64 now  = clockWall();
        // a time to come means that the clock was wrong
        if (now - last >= CHECK_INTERVAL || last > now) {
            self->retry = clockTimer() + RETRY_INTERVAL;
            startCheck(self, false);
        }
    }

    if (!gmgrIsPlaying(self->ss->gmgr) && changeState(self, UPDATE_Waiting, UPDATE_Installing)) {
        if (updateRun(self->ss)) {
            self->ss->exit = true;
        } else {
            setState(self, UPDATE_Failed);
        }
    }
}

void Updater_getStatus(_In_ Updater* self, _Out_ UpdateStatus* out)
{
    *out     = (UpdateStatus) { 0 };
    out->ask = updaterAvailable(self) && !answered(self);
    withReadLock (&self->lock) {
        out->state      = self->state;
        out->checked    = self->checked;
        out->percent    = self->percent;
        out->canInstall = !strEmpty(self->info.url) && updateCanRun(self->ss);
        strDup(&out->version, self->info.version);
        strDup(&out->page, self->info.page);
    }
}

void updateStatusDestroy(UpdateStatus* status)
{
    strDestroy(&status->version);
    strDestroy(&status->page);
}

void Updater_stop(_In_ Updater* self)
{
    atomicStore(bool, &self->stopping, true, Release);
    atomicStore(bool, &self->cancel, true, Release);
    if (self->queue)
        tqShutdown(self->queue, STOP_WAIT);
}

void Updater_destroy(_In_ Updater* self)
{
    updateInfoDestroy(&self->info);
    // Autogen begins -----
    objRelease(&self->queue);
    strDestroy(&self->url);
    strDestroy(&self->key);
    strDestroy(&self->current);
    rwlockDestroy(&self->lock);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "update/updater.auto.inc"
// clang-format on
// Autogen ends -------
