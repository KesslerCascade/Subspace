#include "subspace.h"
#include <cx/fs.h>
#include <cx/log.h>
#include <cx/platform/base.h>
#include <cx/string.h>

#include <cx/format.h>
#include <cx/platform/win.h>
#include <cx/platform/win/win_time.h>
#include <cx/utils.h>

#include <shellapi.h>

#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

#pragma comment(                                                                   \
    linker,                                                                        \
    "/manifestdependency:\"type='win32' name='Microsoft.Windows.Common-Controls' " \
    "version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

void fatalError(strref msg, bool winerr)
{
    string mboxtext = 0;

    if (winerr) {
        WCHAR winmsgbuf[1024];
        FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM, NULL, GetLastError(), 0, winmsgbuf, 1024, NULL);
        string winmsg = 0;
        strFromUTF16(&winmsg, winmsgbuf, cstrLenw(winmsgbuf));
        strFormat(&mboxtext, _S"${string}\n\n${string}", stvar(strref, msg), stvar(string, winmsg));
        strDestroy(&winmsg);
    } else {
        strDup(&mboxtext, msg);
    }

    logFmt(Fatal, _S"FATAL ERROR: ${string}", stvar(string, mboxtext));
    MessageBoxW(NULL, strToUTF16S(mboxtext), strToUTF16S(_S"Subspace"), MB_ICONERROR | MB_OK);

    strDestroy(&mboxtext);

    ExitProcess(1);
}

void computerName(string* out)
{
    wchar_t name[256];
    DWORD len = 256;
    if (GetComputerNameExW(ComputerNamePhysicalDnsHostname, name, &len))
        strFromUTF16(out, name, len);
    else
        strClear(out);
}

void systemLanguage(string* out)
{
    wchar_t name[LOCALE_NAME_MAX_LENGTH];
    int len = LCIDToLocaleName(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT),
                               name,
                               LOCALE_NAME_MAX_LENGTH,
                               0);
    if (len > 1)
        strFromUTF16(out, name, len - 1);
    else
        strClear(out);
}

bool fileInUse(strref path)
{
    string native = 0;
    pathToPlatform(&native, path);
    HANDLE h = CreateFileW(strToUTF16S(native),
                           GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                           NULL,
                           OPEN_EXISTING,
                           0,
                           NULL);
    bool ret = h == INVALID_HANDLE_VALUE && GetLastError() == ERROR_SHARING_VIOLATION;
    if (h != INVALID_HANDLE_VALUE)
        CloseHandle(h);
    strDestroy(&native);
    return ret;
}

static HANDLE folderlock = INVALID_HANDLE_VALUE;

bool lockFolder(strref path)
{
    string native = 0;
    strConcat(&native, path, LOCK_FILENAME);
    pathToPlatform(&native, native);
    // It goes away with the program, however that ends
    folderlock = CreateFileW(strToUTF16S(native),
                             GENERIC_WRITE | DELETE,
                             FILE_SHARE_READ,
                             NULL,
                             OPEN_ALWAYS,
                             FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE,
                             NULL);
    // a folder that can't be written to is noticed later
    bool ret   = folderlock != INVALID_HANDLE_VALUE || GetLastError() != ERROR_SHARING_VIOLATION;
    strDestroy(&native);
    return ret;
}

void unlockFolder(void)
{
    if (folderlock != INVALID_HANDLE_VALUE)
        CloseHandle(folderlock);
    folderlock = INVALID_HANDLE_VALUE;
}

bool folderInUse(strref path)
{
    string file = 0;
    strConcat(&file, path, LOCK_FILENAME);
    bool ret = fsExist(file) && fileInUse(file);
    // older versions don't have that, but Windows keeps others from writing to a program that runs
    strConcat(&file, path, _S"/subspace.exe");
    ret = ret || (fsExist(file) && fileInUse(file));
    strDestroy(&file);
    return ret;
}

static DYNAMIC_TIME_ZONE_INFORMATION dtzi;

static LazyInitState timezones_init;
static void initTimeZones(void* dummy)
{
    GetDynamicTimeZoneInformation(&dtzi);
}

int64 toLocalTime(int64 time)
{
    lazyInit(&timezones_init, initTimeZones, NULL);

    FILETIME ft;
    SYSTEMTIME st;
    SYSTEMTIME lst;
    TIME_ZONE_INFORMATION tzi;
    TimeParts parts;
    timeDecompose(&parts, time);
    timeToFileTime(time, &ft);
    FileTimeToSystemTime(&ft, &st);
    GetTimeZoneInformationForYear(parts.year, &dtzi, &tzi);
    SystemTimeToTzSpecificLocalTime(&tzi, &st, &lst);
    SystemTimeToFileTime(&lst, &ft);
    return timeFromFileTime(&ft);
}

bool openFolder(strref fpath)
{
    string native = 0;
    pathToPlatform(&native, fpath);

    uint16* npath  = strToUTF16S(native);
    HINSTANCE inst = npath ? ShellExecuteW(NULL, L"explore", npath, NULL, NULL, SW_SHOW) : NULL;

    strDestroy(&native);
    return (intptr)inst > 32;
}

bool openPage(strref fpath)
{
    string native = 0;
    pathToPlatform(&native, fpath);

    uint16* npath  = strToUTF16S(native);
    HINSTANCE inst = npath && strEndsWithi(native, _S".html") ?
        ShellExecuteW(NULL, L"open", npath, NULL, NULL, SW_SHOW) :
        NULL;

    strDestroy(&native);
    return (intptr)inst > 32;
}

bool openURL(strref url)
{
    // anything else would be run
    if (!strBeginsWith(url, _S"https://") && !strBeginsWith(url, _S"http://"))
        return false;

    return (intptr)ShellExecuteW(NULL, L"open", strToUTF16S(url), NULL, NULL, SW_SHOW) > 32;
}

bool dataFolder(string* out, strref installdir)
{
    strDup(out, installdir);
    return true;
}

void styleControls(void)
{
}
