#include "appimage.h"
#include <cx/fs.h>
#include <cx/time.h>
#include <cxui.h>

#include <gtk/gtk.h>

#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

// GTK reads this when it starts. It's set before there are other threads, and stays for what Subspace starts.
static void __attribute__((constructor)) chooseOpenGL(void)
{
    // With GLX a new window can stay black until the mouse moves. Without it GTK uses EGL, or no OpenGL.
    GString* off = g_string_new("glx");

    // GTK prefers OpenGL ES, but ends the program if the library for that is missing
    void* gles = dlopen("libGLESv2.so.2", RTLD_LAZY | RTLD_LOCAL);
    if (gles)
        dlclose(gles);
    else
        g_string_append(off, ",gles-api");

    const char* old = getenv("GDK_DISABLE");
    if (old && *old)
        g_string_append_printf(off, ",%s", old);
    setenv("GDK_DISABLE", off->str, 1);
    g_string_free(off, TRUE);
}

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
    if (cxuiStart(&(CxUiStartDesc){ .name = _S"Subspace", .appId = _S"subspace" }))
        cxuiMessageBox(&(CxUiMessageBoxDesc){ .title = _S"Subspace",
                                              .text  = text,
                                              .kind  = CXUI_MB_Error });

    // other threads are still running, so nothing is cleaned up
    _exit(1);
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

    if (appImagePath(&path, installdir))
        pathParent(&path, path);
    else
        strDup(&path, installdir);
    strNConcat(&path, path, _S"/", PORTABLE_FOLDER);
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

void computerName(string* out)
{
    strCopy(out, (strref)g_get_host_name());
}

static int folderlock = -1;

// @param fd Receives the folder, which stays locked until that is closed
static bool tryLock(strref path, int* fd)
{
    string native = 0;
    pathToPlatform(&native, path);
    // what can't be locked goes without
    *fd      = open(strC(native), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    bool ret = *fd < 0 || flock(*fd, LOCK_EX | LOCK_NB) == 0 || errno != EWOULDBLOCK;
    strDestroy(&native);
    return ret;
}

bool lockFolder(strref path)
{
    // It goes away with the program, however that ends
    return tryLock(path, &folderlock);
}

void unlockFolder(void)
{
    if (folderlock >= 0)
        close(folderlock);
    folderlock = -1;
}

bool folderInUse(strref path)
{
    int fd;
    bool ret = !tryLock(path, &fd);
    if (fd >= 0)
        close(fd);
    return ret;
}

bool fileInUse(strref path)
{
    // Files don't keep others out, but a program that runs can be found
    string native = 0;
    struct stat file, exe;
    char link[64];
    bool ret = false;
    pathToPlatform(&native, path);
    DIR* proc = stat(strC(native), &file) == 0 ? opendir("/proc") : NULL;
    if (proc) {
        struct dirent* ent;
        while (!ret && (ent = readdir(proc))) {
            if (!g_ascii_isdigit(ent->d_name[0]))
                continue;
            snprintf(link, sizeof(link), "/proc/%.20s/exe", ent->d_name);
            ret = stat(link, &exe) == 0 && exe.st_dev == file.st_dev && exe.st_ino == file.st_ino;
        }
        closedir(proc);
    }
    strDestroy(&native);
    return ret;
}

int64 toLocalTime(int64 time)
{
    int64 ret = timeLocal(time, NULL);
    return ret ? ret : time;
}

void systemLanguage(string* out)
{
    // the first one that the user prefers, such as fr_CA.UTF-8 or sr_RS@latin
    strCopy(out, (strref)g_get_language_names()[0]);
    int32 end = strFind(*out, 0, _S".");
    if (end < 0)
        end = strFind(*out, 0, _S"@");
    if (end >= 0)
        strSubStrI(out, 0, end);
    if (strEq(*out, _S"C") || strEq(*out, _S"POSIX"))
        strClear(out);
    int32 country = strFind(*out, 0, _S"_");
    if (country >= 0)
        strSetChar(out, country, '-');
}

static bool openURI(const char* uri)
{
    // GIO needs a helper program to start others, which isn't where the AppImage's GLib looks for it
    char* argv[] = { "xdg-open", (char*)uri, NULL };
    if (g_spawn_async(NULL, argv, NULL, G_SPAWN_SEARCH_PATH, NULL, NULL, NULL, NULL))
        return true;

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

bool openPage(strref fpath)
{
    return strEndsWithi(fpath, _S".html") && openFolder(fpath);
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
    g_set_application_name("Subspace");

    // the AppImage isn't installed, so no theme has the icon that the windows ask for by name
    gtk_icon_theme_add_resource_path(gtk_icon_theme_get_for_display(gdk_display_get_default()),
                                     "/subspace/icons");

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
