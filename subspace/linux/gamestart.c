#include "gamemgr/gamestart.h"
#include <cx/container.h>
#include <cx/debug/error.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/string.h>
#include <cx/sys.h>
#include <cx/utils.h>

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define LIBNAME "libsubspacegame.so"

static LazyInitState linkinit;
static char linkdir[64];
static string linkpath;

static void removeLink(void)
{
    unlink(strC(linkpath));
    rmdir(linkdir);
}

static void createLink(void* target)
{
    strcpy(linkdir, "/tmp/subspace-XXXXXX");
    if (!mkdtemp(linkdir))
        return;

    strConcat(&linkpath, (strref)linkdir, _S"/" LIBNAME);
    if (symlink(strC((strref)target), strC(linkpath)) != 0) {
        rmdir(linkdir);
        strDestroy(&linkpath);
        return;
    }
    atexit(removeLink);
}

// The list of libraries to preload is separated by spaces and colons, and has no way to quote them
static bool preloadPath(string* out, strref gamepath)
{
    pathToPlatform(out, gamepath);
    if (strFind(*out, 0, _S" ") == -1 && strFind(*out, 0, _S":") == -1)
        return true;

    lazyInit(&linkinit, createLink, *out);
    if (strEmpty(linkpath)) {
        logFmt(Error, _S"Failed to link to ${string}: ${string}",
               stvar(string, *out),
               stvar(strref, (strref)strerror(errno)));
        return false;
    }
    strDup(out, linkpath);
    return true;
}

ProcessHandle gameStart(strref gamepath, strref ftlexe, int32 port, uint32 cookie)
{
    string preload = 0, others = 0, tmp = 0;
    ProcessOpts opts;

    if (!preloadPath(&preload, gamepath)) {
        strDestroy(&preload);
        return NULL;
    }
    // it has to be the first, to run before FTL does
    if (envGet(&others, _S"LD_PRELOAD") && !strEmpty(others))
        strNConcat(&preload, preload, _S":", others);

    procOptsInit(&opts);
    pathParent(&opts.workdir, ftlexe);
    procOptsSetEnv(&opts, _S"LD_PRELOAD", preload);
    strFromInt32(&tmp, port, 10);
    procOptsSetEnv(&opts, _S"SUBSPACE_PORT", tmp);
    strFromUInt32(&tmp, cookie, 16);
    procOptsSetEnv(&opts, _S"SUBSPACE_COOKIE", tmp);

    // as FTL's own start script does
    if (envGet(&tmp, _S"LC_ALL") && !strEmpty(tmp))
        procOptsSetEnv(&opts, _S"LANG", tmp);
    procOptsUnsetEnv(&opts, _S"LC_ALL");
    procOptsSetEnv(&opts, _S"LC_NUMERIC", _S"C");
    // these are about Subspace
    procOptsUnsetEnv(&opts, _S"APPIMAGE");
    procOptsUnsetEnv(&opts, _S"APPDIR");
    procOptsUnsetEnv(&opts, _S"ARGV0");
    procOptsUnsetEnv(&opts, _S"OWD");
    // for Steam, which didn't start it
    procOptsSetEnv(&opts, _S"SteamAppId", _S"212680");

    logFmt(Info, _S"Starting ${string} with ${string}", stvar(strref, ftlexe), stvar(string, preload));
    Process* proc = procLaunch(ftlexe, (sa_string){ 0 }, &opts);
    if (proc)
        logFmt(Verbose, _S"Process ${int} started", stvar(int64, procID(proc)));
    else
        logFmt(Error, _S"Failed to start ${string}: ${string}",
               stvar(strref, ftlexe),
               stvar(strref, (strref)cxErrMsg(cxerr)));

    procOptsDestroy(&opts);
    strDestroy(&preload);
    strDestroy(&others);
    strDestroy(&tmp);
    return proc;
}
