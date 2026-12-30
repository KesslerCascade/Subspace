#include "gamemgr/finder.h"

#include <cx/format.h>
#include <cx/fs.h>
#include <cx/log.h>

// Steam's text files are a few kilobytes
#define MAX_TEXT (4 * 1024 * 1024)

void finderCleanPath(string* path, strref in)
{
    pathFromPlatform(path, in);
    pathNormalize(path);
}

void finderAddDir(Finder* f, strref dir, strref store)
{
    if (strEmpty(dir))
        return;

    string exe = 0;
    finderCleanPath(&exe, dir);
    pathJoin(&exe, exe, FTL_PROGRAM);

    bool there = fsIsFile(exe), known = false;
    foreach (sarray, idx, string, have, *f->exes) {
        known |= strEqi(have, exe);
    }

    logFmt(Verbose,
           _S"Looked for FTL at ${string} (${string}): ${string}",
           stvar(string, exe),
           stvar(strref, strEmpty(store) ? _S"other" : store),
           stvar(strref, !there ? _S"not there" : (known ? _S"known already" : _S"found")));

    if (there && !known) {
        saPush(f->exes, string, exe);
        saPush(f->stores, strref, store);
    }
    strDestroy(&exe);
}

void finderAddDirIn(Finder* f, strref parent, strref dir, strref store)
{
    if (strEmpty(parent))
        return;

    string path = 0;
    finderCleanPath(&path, parent);
    pathJoin(&path, path, dir);
    finderAddDir(f, path, store);
    strDestroy(&path);
}

/* ---------- Steam ---------- */

// Reads a small text file into a buffer with a terminator, for the caller to free
static char* readText(strref path)
{
    char* buf    = NULL;
    size_t got   = 0;
    FSFile* file = fsOpen(path, FS_Read);
    if (!file)
        return NULL;

    int64 size = fileSeek(file, 0, FS_End);
    if (size > 0 && size < MAX_TEXT && fileSeek(file, 0, FS_Set) == 0) {
        buf = xaAlloc((size_t)size + 1, XA_Zero);
        if (!fileRead(file, buf, (size_t)size, &got)) {
            xaFree(buf);
            buf = NULL;
        }
    }
    fileClose(&file);
    return buf;
}

static bool isNumber(const char* s)
{
    if (!*s)
        return false;
    for (; *s; s++) {
        if (*s < '0' || *s > '9')
            return false;
    }
    return true;
}

static bool isAbsolute(strref path)
{
    return strBeginsWith(path, _S"/") || strFind(path, 0, _S":\\") != -1;
}

// Gets the values of a key from one of Steam's text files, at any depth. They have pairs of quoted
// strings, or a quoted string and a block in braces. Libraries used to have numbers for keys.
static void vdfValues(sa_string* out, strref path, strref want, bool libraries)
{
    char* text = readText(path);
    if (!text)
        return;

    char* key = NULL;
    char* p   = text;
    while (*p) {
        char c = *p++;
        if (c == '{' || c == '}') {
            key = NULL;
        } else if (c == '"') {
            // unescaped in place, which only makes it shorter
            char* tok = p;
            char* end = p;
            while (*p && *p != '"') {
                if (*p == '\\' && p[1])
                    p++;
                *end++ = *p++;
            }
            if (*p)
                p++;
            *end = 0;

            if (!key) {
                key = tok;
                continue;
            }
            if (strEqi((strref)key, want) ||
                (libraries && isNumber(key) && isAbsolute((strref)tok)))
                saPush(out, strref, (strref)tok);
            key = NULL;
        }
    }
    xaFree(text);
}

static void steamLibrary(Finder* f, strref library)
{
    string apps = 0, path = 0;
    sa_string dirs;
    saInit(&dirs, string, 1);

    finderCleanPath(&apps, library);
    pathJoin(&apps, apps, _S"steamapps");

    pathJoin(&path, apps, _S"appmanifest_212680.acf");
    vdfValues(&dirs, path, _S"installdir", false);
    if (saSize(dirs) == 0)
        saPush(&dirs, strref, _S"FTL Faster Than Light");

    pathJoin(&path, apps, _S"common");
    foreach (sarray, idx, string, dir, dirs) {
        finderAddDirIn(f, path, dir, _S"Steam");
    }

    saDestroy(&dirs);
    strDestroy(&apps);
    strDestroy(&path);
}

void finderAddSteam(Finder* f, strref root)
{
    string path = 0;
    sa_string libraries;
    saInit(&libraries, string, 4);

    saPush(&libraries, strref, root);
    finderCleanPath(&path, root);
    pathJoin(&path, path, _S"steamapps/libraryfolders.vdf");
    vdfValues(&libraries, path, _S"path", true);

    foreach (sarray, idx, string, library, libraries) {
        steamLibrary(f, library);
    }

    saDestroy(&libraries);
    strDestroy(&path);
}
