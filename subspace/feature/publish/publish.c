// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/publish/publish.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "feature/publish/publish.h"
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/ssdtree.h>
#include <cx/taskqueue.h>
#include <cx/time.h>
#include "feature/features.h"
#include "feature/publish/git.h"
#include "feature/publish/sitedata.h"
#include "gamedata/gamedata.h"
#include "lang/lang.h"
#include "run/streak.h"
#include "ui/subspaceui.h"

#define SITE_FILES  _S "subspace:/statsite"
#define PREVIEW_DIR _S "statsite"
#define GIT_LOG     _S "log/git.txt"
#define SITE_INDEX  _S "index.html"
#define NO_JEKYLL   _S ".nojekyll"   // the pages are as they have to be
#define MESSAGE     _S "Update the statistics"
// The end of a run is in the log a little later
#define AUTOMATIC_WAIT timeS(20)
#define STOP_WAIT      timeS(5)

_objfactory_guaranteed Publisher* Publisher_create(Subspace* ss)
{
    Publisher* self;
    self     = objInstCreate(Publisher);
    self->ss = ss;
    objInstInit(self);
    return self;
}

_objinit_guaranteed bool Publisher_init(_In_ Publisher* self)
{
    TaskQueueConfig conf;
    tqPresetSingle(&conf);
    self->queue = tqCreate(_S"Publish", &conf);
    if (self->queue)
        tqStart(self->queue);
    // Autogen begins -----
    rwlockInit(&self->lock);
    return true;
    // Autogen ends -------
}

static void tell(Publisher* self, PublishState state, strref text)
{
    withWriteLock (&self->lock) {
        self->state = state;
        strDup(&self->text, text);
    }
    if (!atomicLoad(bool, &self->stopping, Acquire)) {
        ssuiUpdateSettings(self->ss->ui, _S"streaks");
        ssuiUpdateMain(self->ss->ui, _S"streak");
    }
}

static void begin(Publisher* self, bool push, bool automatic)
{
    bool start = false;
    if (!self->queue || atomicLoad(bool, &self->stopping, Acquire))
        return;
    withWriteLock (&self->lock) {
        if (automatic) {
            start     = !self->due;
            self->due = true;
        } else {
            start = self->state != PUBLISH_Running;
        }
    }
    if (!start)
        return;

    PublishJob* job = publishjobCreate(self, push, automatic);
    if (automatic) {
        tqSchedule(self->queue, job, AUTOMATIC_WAIT);
        objRelease(&job);
    } else {
        tell(self, PUBLISH_Running, langGet(self->ss, _S"publish_running"));
        tqRun(self->queue, &job);
    }
}

void Publisher_start(_In_ Publisher* self, bool push)
{
    begin(self, push, false);
}

void Publisher_runFinished(_In_ Publisher* self)
{
    if (fregIsEnabled(self->ss->freg, _S"Streaks") &&
        ssdVal(bool, self->ss->settings, _S"feature/Streaks/settings/publishauto", false))
        begin(self, true, true);
}

PublishState Publisher_getState(_In_ Publisher* self, _Inout_ string* text)
{
    PublishState ret = PUBLISH_Idle;
    withReadLock (&self->lock) {
        ret = self->state;
        strDup(text, self->text);
    }
    return ret;
}

void Publisher_stop(_In_ Publisher* self)
{
    atomicStore(bool, &self->stopping, true, Release);
    if (self->queue)
        tqShutdown(self->queue, STOP_WAIT);
}

/* ---------- Doing it ---------- */

_objfactory_guaranteed PublishJob* PublishJob_create(Publisher* pub, bool push, bool automatic)
{
    PublishJob* self;
    self            = objInstCreate(PublishJob);
    self->pub       = pub;
    self->push      = push;
    self->automatic = automatic;
    objInstInit(self);
    return self;
}

