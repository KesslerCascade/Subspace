#include "gamemgr/gamefinder.h"
#include "process.h"

#include <cx/format.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/serialize/jsonparse.h>
#include <cx/serialize/sbfile.h>
#include <cx/sys.h>

#include <cx/platform/win.h>
#include <tlhelp32.h>

#define FTL_EXE   _S"FTLGame.exe"
#define UNINSTALL _S"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall"

// Steam's text files are a few kilobytes
#define MAX_TEXT (4 * 1024 * 1024)

typedef struct Finder {
    sa_string* exes;
    sa_string* stores;
} Finder;

static void cleanPath(string* path, strref in)
{
    pathFromPlatform(path, in);
    pathNormalize(path);
}

// Adds the copy in a directory, if there is one
static void addDir(Finder* f, strref dir, strref store)
{
    if (strEmpty(dir))
        return;

    string exe = 0;
    cleanPath(&exe, dir);
    pathJoin(&exe, exe, FTL_EXE);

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

static void addDirIn(Finder* f, strref parent, strref dir, strref store)
{
    if (strEmpty(parent))
        return;

    string path = 0;
    cleanPath(&path, parent);
    pathJoin(&path, path, dir);
    addDir(f, path, store);
    strDestroy(&path);
}

/* ---------- Registry ---------- */

static HKEY regOpen(HKEY root, strref path, REGSAM view)
{
    HKEY ret = NULL;
    if (RegOpenKeyExW(root, strToUTF16S(path), 0, KEY_READ | view, &ret) != ERROR_SUCCESS)
        return NULL;
    return ret;
}

static bool regValue(HKEY key, strref name, string* out)
{
    DWORD type = 0, sz = 0;
    strClear(out);

    if (RegQueryValueExW(key, strToUTF16S(name), NULL, &type, NULL, &sz) != ERROR_SUCCESS ||
        type != REG_SZ || sz < sizeof(WCHAR))
        return false;

    // the terminator may be missing
    WCHAR* buf = xaAlloc(sz + sizeof(WCHAR), XA_Zero);
    if (RegQueryValueExW(key, strToUTF16S(name), NULL, NULL, (BYTE*)buf, &sz) == ERROR_SUCCESS)
        strFromUTF16(out, buf, cstrLenw(buf));
    xaFree(buf);
    return !strEmpty(*out);
}

static bool regGet(HKEY root, strref path, strref name, string* out)
{
    // the stores are 32-bit programs, whatever Windows is
    static const REGSAM views[] = { KEY_WOW64_32KEY, KEY_WOW64_64KEY };

    strClear(out);
    for (int i = 0; i < 2 && strEmpty(*out); i++) {
        HKEY key = regOpen(root, path, views[i]);
        if (key) {
            regValue(key, name, out);
            RegCloseKey(key);
        }
    }
    return !strEmpty(*out);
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
                (libraries && isNumber(key) && strFind((strref)tok, 0, _S":\\") != -1))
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

    cleanPath(&apps, library);
    pathJoin(&apps, apps, _S"steamapps");

    pathJoin(&path, apps, _S"appmanifest_212680.acf");
    vdfValues(&dirs, path, _S"installdir", false);
    if (saSize(dirs) == 0)
        saPush(&dirs, strref, _S"FTL Faster Than Light");

    pathJoin(&path, apps, _S"common");
    foreach (sarray, idx, string, dir, dirs) {
        addDirIn(f, path, dir, _S"Steam");
    }

    saDestroy(&dirs);
    strDestroy(&apps);
    strDestroy(&path);
}

static void steamRoot(Finder* f, strref root)
{
    string path = 0;
    sa_string libraries;
    saInit(&libraries, string, 4);

    saPush(&libraries, strref, root);
    cleanPath(&path, root);
    pathJoin(&path, path, _S"steamapps/libraryfolders.vdf");
    vdfValues(&libraries, path, _S"path", true);

    foreach (sarray, idx, string, library, libraries) {
        steamLibrary(f, library);
    }

    saDestroy(&libraries);
    strDestroy(&path);
}

static void findSteam(Finder* f, strref programs)
{
    string path = 0;
    if (regGet(HKEY_CURRENT_USER, _S"SOFTWARE\\Valve\\Steam", _S"SteamPath", &path))
        steamRoot(f, path);
    if (regGet(HKEY_LOCAL_MACHINE, _S"SOFTWARE\\Valve\\Steam", _S"InstallPath", &path))
        steamRoot(f, path);
    if (!strEmpty(programs)) {
        strConcat(&path, programs, _S"\\Steam");
        steamRoot(f, path);
    }
    strDestroy(&path);
}

/* ---------- Epic Games ---------- */

static void epicValue(_In_ JSONParseEvent* ev, _Inout_opt_ void* userdata)
{
    if (ev->etype == JSON_String && ev->ctx->ctype == JSON_Object &&
        strEq(ev->ctx->cdata.curKey, _S"InstallLocation"))
        strDup((string*)userdata, ev->edata.strData);
}

