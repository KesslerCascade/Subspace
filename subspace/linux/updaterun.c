#include "update/updaterun.h"
#include <cx/container.h>
#include <cx/fs.h>
#include <cx/sys.h>
#include "appimage.h"
#include "process.h"

#include <errno.h>
#include <gio/gio.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

bool updateCanRun(Subspace* ss)
{
#ifdef SUBSPACE_RELEASE
    string image = 0, dir = 0;
    bool ret     = !ss->devmode && appImagePath(&image, ss->installdir);
    if (ret) {
        pathParent(&dir, image);
        pathToPlatform(&dir, dir);
        ret = access(strC(dir), W_OK) == 0;
    }
    strDestroy(&image);
    strDestroy(&dir);
    return ret;
#else
    return false;
#endif
}

// Puts a copy of from in the place of to, all at once. What runs from the old one keeps it.
static bool replaceFile(strref from, strref to)
{
    string part = 0;
    struct stat st;
    GError* err = NULL;

    strConcat(&part, to, _S".part");
    GFile* src = g_file_new_for_path(strC(from));
    GFile* dst = g_file_new_for_path(strC(part));
    bool ret   = g_file_copy(src, dst, G_FILE_COPY_OVERWRITE, NULL, NULL, NULL, &err);
    if (!ret) {
        logFmt(Error, _S"Failed to copy the update: ${string}", stvar(strref, (strref)err->message));
    } else {
        mode_t mode = stat(strC(to), &st) == 0 ? st.st_mode & 0777 : 0755;
        ret         = chmod(strC(part), mode | S_IXUSR) == 0 && rename(strC(part), strC(to)) == 0;
        if (!ret)
            logFmt(Error, _S"Failed to replace ${string}: ${string}",
                   stvar(strref, to),
                   stvar(strref, (strref)strerror(errno)));
    }
    if (!ret)
        unlink(strC(part));

    g_clear_error(&err);
    g_object_unref(src);
    g_object_unref(dst);
    strDestroy(&part);
    return ret;
}

bool updateRun(Subspace* ss)
{
    string image = 0, update = 0, pid = 0;
    sa_string args;
    ProcessOpts opts;
    saInit(&args, string, 5);
    procOptsInit(&opts);

    bool ret = appImagePath(&image, ss->installdir);
    if (ret) {
        strConcat(&update, ss->basedir, UPDATE_PROGRAM);
        pathToPlatform(&update, update);
        pathToPlatform(&image, image);
        ret = replaceFile(update, image);
    }
    if (ret) {
        // the new one can't start until this one has let go of the data folder
        strFromInt64(&pid, getpid(), 10);
        saPush(&args, string, _S"-c");
        saPush(&args, string, _S"while kill -0 \"$1\" 2>/dev/null; do sleep 0.1; done; exec \"$0\"");
        saPush(&args, string, image);
        saPush(&args, string, pid);
        // the folder it's in goes away with this one
        strDup(&opts.workdir, _S"/");
        Process* proc = procLaunch(_S"/bin/sh", args, &opts);
        ret           = proc != NULL;
        procRelease(&proc);
    }

    procOptsDestroy(&opts);
    saDestroy(&args);
    strDestroy(&image);
    strDestroy(&update);
    strDestroy(&pid);
    return ret;
}

bool updateCleanup(Subspace* ss)
{
    return !vfsIsFile(ss->fs, UPDATE_PROGRAM) || vfsDelete(ss->fs, UPDATE_PROGRAM);
}