// From what comes with Subspace to the native filesystem
static bool copyPage(VFS* vfs, strref from, strref to)
{
    uint8 buf[16384];
    size_t got = 0, put = 0;
    bool ret     = false;
    VFSFile* in  = vfsOpen(vfs, from, FS_Read);
    FSFile* out  = in ? fsOpen(to, FS_Overwrite) : NULL;
    if (out) {
        while ((ret = vfsRead(in, buf, sizeof(buf), &got)) && got > 0) {
            if (!(ret = fsWrite(out, buf, got, &put) && put == got))
                break;
        }
        ret &= fileClose(&out);
    }
    if (in)
        fileClose(&in);
    if (!ret)
        logFmt(Error, _S"Could not copy ${string} to ${string}", stvar(strref, from), stvar(strref, to));
    return ret;
}

// The page with the title that was chosen in place of the default one
static bool writeIndex(Subspace* ss, strref from, strref to)
{
    static const char* const escapes[][2] = { { "&", "&amp;" }, { "<", "&lt;" }, { ">", "&gt;" }, { "\"", "&quot;" } };
    uint8 buf[16384];
    string text = 0, part = 0, title = 0;
    size_t got = 0, put = 0;
    bool ret    = false;
    VFSFile* in = vfsOpen(ss->fs, from, FS_Read);
    while (in && (ret = vfsRead(in, buf, sizeof(buf), &got)) && got > 0) {
        strFromBytes(&part, buf, (uint32)got);
        strAppend(&text, part);
    }
    if (in)
        fileClose(&in);

    streakSiteTitle(&title, ss);
    for (int i = 0; i < 4; i++) strReplace(&title, title, (strref)escapes[i][0], (strref)escapes[i][1], 0);
    strReplace(&text, text, STREAK_SITE_TITLE, title, 0);

    FSFile* out = ret ? fsOpen(to, FS_Overwrite) : NULL;
    ret         = out && fsWrite(out, (void*)strC(text), strLen(text), &put) && put == strLen(text);
    if (out)
        ret &= fileClose(&out);
    if (!ret)
        logFmt(Error, _S"Could not write ${string}", stvar(strref, to));
    strDestroy(&text);
    strDestroy(&part);
    strDestroy(&title);
    return ret;
}

// Copies the pages, which are all in one folder
static bool copyPages(Subspace* ss, strref dir, sa_string* files)
{
    string from = 0, to = 0;
    bool ret = false;
    FSSearchIter iter;
    if (vfsSearchInit(&iter, ss->fs, SITE_FILES, NULL, FS_File, false)) {
        ret = vfsSearchValid(&iter);
        while (vfsSearchValid(&iter)) {
            if (iter.type == FS_File) {
                pathJoin(&from, SITE_FILES, iter.name);
                pathJoin(&to, dir, iter.name);
                ret &= strEq(iter.name, SITE_INDEX) ? writeIndex(ss, from, to) : copyPage(ss->fs, from, to);
                saPush(files, string, iter.name);
            }
            vfsSearchNext(&iter);
        }
    }
    vfsSearchFinish(&iter);
    strDestroy(&from);
    strDestroy(&to);
    return ret;
}

// Makes an empty file, unless it is there
static bool makeEmpty(strref dir, strref name)
{
    string path = 0;
    pathJoin(&path, dir, name);
    bool ret     = fsExist(path);
    FSFile* file = ret ? NULL : fsOpen(path, FS_Overwrite);
    if (file)
        ret = fileClose(&file);
    strDestroy(&path);
    return ret;
}

