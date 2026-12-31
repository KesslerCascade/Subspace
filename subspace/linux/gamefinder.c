#define _GNU_SOURCE   // memmem
#include "gamemgr/finder.h"

#include <cx/fs.h>
#include <cx/sys.h>

#include <stdlib.h>
#include <string.h>

// Where Steam may be under the home directory: its own link, then the usual places of its own
// installer, Debian's, Flatpak's and Snap's
static const char* steamDirs[] = {
    ".steam/steam",
    ".local/share/Steam",
    ".steam/debian-installation",
    ".var/app/com.valvesoftware.Steam/.local/share/Steam",
    "snap/steam/common/.local/share/Steam",
};

// where the installer of GOG puts it, with everything a folder further down
static const char* gogDirs[] = {
    "GOG Games/FTL Advanced Edition/game",
    "GOG Games/FTL/game",
};

// Follows links, as the same place often has several names
static bool realDir(string* out, strref home, const char* dir)
{
    string path = 0;
    strNConcat(&path, home, _S"/", (strref)dir);
    char* real = realpath(strC(path), NULL);
    if (real)
        strCopy(out, (strref)real);
    free(real);
    strDestroy(&path);
    return real != NULL;
}

void gameFind(_Inout_ sa_string* exes, _Inout_ sa_string* stores)
{
    Finder f    = { .exes = exes, .stores = stores };
    string home = 0, path = 0;

    if (envGet(&home, _S"HOME") && !strEmpty(home)) {
        sa_string seen;
        saInit(&seen, string, 4);
        for (size_t i = 0; i < sizeof(steamDirs) / sizeof(steamDirs[0]); i++) {
            if (realDir(&path, home, steamDirs[i]) && saFind(seen, string, path) == -1) {
                saPush(&seen, string, path);
                finderAddSteam(&f, path);
            }
        }
        saDestroy(&seen);

        for (size_t i = 0; i < sizeof(gogDirs) / sizeof(gogDirs[0]); i++) {
            if (realDir(&path, home, gogDirs[i]))
                finderAddDir(&f, path, _S"GOG");
        }
    }

    strDestroy(&home);
    strDestroy(&path);
}

// Whether we started a process, which its first environment still says
static bool isOurs(ProcessID pid)
{
    static const char ours[] = "SUBSPACE_COOKIE=";
    bool ret                 = false;
    string path              = 0;
    strFromInt64(&path, pid, 10);
    strNConcat(&path, _S"/proc/", path, _S"/environ");

    FSFile* file = fsOpen(path, FS_Read);
    if (file) {
        char buf[4096];
        size_t keep = 0, got = 0;
        while (!ret && fileRead(file, buf + keep, sizeof(buf) - keep, &got) && got > 0) {
            got += keep;
            ret  = memmem(buf, got, ours, sizeof(ours) - 1) != NULL;
            // it may be cut in two
            keep = got < sizeof(ours) ? got : sizeof(ours);
            memmove(buf, buf + got - keep, keep);
        }
        fileClose(&file);
    }
    strDestroy(&path);
    return ret;
}

bool gameFindRunning(_Inout_ string* exe)
{
    bool ret = false;
    sa_ProcessInfo procs;

    if (procFind(&procs, FTL_FILENAME, PROC_EnumFullPath)) {
        foreach (sarray, idx, ProcessInfo, info, procs) {
            // one in a container has a path that is only right in there
            if (!strEmpty(info.exepath) && fsIsFile(info.exepath) && !isOurs(info.pid)) {
                finderCleanPath(exe, info.exepath);
                ret = true;
                break;
            }
        }
        saDestroy(&procs);
    }
    return ret;
}
