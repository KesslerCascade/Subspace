#include "menuentry.h"
#include <cx/fs.h>
#include "appimage.h"

#include <gio/gio.h>
#include <glib/gstdio.h>

#include <string.h>

#define SETTING_ASKED _S"ui/menuasked"

#define ENTRY_FILE     "subspace.desktop"
#define ENTRY_RESOURCE "/subspace/subspace.desktop"
#define ICON_RESOURCE  "/subspace/icons/scalable/apps/subspace.svg"
// The program that the entry is for, which also marks the file as made by Subspace
#define KEY_IMAGE "X-Subspace-AppImage"

static GMutex lock;
static bool known;
static MenuEntry entry;

static char* entryPath(void)
{
    return g_build_filename(g_get_user_data_dir(), "applications", ENTRY_FILE, NULL);
}

static char* iconPath(void)
{
    return g_build_filename(g_get_user_data_dir(), "icons/hicolor/scalable/apps/subspace.svg", NULL);
}

static bool sameFile(const char* a, const char* b)
{
    GStatBuf sa, sb;
    return g_stat(a, &sa) == 0 && g_stat(b, &sb) == 0 && sa.st_dev == sb.st_dev && sa.st_ino == sb.st_ino;
}

static char* readKey(const char* path, const char* key)
{
    GKeyFile* file = g_key_file_new();
    char* ret      = NULL;
    if (g_key_file_load_from_file(file, path, G_KEY_FILE_NONE, NULL))
        ret = g_key_file_get_string(file, G_KEY_FILE_DESKTOP_GROUP, key, NULL);
    g_key_file_free(file);
    return ret;
}

// Whether a .desktop file starts the program
static bool startsImage(const char* path, const char* image)
{
    bool ret    = false;
    char** args = NULL;
    char* exec  = readKey(path, G_KEY_FILE_DESKTOP_KEY_EXEC);
    if (exec && g_shell_parse_argv(exec, NULL, &args, NULL)) {
        // it may come after "env" and variables
        for (char** arg = args; *arg && !ret; arg++) {
            GString* str = g_string_new(*arg);
            g_string_replace(str, "%%", "%", 0);
            ret = g_path_is_absolute(str->str) && sameFile(str->str, image);
            g_string_free(str, TRUE);
        }
        g_strfreev(args);
    }
    g_free(exec);
    return ret;
}

static bool findOther(const char* data, const char* image)
{
    bool ret   = false;
    char* own  = entryPath();
    char* path = g_build_filename(data, "applications", NULL);
    GDir* dir  = g_dir_open(path, 0, NULL);
    const char* name;
    while (dir && !ret && (name = g_dir_read_name(dir))) {
        char* file = g_build_filename(path, name, NULL);
        ret        = g_str_has_suffix(name, ".desktop") && strcmp(file, own) != 0 && startsImage(file, image);
        g_free(file);
    }
    if (dir)
        g_dir_close(dir);
    g_free(path);
    g_free(own);
    return ret;
}

static bool anyOther(const char* image)
{
    bool ret = findOther(g_get_user_data_dir(), image);
    for (const char* const* data = g_get_system_data_dirs(); *data && !ret; data++) {
        ret = findOther(*data, image);
    }
    return ret;
}

// Exec, to start the program without arguments
static char* quoteExec(const char* path)
{
    // GLib looks for the program by its escaped name, so it wouldn't find one with a percent sign
    GString* str = g_string_new(strchr(path, '%') ? "env \"" : "\"");
    for (; *path; path++) {
        if (strchr("\"`$\\", *path))
            g_string_append_c(str, '\\');
        if (*path == '%')
            g_string_append_c(str, '%');
        g_string_append_c(str, *path);
    }
    g_string_append_c(str, '"');
    return g_string_free(str, FALSE);
}

static bool writeFile(const char* path, const char* data, gsize len)
{
    GError* err = NULL;
    char* dir   = g_path_get_dirname(path);
    g_mkdir_with_parents(dir, 0755);
    bool ret = g_file_set_contents_full(path, data, len, G_FILE_SET_CONTENTS_CONSISTENT, 0644, &err);
    if (!ret)
        logFmt(Warn, _S"Failed to write an entry for the applications menu: ${string}", stvar(strref, (strref)err->message));
    g_clear_error(&err);
    g_free(dir);
    return ret;
}