// The launcher keeps a JSON file for each game that is installed
static void findEpic(Finder* f)
{
    string dir = 0, path = 0, location = 0;

    if (!regGet(HKEY_LOCAL_MACHINE,
                _S"SOFTWARE\\Epic Games\\EpicGamesLauncher",
                _S"AppDataPath",
                &dir) &&
        envGet(&dir, _S"ProgramData"))
        strAppend(&dir, _S"\\Epic\\EpicGamesLauncher\\Data");

    if (!strEmpty(dir)) {
        cleanPath(&dir, dir);
        pathJoin(&dir, dir, _S"Manifests");

        FSSearchIter iter;
        fsSearchInit(&iter, dir, _S"*.item", false);
        for (; fsSearchValid(&iter); fsSearchNext(&iter)) {
            pathJoin(&path, dir, iter.name);
            FSFile* file = fsOpen(path, FS_Read);
            if (!file)
                continue;

            strClear(&location);
            StreamBuffer* sb = sbufCreate(4096);
            if (sbufFilePRegisterPull(sb, file, false) && jsonParse(sb, epicValue, &location) &&
                !strEmpty(location)) {
                // there is one for every game, so the others aren't worth mentioning
                cleanPath(&location, location);
                pathJoin(&path, location, FTL_EXE);
                if (fsIsFile(path))
                    addDir(f, location, _S"Epic Games");
            }
            fileClose(&file);
            sbufRelease(&sb);
        }
        fsSearchFinish(&iter);
    }

    strDestroy(&dir);
    strDestroy(&path);
    strDestroy(&location);
}

/* ---------- Everything else ---------- */

// Looks through the list of installed programs
static void findInstalled(Finder* f, HKEY root, REGSAM view)
{
    HKEY list = regOpen(root, UNINSTALL, view);
    if (!list)
        return;

    string title = 0, dir = 0;
    WCHAR name[256];
    DWORD len = 256;
    for (DWORD i = 0; RegEnumKeyExW(list, i, name, &len, NULL, NULL, NULL, NULL) == ERROR_SUCCESS;
         i++, len = 256) {
        HKEY key;
        if (RegOpenKeyExW(list, name, 0, KEY_READ | view, &key) != ERROR_SUCCESS)
            continue;

        if (regValue(key, _S"DisplayName", &title) &&
            (strFind(title, 0, _S"FTL") != -1 ||
             strFindi(title, 0, _S"Faster Than Light") != -1) &&
            regValue(key, _S"InstallLocation", &dir))
            addDir(f, dir, NULL);
        RegCloseKey(key);
    }

    strDestroy(&title);
    strDestroy(&dir);
    RegCloseKey(list);
}

void gameFind(_Inout_ sa_string* exes, _Inout_ sa_string* stores)
{
    Finder f           = { .exes = exes, .stores = stores };
    string path        = 0;
    string programs[2] = { 0 };

    envGet(&programs[0], _S"ProgramFiles(x86)");
    // for a 32-bit program, ProgramFiles is the same as the above
    if (!envGet(&programs[1], _S"ProgramW6432"))
        envGet(&programs[1], _S"ProgramFiles");

    findSteam(&f, strEmpty(programs[0]) ? programs[1] : programs[0]);
    if (regGet(HKEY_LOCAL_MACHINE, _S"SOFTWARE\\GOG.com\\Games\\1207659102", _S"path", &path))
        addDir(&f, path, _S"GOG");
    findEpic(&f);

    // where installers put it unless told otherwise
    for (int i = 0; i < 2; i++) {
        addDirIn(&f, programs[i], _S"GOG.com/Faster Than Light", _S"GOG");
        addDirIn(&f, programs[i], _S"GOG Galaxy/Games/FTL Advanced Edition", _S"GOG");
        addDirIn(&f, programs[i], _S"FTL", _S"Humble Bundle");
    }

    findInstalled(&f, HKEY_LOCAL_MACHINE, KEY_WOW64_32KEY);
    findInstalled(&f, HKEY_LOCAL_MACHINE, KEY_WOW64_64KEY);
    findInstalled(&f, HKEY_CURRENT_USER, 0);

    for (int i = 0; i < 2; i++) strDestroy(&programs[i]);
    strDestroy(&path);
}

bool gameFindRunning(_Inout_ string* exe)
{
    bool ret    = false;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE)
        return false;

    PROCESSENTRY32W ent = { .dwSize = sizeof(ent) };
    for (BOOL more = Process32FirstW(snap, &ent); more && !ret; more = Process32NextW(snap, &ent)) {
        if (_wcsicmp(ent.szExeFile, L"FTLGame.exe") != 0)
            continue;

        ProcessHandle proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,
                                         FALSE,
                                         ent.th32ProcessID);
        if (proc) {
            ret = procGetName(&proc, exe);
            procCloseHandle(&proc);
        }
        if (ret) {
            cleanPath(exe, *exe);
            ret = fsIsFile(*exe);
        }
    }
    CloseHandle(snap);
    return ret;
}