// @param files Receives the names of everything in it that is ours
// @param why Receives the text for what was wrong
static bool writeSite(Subspace* ss, strref dir, sa_string* files, strref* why)
{
    bool ret       = false;
    GameData* data = subspaceData(ss);
    if (!data || gamedataState(data) != GD_Available) {
        *why = _S"publish_nodata";
    } else if ((fsIsDir(dir) || fsCreateAll(dir)) && makeEmpty(dir, GIT_MARKER) && makeEmpty(dir, NO_JEKYLL) &&
               copyPages(ss, dir, files) && siteDataWrite(ss, data, dir) >= 0) {
        saPush(files, strref, GIT_MARKER);
        saPush(files, strref, NO_JEKYLL);
        saPush(files, strref, SITEDATA_FILE);
        saPush(files, strref, SITEDATA_PICTURES);
        ret = true;
    } else {
        *why = _S"publish_nowrite";
    }
    if (!ret)
        logFmt(Error, _S"Could not make the website: ${string}", stvar(strref, langGet(ss, *why)));
    objRelease(&data);
    return ret;
}

static void preview(Publisher* self)
{
    Subspace* ss = self->ss;
    string dir   = 0;
    strref why   = NULL;
    sa_string files;
    saInit(&files, string, 16);
    pathJoin(&dir, ss->basedir, PREVIEW_DIR);
    if (writeSite(ss, dir, &files, &why)) {
        pathJoin(&dir, dir, SITE_INDEX);
        // a test has no use for a browser
        if (ssdVal(bool, ss->settings, _S"feature/Streaks/settings/publishopen", true))
            openPage(dir);
        tell(self, PUBLISH_Done, langGet(ss, _S"publish_previewed"));
    } else {
        tell(self, PUBLISH_Failed, langGet(ss, why));
    }
    saDestroy(&files);
    strDestroy(&dir);
}

static void push(Publisher* self)
{
    static const char* texts[] = {
        [GIT_Ok] = "publish_done",        [GIT_NoGit] = "publish_nogit",   [GIT_NoRepo] = "publish_norepo",
        [GIT_Foreign] = "publish_foreign", [GIT_Unchanged] = "publish_same", [GIT_Failed] = "publish_failed",
        [GIT_Stopped] = "publish_stopped",
    };
    Subspace* ss = self->ss;
    string dir = 0, log = 0, text = 0;
    strref why = NULL;
    Git git;
    sa_string files;
    saInit(&files, string, 16);

    pathJoin(&log, ss->basedir, GIT_LOG);
    if (!ssdStringOut(ss->settings, _S"feature/Streaks/settings/publishdir", &dir) || strEmpty(dir)) {
        tell(self, PUBLISH_Failed, langGet(ss, _S"publish_nofolder"));
    } else {
        GitResult ret = gitOpen(&git, dir, log, &self->stopping);
        if (ret == GIT_Ok)
            ret = gitFetch(&git);
        if (ret == GIT_Ok)
            ret = writeSite(ss, dir, &files, &why) ? gitPublish(&git, files, MESSAGE) : GIT_Failed;

        strDup(&text, langGet(ss, why ? why : (strref)texts[ret]));
        if (ret == GIT_Failed && !why && !strEmpty(git.said))
            strNConcat(&text, text, _S"\n", git.said);
        tell(self, ret == GIT_Ok ? PUBLISH_Done : ret == GIT_Unchanged ? PUBLISH_Unchanged : PUBLISH_Failed, text);
        gitClose(&git);
    }

    saDestroy(&files);
    strDestroy(&dir);
    strDestroy(&log);
    strDestroy(&text);
}

uint32 PublishJob_run(_In_ PublishJob* self, _In_ TaskQueue* tq, _In_ TQWorker* worker, _Inout_ TaskControl* tcon)
{
    Publisher* pub = self->pub;
    if (self->automatic) {
        withWriteLock (&pub->lock) {
            pub->due = false;
        }
        tell(pub, PUBLISH_Running, langGet(pub->ss, _S"publish_running"));
    }
    if (self->push)
        push(pub);
    else
        preview(pub);
    return TASK_Result_Success;
}

void Publisher_destroy(_In_ Publisher* self)
{
    // Autogen begins -----
    objRelease(&self->queue);
    rwlockDestroy(&self->lock);
    strDestroy(&self->text);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "feature/publish/publish.auto.inc"
// clang-format on
// Autogen ends -------
