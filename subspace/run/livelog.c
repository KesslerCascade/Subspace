// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "run/livelog.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/taskqueue.h>
#include <cx/time.h>
#include "feature/featureregistry.h"
#include "feature/runtracker/runtracker.h"
#include "run/runinfo.h"

#define STOP_WAIT timeS(5)   // how long the end of the program waits for the disk

_objfactory_check LiveLog* LiveLog_create(Subspace* ss)
{
    LiveLog* self;
    self = objInstCreate(LiveLog);

    self->ss = ss;

    if (!objInstInit(self))
        objRelease(&self);
    return self;
}

_objinit_guaranteed bool LiveLog_init(_In_ LiveLog* self)
{
    TaskQueueConfig conf;
    tqPresetSingle(&conf);
    self->queue = tqCreate(_S"LiveLog", &conf);
    if (self->queue)
        tqStart(self->queue);
    eventInit(&self->stopped);

    logCsvColumns(&self->columns, true, true);
    return true;
    // Autogen begins -----
    saInit(&self->columns, string, 1);
    eventInit(&self->stopped);
    return true;
    // Autogen ends -------
}

// ---- On the queue ----------------

static void closeFile(LiveLog* self)
{
    if (self->file)
        fileClose(&self->file);
}

// Puts what a CSV file begins with in out if it isn't there, such as in one from another version
static void checkHeader(LiveLog* self, int64 size, string* out)
{
    string header = 0, found = 0;
    logCsvStart(&header, self->columns);

    size_t len = strLen(header), got = 0;
    if (size >= (int64)len) {
        char* buf = strBuffer(&found, (uint32)len);
        fileSeek(self->file, 0, FS_Set);
        fileRead(self->file, buf, len, &got);
        strSetLen(&found, (uint32)got);
    }
    if (!strEq(header, found)) {
        // the byte order mark is only for the start of the file
        if (size > 0)
            strSubStrI(&header, 3, strEnd);
        strAppend(out, header);
    }

    strDestroy(&header);
    strDestroy(&found);
}

// Opens the file and writes what comes before the entries
static bool openFile(LiveLog* self, RunInfo* run)
{
    VFS* fs    = self->ss->fs;
    bool csv   = self->flags & LIVELOG_CSV;
    bool again = true;   // it is continued if it is there
    bool ret   = false;
    string path = 0, text = 0;

    if (self->flags & LIVELOG_Fixed) {
        strDup(&path, RUNDIR_FILENAME);
        again = self->fixedruns[csv] == self->runid;
    } else {
        if (!runinfoGetRunDir(run, &path))
            goto out;
        pathJoin(&path, RUNDIR_FILENAME, path);
    }
    if (!vfsIsDir(fs, path) && !vfsCreateAll(fs, path))
        goto out;
    strNConcat(&path,
               path,
               self->flags & LIVELOG_Fixed ? _S"/live" : _S"/log",
               csv ? _S".csv" : _S".jsonl");

    self->file = vfsOpen(fs, path, FS_Read | FS_Write | FS_Create | (again ? 0 : FS_Truncate));
    if (!self->file)
        goto out;
    if (self->flags & LIVELOG_Fixed)
        self->fixedruns[csv] = self->runid;

    int64 size = fileSeek(self->file, 0, FS_End);
    if (size > 0) {
        // the program may have ended in the middle of a line
        char last  = 0;
        size_t got = 0;
        fileSeek(self->file, -1, FS_End);
        if (fileRead(self->file, &last, 1, &got) && got == 1 && last != '\n')
            strDup(&text, _S"\r\n");
    }
    if (csv) {
        checkHeader(self, size, &text);
    } else {
        logRunJson(&text, run, true);
        strAppend(&text, _S"\n");
    }
    fileSeek(self->file, 0, FS_End);
    ret = strEmpty(text) || fileWriteString(self->file, text, NULL);

out:
    strDestroy(&path);
    strDestroy(&text);
    return ret;
}

