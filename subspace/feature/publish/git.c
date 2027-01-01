#include "git.h"
#include <cx/debug/error.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/sys.h>
#include <cx/time.h>

#define WAIT      timeS(180)
#define WAIT_STEP timeMS(100)
#define SAID_MAX  600

#ifdef _PLATFORM_WIN
#define GIT_EXE  _S "git.exe"
#define PATH_SEP _S ";"
#else
#define GIT_EXE  _S "git"
#define PATH_SEP _S ":"
#endif

/* ---------- Running it ---------- */

static bool inFolder(string* out, strref dir)
{
    string path = 0;
    bool ret    = false;
    if (!strEmpty(dir)) {
        pathFromPlatform(&path, dir);
        pathJoin(&path, path, GIT_EXE);
        ret = pathIsAbsolute(path) && fsExist(path);
        if (ret)
            strDup(out, path);
    }
    strDestroy(&path);
    return ret;
}

static bool findGit(string* out)
{
    string all = 0;
    bool ret   = false;
    sa_string dirs;
    saInit(&dirs, string, 32);
    if (envGet(&all, _S"PATH"))
        strSplit(&dirs, all, PATH_SEP, false);
#ifdef _PLATFORM_WIN
    // where its setup program puts it, which may have been told to leave the path alone
    static const char* places[][2] = {
        { "ProgramFiles", "\\Git\\cmd" },
        { "LOCALAPPDATA", "\\Programs\\Git\\cmd" },
    };
    for (int i = 0; i < 2; i++) {
        string dir = 0;
        if (envGet(&dir, (strref)places[i][0])) {
            strAppend(&dir, (strref)places[i][1]);
            saPush(&dirs, string, dir);
        }
        strDestroy(&dir);
    }
#endif
    for (int i = 0; !ret && i < saSize(dirs); i++) ret = inFolder(out, dirs.a[i]);
    saDestroy(&dirs);
    strDestroy(&all);
    return ret;
}

static void readSaid(Git* git)
{
    char buf[SAID_MAX + 1];
    size_t got   = 0;
    FSFile* file = fsOpen(git->log, FS_Read);
    strClear(&git->said);
    if (!file)
        return;
    int64 size = fsSeek(file, 0, FS_End);
    fsSeek(file, max(size - SAID_MAX, 0), FS_Set);
    if (fsRead(file, buf, SAID_MAX, &got) && got > 0) {
        buf[got] = 0;
        // not from the middle of a line
        char* line = size > SAID_MAX ? strchr(buf, '\n') : NULL;
        strCopy(&git->said, (strref)(line ? line + 1 : buf));
        strTrim(&git->said, git->said, NULL);
        if (!strValidUTF8(git->said))
            strClear(&git->said);
    }
    fileClose(&file);
}

// Runs git in the folder
static GitResult runArgs(Git* git, int32* code, int count, const char** list)
{
    GitResult ret = GIT_Failed;
    sa_string args;
    ProcessOpts opts;
    saInit(&args, string, 16);
    for (int i = 0; i < count; i++) saPush(&args, strref, (strref)list[i]);

    procOptsInit(&opts);
    strDup(&opts.workdir, git->dir);
    strDup(&opts.stdioPath, git->log);
    opts.stdio = PROC_StdioFile;
    opts.flags = PROC_NoWindow;
#ifndef _PLATFORM_WIN
    opts.flags |= PROC_Detached;   // or ssh could ask in the terminal
#endif
    // Nobody could answer
    procOptsSetEnv(&opts, _S"GIT_TERMINAL_PROMPT", _S"0");
    procOptsSetEnv(&opts, _S"GCM_INTERACTIVE", _S"never");
    procOptsSetEnv(&opts, _S"GIT_ASKPASS", _S"");
    procOptsSetEnv(&opts, _S"SSH_ASKPASS_REQUIRE", _S"never");
    procOptsSetEnv(&opts, _S"GIT_EDITOR", _S"true");
    procOptsUnsetEnv(&opts, _S"GIT_DIR");
    procOptsUnsetEnv(&opts, _S"GIT_WORK_TREE");
    procOptsUnsetEnv(&opts, _S"GIT_INDEX_FILE");

    *code = -1;
    fsDelete(git->log);
    Process* proc = procLaunch(git->exe, args, &opts);
    if (proc) {
        int64 end = clockTimer() + WAIT;
        bool done = false;
        while (!done && clockTimer() < end && !atomicLoad(bool, git->stop, Acquire))
            done = procWait(proc, WAIT_STEP);
        if (!done) {
            procTerminate(proc, true);
            ret = GIT_Stopped;
        } else if (procExitCode(proc, code) && *code == 0) {
            ret = GIT_Ok;
        }
        procRelease(&proc);
        readSaid(git);
    } else {
        strDup(&git->said, (strref)cxErrMsg(cxerr));
    }
    logFmt(Verbose, _S"git ${string}: ${int}", stvar(strref, (strref)list[0]), stvar(int32, *code));
    procOptsDestroy(&opts);
    saDestroy(&args);
    return ret;
}
#define runGit(git, code, ...)                                                         \
    runArgs(git,                                                                       \
            code,                                                                      \
            (int)(sizeof((const char*[]){ __VA_ARGS__ }) / sizeof(const char*)),       \
            (const char*[]){ __VA_ARGS__ })

