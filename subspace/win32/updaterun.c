#include "update/updaterun.h"
#include <cx/container.h>
#include <cx/fs.h>
#include "process.h"

bool updateCanRun(Subspace* ss)
{
#ifdef SUBSPACE_RELEASE
    return !ss->devmode;
#else
    return false;
#endif
}

bool updateRun(Subspace* ss)
{
    string exe = 0, dir = 0;
    sa_string args;
    saInit(&args, string, 8);

    // The setup program knows /UPDATE as its own: it waits, leaves a copy that wasn't installed without
    // an entry in the list of programs, and starts Subspace at the end
    pathToPlatform(&dir, ss->basedir);
    saPush(&args, string, _S"/SILENT");
    saPush(&args, string, _S"/NOCANCEL");
    saPush(&args, string, _S"/NORESTART");
    saPush(&args, string, _S"/UPDATE=1");
    strPrepend(_S"/DIR=", &dir);
    saPush(&args, string, dir);

    strConcat(&exe, ss->basedir, UPDATE_PROGRAM);
    ProcessHandle proc = procRun(exe, args);
    bool ret           = proc != NULL;
    if (ret)
        procCloseHandle(&proc);

    saDestroy(&args);
    strDestroy(&exe);
    strDestroy(&dir);
    return ret;
}

bool updateCleanup(Subspace* ss)
{
    return !vfsIsFile(ss->fs, UPDATE_PROGRAM) || vfsDelete(ss->fs, UPDATE_PROGRAM);
}