static bool writeTask(stvlist* cvars, stvlist* args)
{
    LiveLog* self = stvlNextPtr(cvars);
    RunInfo* run  = stvlNextObj(cvars, RunInfo);
    flags_t flags = 0;
    int64 runid   = 0;
    string text   = 0;   // belongs to the closure
    stvlNext(cvars, int64, &runid);
    stvlNext(cvars, uint32, &flags);
    stvlNext(cvars, string, &text);

    if (runid != self->runid || flags != self->flags) {
        closeFile(self);
        self->runid  = runid;
        self->flags  = flags;
        self->failed = false;
    }
    if (self->failed)
        return true;

    size_t written = 0;
    if ((!self->file && !openFile(self, run)) || !fileWriteString(self->file, text, &written) ||
        written != strLen(text)) {
        logStr(Error, _S"Could not write the live log file; there won't be one for this run");
        closeFile(self);
        self->failed = true;
    }
    return !self->failed;
}

static bool closeTask(stvlist* cvars, stvlist* args)
{
    LiveLog* self = stvlNextPtr(cvars);
    int64 runid   = 0;
    stvlNext(cvars, int64, &runid);

    if (runid == self->runid) {
        closeFile(self);
        self->runid = 0;
    }
    return true;
}

static bool stopTask(stvlist* cvars, stvlist* args)
{
    LiveLog* self = stvlNextPtr(cvars);
    closeFile(self);
    eventSignal(&self->stopped);
    return true;
}

// ---- On other threads ----------------

bool LiveLog_begin(_In_ LiveLog* self, LiveLogBatch* batch, RunInfo* run)
{
    RunTracker* rt = fregGet(RunTracker, self->ss->freg);
    if (!rt || !self->queue || !ssdVal(bool, rt->settings, _S"livelog/enabled", false))
        return false;

    string format = 0;
    *batch        = (LiveLogBatch) {
               .run    = run,
               .runlog = ssdVal(bool, rt->settings, _S"livelog/runlog", true),
               .combat = ssdVal(bool, rt->settings, _S"livelog/combatlog", true),
    };
    ssdStringOutD(rt->settings, _S"livelog/format", &format, _S"jsonl");
    if (strEq(format, _S"csv"))
        batch->flags |= LIVELOG_CSV;
    if (ssdVal(bool, rt->settings, _S"livelog/fixed", false))
        batch->flags |= LIVELOG_Fixed;
    strDestroy(&format);
    return true;
}

void LiveLog_add(_In_ LiveLog* self, LiveLogBatch* batch, const LogRow* row)
{
    int64 ship = 0;
    if (!(row->spec->combat ? batch->combat : batch->runlog))
        return;
    // what is shown while playing can't tell more than the game does
    if (row->spec->hiddenEnemy && stConvert(int64, &ship, stvar, row->params[0]) && ship == 1)
        return;

    if (batch->flags & LIVELOG_CSV) {
        logRowCsv(&batch->text, self->columns, row);
    } else {
        logRowJson(&batch->text, row);
        strAppend(&batch->text, _S"\n");
    }
}

void LiveLog_send(_In_ LiveLog* self, LiveLogBatch* batch)
{
    if (!strEmpty(batch->text)) {
        tqCall(self->queue,
               closureCreate(writeTask,
                             stvar(ptr, self),
                             stvar(object, batch->run),
                             stvar(int64, batch->run->runid),
                             stvar(uint32, batch->flags),
                             stvar(string, batch->text)));
    }
    strDestroy(&batch->text);
}

void LiveLog_close(_In_ LiveLog* self, int64 runid)
{
    if (self->queue)
        tqCall(self->queue, closureCreate(closeTask, stvar(ptr, self), stvar(int64, runid)));
}

void LiveLog_stop(_In_ LiveLog* self)
{
    if (!self->queue)
        return;

    // stopping the queue drops what is left in it
    if (tqCall(self->queue, closureCreate(stopTask, stvar(ptr, self))))
        eventWaitTimeout(&self->stopped, STOP_WAIT);
    tqShutdown(self->queue, STOP_WAIT);
}

void LiveLog_destroy(_In_ LiveLog* self)
{
    closeFile(self);
    // Autogen begins -----
    objRelease(&self->queue);
    saDestroy(&self->columns);
    eventDestroy(&self->stopped);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "run/livelog.auto.inc"
// clang-format on
// Autogen ends -------