// Runs git with the arguments in args, and then the names of our files
static GitResult runFiles(Git* git, int32* code, sa_string files, int count, const char** args)
{
    const char** all = xaAlloc(sizeof(char*) * (count + 1 + saSize(files)));
    for (int i = 0; i < count; i++) all[i] = args[i];
    all[count] = "--";
    for (int i = 0; i < saSize(files); i++) all[count + 1 + i] = strC(files.a[i]);
    GitResult ret = runArgs(git, code, count + 1 + saSize(files), all);
    xaFree(all);
    return ret;
}

static GitResult failed(Git* git, strref what, GitResult ret)
{
    logFmt(Error,
           _S"Could not publish the statistics, git ${string} ${string}: ${string}",
           stvar(strref, what),
           stvar(strref, ret == GIT_Stopped ? _S"was stopped" : _S"failed"),
           stvar(strref, git->said));
    return ret;
}

/* ---------- The folder ---------- */

// Whether there is nothing but what a new repository comes with, or the marker
static bool isOurs(strref dir)
{
    static const char* common[] = { ".git",       "README",         "README.md", "LICENSE", "LICENSE.md",
                                    ".gitignore", ".gitattributes", "CNAME" };
    string path = 0;
    pathJoin(&path, dir, GIT_MARKER);
    bool ret = fsExist(path);
    strDestroy(&path);
    if (ret)
        return true;

    FSSearchIter iter;
    if (fsSearchInit(&iter, dir, NULL, false)) {
        ret = true;
        while (fsSearchValid(&iter)) {
            bool known = false;
            for (int i = 0; i < sizeof(common) / sizeof(common[0]); i++)
                known |= strEqi(iter.name, (strref)common[i]);
            ret &= known;
            fsSearchNext(&iter);
        }
    }
    fsSearchFinish(&iter);
    return ret;
}

GitResult gitOpen(_Out_ Git* git, strref dir, strref log, atomic(bool)* stop)
{
    *git = (Git){ .stop = stop };
    strDup(&git->dir, dir);
    strDup(&git->log, log);
    if (!findGit(&git->exe))
        return GIT_NoGit;

    string path = 0;
    pathJoin(&path, dir, _S".git");
    bool repo = fsExist(path);   // a file in a worktree
    strDestroy(&path);
    return !repo ? GIT_NoRepo : isOurs(dir) ? GIT_Ok : GIT_Foreign;
}

void gitClose(_Inout_ Git* git)
{
    fsDelete(git->log);
    strDestroy(&git->exe);
    strDestroy(&git->dir);
    strDestroy(&git->log);
    strDestroy(&git->said);
}

/* ---------- Publishing ---------- */

GitResult gitFetch(_Inout_ Git* git)
{
    int32 code;
    GitResult ret = runGit(git, &code, "fetch", "--quiet", "origin");
    if (ret != GIT_Ok)
        return failed(git, _S"fetch", ret);

    ret = runGit(git, &code, "rev-parse", "--quiet", "--verify", "@{upstream}");
    if (ret != GIT_Ok)
        return ret == GIT_Stopped ? ret : GIT_Ok;   // nothing was published yet

    ret = runGit(git, &code, "rev-parse", "--quiet", "--verify", "HEAD");
    if (ret == GIT_Stopped)
        return ret;
    if (ret != GIT_Ok) {
        // nothing is here yet, but another computer has published
        ret = runGit(git, &code, "merge", "--quiet", "--ff-only", "@{upstream}");
        return ret == GIT_Ok ? ret : failed(git, _S"merge", ret);
    }

    // What couldn't be sent the last time goes on top. Everything is written again anyway.
    ret = runGit(git, &code, "rebase", "--quiet", "-X", "theirs", "@{upstream}");
    if (ret != GIT_Ok) {
        string said = 0;
        failed(git, _S"rebase", ret);
        strDup(&said, git->said);
        runGit(git, &code, "rebase", "--abort");
        strDup(&git->said, said);
        strDestroy(&said);
    }
    return ret;
}

GitResult gitPublish(_Inout_ Git* git, sa_string files, strref message)
{
    int32 code;
    // what the user has changed themselves stays out of it, and something like *.js may be ignored everywhere
    GitResult ret = runFiles(git, &code, files, 3, (const char*[]){ "add", "--all", "--force" });
    if (ret != GIT_Ok)
        return failed(git, _S"add", ret);

    ret = runFiles(git, &code, files, 3, (const char*[]){ "diff", "--cached", "--quiet" });
    if (ret == GIT_Failed && code == 1) {
        ret = runFiles(git, &code, files, 4, (const char*[]){ "commit", "--quiet", "-m", strC(message) });
        if (ret != GIT_Ok)
            return failed(git, _S"commit", ret);
    } else if (ret != GIT_Ok) {
        return failed(git, _S"diff", ret);
    } else {
        // an earlier one may still have to be sent
        ret = runGit(git, &code, "rev-list", "--count", "@{upstream}..HEAD");
        if (ret == GIT_Ok && strEq(git->said, _S"0"))
            return GIT_Unchanged;
    }

    ret = runGit(git, &code, "push", "--quiet", "--set-upstream", "origin", "HEAD");
    return ret == GIT_Ok ? ret : failed(git, _S"push", ret);
}