static bool writeEntry(const char* image)
{
    GBytes* text   = g_resources_lookup_data(ENTRY_RESOURCE, G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
    GBytes* icon   = g_resources_lookup_data(ICON_RESOURCE, G_RESOURCE_LOOKUP_FLAGS_NONE, NULL);
    GKeyFile* file = g_key_file_new();
    bool ret       = text && icon && g_key_file_load_from_bytes(file, text, G_KEY_FILE_KEEP_TRANSLATIONS, NULL);

    if (ret) {
        char* exec  = quoteExec(image);
        char* ipath = iconPath();
        g_key_file_set_string(file, G_KEY_FILE_DESKTOP_GROUP, G_KEY_FILE_DESKTOP_KEY_EXEC, exec);
        // desktops hide the entry if this is gone
        g_key_file_set_string(file, G_KEY_FILE_DESKTOP_GROUP, G_KEY_FILE_DESKTOP_KEY_TRY_EXEC, image);
        g_key_file_set_string(file, G_KEY_FILE_DESKTOP_GROUP, KEY_IMAGE, image);
        // by its name, desktops that are running may not find a new icon until they are started again
        g_key_file_set_string(file, G_KEY_FILE_DESKTOP_GROUP, G_KEY_FILE_DESKTOP_KEY_ICON, ipath);
        g_free(exec);

        gsize len;
        char* path = entryPath();
        char* data = g_key_file_to_data(file, &len, NULL);
        // desktops look for the icon as soon as they see the entry
        ret = writeFile(ipath, g_bytes_get_data(icon, NULL), g_bytes_get_size(icon)) && writeFile(path, data, len);
        g_free(ipath);
        g_free(data);
        g_free(path);
    }

    g_key_file_free(file);
    if (text)
        g_bytes_unref(text);
    if (icon)
        g_bytes_unref(icon);
    return ret;
}

static void removeEntry(void)
{
    char* path  = entryPath();
    char* ipath = iconPath();
    g_unlink(path);
    g_unlink(ipath);
    g_free(path);
    g_free(ipath);
}

static MenuEntry findEntry(const char* image)
{
    MenuEntry ret = MENU_None;
    char* path    = entryPath();
    char* old     = readKey(path, KEY_IMAGE);

    if (old && sameFile(old, image)) {
        ret = MENU_Own;
    } else if (!old && g_file_test(path, G_FILE_TEST_EXISTS)) {
        ret = MENU_Other;
    } else if (anyOther(image)) {
        ret = MENU_Other;
        // a program that manages AppImages has moved this one, and made its own
        if (old && !g_file_test(old, G_FILE_TEST_EXISTS))
            removeEntry();
    } else if (old && !g_file_test(old, G_FILE_TEST_EXISTS) && writeEntry(image)) {
        ret = MENU_Own;
    }

    g_free(old);
    g_free(path);
    return ret;
}

static bool nativeImage(string* out, Subspace* ss)
{
    if (!appImagePath(out, ss->installdir))
        return false;
    pathToPlatform(out, *out);
    return true;
}

MenuEntry menuEntryState(Subspace* ss)
{
    string image = 0;
    g_mutex_lock(&lock);
    if (!known) {
        entry = nativeImage(&image, ss) ? findEntry(strC(image)) : MENU_Unavailable;
        known = true;
    }
    MenuEntry ret = entry;
    g_mutex_unlock(&lock);
    strDestroy(&image);
    return ret;
}

bool menuEntrySet(Subspace* ss, bool show)
{
    MenuEntry state = menuEntryState(ss);
    if (state == MENU_Unavailable)
        return false;

    ssdSet(ss->settings, SETTING_ASKED, true, stvar(bool, true));

    bool ret     = true;
    string image = 0;
    g_mutex_lock(&lock);
    if (show && entry == MENU_None) {
        ret = nativeImage(&image, ss) && writeEntry(strC(image));
        if (ret)
            entry = MENU_Own;
    } else if (!show && entry == MENU_Own) {
        removeEntry();
        entry = MENU_None;
    }
    g_mutex_unlock(&lock);
    strDestroy(&image);
    return ret;
}

bool menuEntryAsk(Subspace* ss)
{
    if (ssdVal(bool, ss->settings, SETTING_ASKED, false) || menuEntryState(ss) != MENU_None)
        return false;

    // a portable one leaves nothing on the computer unless told to
    string name = 0;
    pathFilename(&name, ss->basedir);
    bool ret = !strEq(name, PORTABLE_FOLDER);
    strDestroy(&name);
    return ret;
}
