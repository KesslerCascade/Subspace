#include "util/syncfolder.h"
#include <cx/fs.h>

#include <glib.h>
#include <mntent.h>
#include <stdio.h>
#include <stdlib.h>

// Programs that show what is in the cloud as a file system
static const struct {
    const char* type;
    const char* service;
} mounts[] = {
    { "fuse.rclone", "rclone" },
    { "fuse.onedriver", "OneDrive" },
    { "fuse.google-drive-ocamlfuse", "Google Drive" },
};

static bool insideNative(strref path, const char* native)
{
    string dir = 0;
    pathFromPlatform(&dir, (strref)native);
    pathNormalize(&dir);
    bool ret = pathIsInside(path, dir);
    strDestroy(&dir);
    return ret;
}

// The OneDrive client of the distributions leaves nothing in the folder
static bool isOneDrive(strref path)
{
    char* conf = g_build_filename(g_get_user_config_dir(), "onedrive", NULL);
    char* file = g_build_filename(conf, "config", NULL);
    char* text = NULL;
    char* dir  = NULL;
    bool ret   = false;
    if (g_file_test(conf, G_FILE_TEST_IS_DIR)) {
        if (g_file_get_contents(file, &text, NULL, NULL)) {
            GRegex* line      = g_regex_new("^\\s*sync_dir\\s*=\\s*\"(.+)\"", G_REGEX_MULTILINE, 0, NULL);
            GMatchInfo* match = NULL;
            if (g_regex_match(line, text, 0, &match))
                dir = g_match_info_fetch(match, 1);
            g_match_info_free(match);
            g_regex_unref(line);
        }
        const char* set = dir ? dir : "~/OneDrive";
        char* full      = set[0] == '~' ? g_strconcat(g_get_home_dir(), set + 1, NULL) : g_strdup(set);
        ret             = insideNative(path, full);
        g_free(full);
    }
    g_free(conf);
    g_free(file);
    g_free(text);
    g_free(dir);
    return ret;
}

static bool findMount(string* service, strref path)
{
    FILE* f = setmntent("/proc/self/mounts", "r");
    if (!f)
        return false;
    bool ret = false;
    struct mntent* m;
    while (!ret && (m = getmntent(f))) {
        for (int i = 0; !ret && i < sizeof(mounts) / sizeof(mounts[0]); i++) {
            ret = strcmp(m->mnt_type, mounts[i].type) == 0 && insideNative(path, m->mnt_dir);
            if (ret)
                strCopy(service, (strref)mounts[i].service);
        }
    }
    endmntent(f);
    return ret;
}

static bool find(string* service, strref path)
{
    if (syncFolderFindMark(service, path) || findMount(service, path))
        return true;
    if (!isOneDrive(path))
        return false;
    strDup(service, _S"OneDrive");
    return true;
}

bool syncFolderFind(string* service, strref path)
{
    string name = 0, native = 0;
    strClear(service);
    if (strEmpty(path))
        return false;

    bool ret = find(&name, path);
    if (!ret) {
        // it may be a link to a folder that is synchronized
        pathToPlatform(&native, path);
        char* real = realpath(strC(native), NULL);
        if (real) {
            pathFromPlatform(&native, (strref)real);
            ret = !strEq(native, path) && find(&name, native);
            free(real);
        }
    }
    if (ret)
        strDup(service, name);
    strDestroy(&name);
    strDestroy(&native);
    return ret;
}
