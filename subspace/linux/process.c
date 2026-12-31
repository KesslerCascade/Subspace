#include "process.h"
#include "appimage.h"
#include <cx/closure.h>
#include <cx/debug/error.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/string.h>
#include <cx/sys.h>

// A handle is a Process of cx

bool procCloseHandle(ProcessHandle* h)
{
    procRelease((Process**)h);
    return true;
}

ProcessHandle* procRun(string exe, sa_string args)
{
    string path = 0, dir = 0;
    ProcessOpts opts;
    // what is in the AppImage goes away with this program
    pathParent(&dir, exe);
    if (!appImagePath(&path, dir))
        strDup(&path, exe);

    procOptsInit(&opts);
    opts.stdio = PROC_StdioNull;
    opts.flags = PROC_Detached;
    strDup(&opts.workdir, _S"/");
    Process* proc = procLaunch(path, args, &opts);
    if (!proc)
        logFmt(Error, _S"Failed to start ${string}: ${string}",
               stvar(string, path),
               stvar(strref, (strref)cxErrMsg(cxerr)));
    procOptsDestroy(&opts);
    strDestroy(&path);
    strDestroy(&dir);
    return (ProcessHandle*)proc;
}

bool procGetID(ProcessHandle* h, uint32* id)
{
    *id = (uint32)procID((Process*)*h);
    return true;
}

// cx has a thread that waits for processes
struct ProcWatchState {
    int unused;
};

ProcWatchState* procStartWatchThread()
{
    return xaAlloc(sizeof(ProcWatchState), XA_Zero);
}

static bool onExit(stvlist* cvars, stvlist* args)
{
    procExitCb closecb = (procExitCb)stvlNextPtr(cvars);
    void* userdata     = stvlNextPtr(cvars);
    int64 pid          = 0;
    stvlNext(args, int64, &pid);

    logFmt(Verbose, _S"Process ${int} exited", stvar(int64, pid));
    closecb(NULL, (uint32)pid, userdata);
    return true;
}

bool procWatchAdd(ProcWatchState* pws, ProcessHandle* h, procExitCb closecb, void* userdata)
{
    unused_noeval(pws);
    return procNotifyExit((Process*)*h,
                          closureCreate(onExit, stvar(ptr, (void*)closecb), stvar(ptr, userdata)));
}

bool procStopWatchThread(ProcWatchState* pws)
{
    xaFree(pws);
    return true;
}
