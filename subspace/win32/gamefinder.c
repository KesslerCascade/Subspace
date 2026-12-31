#include "gamemgr/finder.h"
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

#define UNINSTALL _S"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall"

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

static void findSteam(Finder* f, strref programs)
{
    string path = 0;
    if (regGet(HKEY_CURRENT_USER, _S"SOFTWARE\\Valve\\Steam", _S"SteamPath", &path))
        finderAddSteam(f, path);
    if (regGet(HKEY_LOCAL_MACHINE, _S"SOFTWARE\\Valve\\Steam", _S"InstallPath", &path))
        finderAddSteam(f, path);
    if (!strEmpty(programs)) {
        strConcat(&path, programs, _S"\\Steam");
        finderAddSteam(f, path);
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
        finderCleanPath(&dir, dir);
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
                finderCleanPath(&location, location);
                pathJoin(&path, location, FTL_PROGRAM);
                if (fsIsFile(path))
                    finderAddDir(f, location, _S"Epic Games");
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
            finderAddDir(f, dir, NULL);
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
        finderAddDir(&f, path, _S"GOG");
    findEpic(&f);

    // where installers put it unless told otherwise
    for (int i = 0; i < 2; i++) {
        finderAddDirIn(&f, programs[i], _S"GOG.com/Faster Than Light", _S"GOG");
        finderAddDirIn(&f, programs[i], _S"GOG Galaxy/Games/FTL Advanced Edition", _S"GOG");
        finderAddDirIn(&f, programs[i], _S"FTL", _S"Humble Bundle");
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
            finderCleanPath(exe, *exe);
            ret = fsIsFile(*exe);
        }
    }
    CloseHandle(snap);
    return ret;
}
