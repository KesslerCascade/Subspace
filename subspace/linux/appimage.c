#include "appimage.h"
#include <cx/fs.h>
#include <cx/sys.h>

#include <gio/gio.h>
#include <stdlib.h>

// What the launcher (installer/linux/launcher.c) set was for this program, and not for what it starts
static void __attribute__((constructor)) restoreEnv(void)
{
    static const char* vars[][2] = { { "LD_LIBRARY_PATH", "SUBSPACE_OLD_LIBRARY_PATH" },
                                     { "GSETTINGS_SCHEMA_DIR", "SUBSPACE_OLD_SCHEMA_DIR" } };
    if (!getenv(vars[1][1]))
        return;

    // reads the directory, once
    g_settings_schema_source_get_default();

    for (int i = 0; i < 2; i++) {
        const char* old = getenv(vars[i][1]);
        if (old && *old)
            setenv(vars[i][0], old, 1);
        else
            unsetenv(vars[i][0]);
        unsetenv(vars[i][1]);
    }
}

bool appImagePath(string* out, strref installdir)
{
    string image = 0, mount = 0;
    bool ret     = false;
    // another AppImage may have started Subspace, so these have to be about this one
    if (envGet(&image, _S"APPIMAGE") && envGet(&mount, _S"APPDIR") && !strEmpty(image) && !strEmpty(mount)) {
        pathFromPlatform(&mount, mount);
        pathNormalize(&mount);
        ret = strEq(installdir, mount) ||
            (strBeginsWith(installdir, mount) && strGetChar(installdir, strLen(mount)) == '/');
        if (ret)
            pathFromPlatform(out, image);
    }
    strDestroy(&image);
    strDestroy(&mount);
    return ret;
}
