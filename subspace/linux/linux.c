#include "subspace.h"
#include <cx/fs.h>
#include <cx/sys.h>
#include <cx/time.h>
#include <cxui.h>

#include <gtk/gtk.h>

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>

void fatalError(strref msg, bool oserr)
{
    string text = 0;
    if (oserr)
        strNConcat(&text, msg, _S"\n\n", (strref)strerror(errno));
    else
        strDup(&text, msg);

    logFmt(Fatal, _S"FATAL ERROR: ${string}", stvar(string, text));
    fprintf(stderr, "%s\n", strC(text));

    // the UI may not have started yet
    if (cxuiStart(&(CxUiStartDesc){ .name = _S"Subspace" }))
        cxuiMessageBox(&(CxUiMessageBoxDesc){ .title = _S"Subspace",
                                              .text  = text,
                                              .kind  = CXUI_MB_Error });

    // other threads are still running, so nothing is cleaned up
    _exit(1);
}

// The folder that the user put Subspace in, which for an AppImage is that of the image
static void programFolder(string* out, strref installdir)
{
    string image = 0, mount = 0;
    // another AppImage may have started Subspace, so these have to be about this one
    if (envGet(&image, _S"APPIMAGE") && envGet(&mount, _S"APPDIR") && !strEmpty(mount)) {
        pathFromPlatform(&mount, mount);
        pathNormalize(&mount);
        if (strEq(installdir, mount) || (strBeginsWith(installdir, mount) && strGetChar(installdir, strLen(mount)) == '/')) {
            pathFromPlatform(&image, image);
            pathParent(out, image);
            goto out;
        }
    }
    strDup(out, installdir);

out:
    strDestroy(&image);
    strDestroy(&mount);
}

bool dataFolder(string* out, strref installdir)
{
    string path = 0;
    bool ret    = true;

    strConcat(&path, installdir, DEVMODE_FILENAME);
    if (fsIsFile(path)) {
        strDup(out, installdir);
        goto out;
    }

    // with this folder beside it, Subspace is portable
    programFolder(&path, installdir);
    strAppend(&path, _S"/subspace-data");
    if (!fsIsDir(path)) {
        char* dir = g_build_filename(g_get_user_data_dir(), "subspace", NULL);
        ret       = g_mkdir_with_parents(dir, 0700) == 0;
        pathFromPlatform(&path, (strref)dir);
        g_free(dir);
    }
    strDup(out, path);
    pathNormalize(out);

out:
    strDestroy(&path);
    return ret;
}

bool lockFolder(strref path)
{
    string native = 0;
    pathToPlatform(&native, path);
    // held until the program ends; what can't be locked goes without
    int fd   = open(strC(native), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    bool ret = fd < 0 || flock(fd, LOCK_EX | LOCK_NB) == 0 || errno != EWOULDBLOCK;
    strDestroy(&native);
    return ret;
}

bool fileInUse(strref path)
{
    // files don't keep others out
    unused_noeval(path);
    return false;
}

int64 toLocalTime(int64 time)
{
    int64 ret = timeLocal(time, NULL);
    return ret ? ret : time;
}

static bool openURI(const char* uri)
{
    GError* err = NULL;
    bool ret    = g_app_info_launch_default_for_uri(uri, NULL, &err);
    if (!ret)
        logFmt(Warn, _S"Failed to open ${string}: ${string}",
               stvar(strref, (strref)uri),
               stvar(strref, err ? (strref)err->message : NULL));
    g_clear_error(&err);
    return ret;
}

bool openFolder(strref fpath)
{
    string native = 0;
    pathToPlatform(&native, fpath);
    char* uri = g_filename_to_uri(strC(native), NULL, NULL);
    bool ret  = uri && openURI(uri);
    g_free(uri);
    strDestroy(&native);
    return ret;
}

bool openURL(strref url)
{
    // anything else could be run
    if (!strBeginsWith(url, _S"https://") && !strBeginsWith(url, _S"http://"))
        return false;
    return openURI(strC(url));
}

void styleControls(void)
{
    // the class of the windows, by which a desktop finds the icon
    g_set_prgname("subspace");
    g_set_application_name("Subspace");

    // GTK's own buttons are much larger than those of other platforms, which the pages are laid out for
    GtkCssProvider* css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css,
                                      "button.text-button {"
                                      " min-width: 12px; min-height: 18px; padding: 3px 8px; }");
    gtk_style_context_add_provider_for_display(gdk_display_get_default(),
                                               GTK_STYLE_PROVIDER(css),
                                               GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
    g_object_unref(css);
}
