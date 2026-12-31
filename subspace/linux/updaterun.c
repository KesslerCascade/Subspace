#include "update/updaterun.h"
#include <cx/fs.h>
#include "appimage.h"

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
    string image = 0, update = 0;

    bool ret = appImagePath(&image, ss->installdir);
    if (ret) {
        strConcat(&update, ss->basedir, UPDATE_PROGRAM);
        pathToPlatform(&update, update);
        pathToPlatform(&image, image);
        ret = replaceFile(update, image);
    }
    if (ret) {
        // The new one can't start until this one has let go of the data folder. Its input is a pipe from
        // this program, which ends with it.
        GError* err                   = NULL;
        GSubprocessLauncher* launcher = g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDIN_PIPE);
        // the current one may be in the old image
        g_subprocess_launcher_set_cwd(launcher, "/");
        GSubprocess* proc = g_subprocess_launcher_spawn(launcher,
                                                        &err,
                                                        "/bin/sh",
                                                        "-c",
                                                        "read -r _; exec \"$0\" </dev/null",
                                                        strC(image),
                                                        NULL);
        ret = proc != NULL;
        if (!ret)
            logFmt(Error, _S"Failed to start the update: ${string}", stvar(strref, (strref)err->message));
        g_clear_error(&err);
        g_object_unref(launcher);
        // proc is kept, since its pipe goes with it
    }

    strDestroy(&image);
    strDestroy(&update);
    return ret;
}

bool updateCleanup(Subspace* ss)
{
    return !vfsIsFile(ss->fs, UPDATE_PROGRAM) || vfsDelete(ss->fs, UPDATE_PROGRAM);
}
