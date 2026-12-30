#include "process.h"
#include <cx/closure.h>
#include <cx/log.h>
#include <cx/string.h>
#include <cx/sys.h>

// A handle is a Process of cx

bool procCloseHandle(ProcessHandle* h)
{
    procRelease((Process**)h);
    return true;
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
