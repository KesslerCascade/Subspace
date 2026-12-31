#include "util/syncfolder.h"
#include <cx/fs.h>
#include <cx/platform/win.h>

#define SYNCROOTS _S"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Explorer\\SyncRootManager"

#define MAX_NAME_LEN 1024
#define MAX_PATH_LEN 32768

// What a program leaves in the folder that it synchronizes
static const struct {
    const char* name;
    const char* service;
} marks[] = {
    { ".dropbox.cache", "Dropbox" },
    { ".dropbox", "Dropbox" },
    { ".stfolder", "Syncthing" },
    { ".tmp.driveupload", "Google Drive" },
    { ".tmp.drivedownload", "Google Drive" },
    { ".nextcloudsync.log", "Nextcloud" },
    { ".owncloudsync.log", "ownCloud" },
    { ".sync/ID", "Resilio Sync" },
};

static const wchar_t* const onedrive[] = { L"OneDrive", L"OneDriveConsumer", L"OneDriveCommercial" };

bool pathIsInside(strref path, strref dir)
{
    string base = 0, start = 0;
    strDup(&base, dir);
    while (strEndsWith(base, _S"/")) strSubStrI(&base, 0, (int32)strLen(base) - 1);
    uint32 len = strLen(base);
    strSubStr(&start, path, 0, (int32)len);
    bool ret = len > 0 && strEqi(start, base) &&
        (strLen(path) == len || strGetChar(path, len) == '/');
    strDestroy(&base);
    strDestroy(&start);
    return ret;
}

static bool insideNative(strref path, const wchar_t* native)
{
    string dir = 0;
    strFromUTF16(&dir, native, cstrLenw(native));
    pathFromPlatform(&dir, dir);
    pathNormalize(&dir);
    bool ret = pathIsInside(path, dir);
    strDestroy(&dir);
    return ret;
}

static bool findOneDrive(strref path, wchar_t* buf)
{
    for (int i = 0; i < sizeof(onedrive) / sizeof(onedrive[0]); i++) {
        DWORD len = GetEnvironmentVariableW(onedrive[i], buf, MAX_PATH_LEN);
        if (len > 0 && len < MAX_PATH_LEN && insideNative(path, buf))
            return true;
    }
    return false;
}

// Those that show the state of each file in Explorer are known to Windows
static bool findSyncRoot(string* service, strref path, wchar_t* buf)
{
    HKEY root, user;
    WCHAR name[MAX_NAME_LEN];
    bool ret = false;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, strToUTF16S(SYNCROOTS), 0, KEY_READ | KEY_WOW64_64KEY, &root) != ERROR_SUCCESS)
        return false;

    for (DWORD i = 0; !ret; i++) {
        DWORD len = MAX_NAME_LEN;
        if (RegEnumKeyExW(root, i, name, &len, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
            break;
        // <program>!<user>!<account>
        strFromUTF16(service, name, len);
        int32 end = strFind(*service, 0, _S"!");
        if (end > 0)
            strSubStrI(service, 0, end);
        wcscat_s(name, MAX_NAME_LEN, L"\\UserSyncRoots");
        if (RegOpenKeyExW(root, name, 0, KEY_READ | KEY_WOW64_64KEY, &user) != ERROR_SUCCESS)
            continue;
        for (DWORD j = 0; !ret; j++) {
            DWORD type = 0, size = (MAX_PATH_LEN - 1) * sizeof(WCHAR);
            len        = MAX_NAME_LEN;
            LSTATUS rc = RegEnumValueW(user, j, name, &len, NULL, &type, (BYTE*)buf, &size);
            if (rc != ERROR_SUCCESS)
                break;
            // the terminator may be missing
            buf[size / sizeof(WCHAR)] = 0;
            ret                       = type == REG_SZ && insideNative(path, buf);
        }
        RegCloseKey(user);
    }
    RegCloseKey(root);
    return ret;
}

static bool findMark(string* service, strref path)
{
    string dir = 0, file = 0;
    bool ret   = false;
    strDup(&dir, path);
    do {
        for (int i = 0; !ret && i < sizeof(marks) / sizeof(marks[0]); i++) {
            pathJoin(&file, dir, (strref)marks[i].name);
            ret = fsExist(file);
            if (ret)
                strCopy(service, (strref)marks[i].service);
        }
    } while (!ret && pathParent(&dir, dir));
    strDestroy(&dir);
    strDestroy(&file);
    return ret;
}

// It has a drive of its own, unless the user has chosen a folder
static bool isGoogleDrive(strref path, wchar_t* buf)
{
    WCHAR root[] = L"?:\\";
    string native = 0;
    pathToPlatform(&native, path);
    bool ret = strLen(native) > 2 && strGetChar(native, 1) == ':';
    if (ret) {
        root[0] = strGetChar(native, 0);
        ret     = GetVolumeInformationW(root, buf, MAX_PATH + 1, NULL, NULL, NULL, NULL, 0) &&
            wcscmp(buf, L"Google Drive") == 0;
    }
    strDestroy(&native);
    return ret;
}

bool syncFolderFind(string* service, strref path)
{
    string name = 0;
    strClear(service);
    if (strEmpty(path))
        return false;

    wchar_t* buf = xaAlloc(MAX_PATH_LEN * sizeof(wchar_t));
    bool ret     = findOneDrive(path, buf);
    if (ret)
        strDup(&name, _S"OneDrive");
    ret = ret || findSyncRoot(&name, path, buf) || findMark(&name, path);
    if (!ret && isGoogleDrive(path, buf)) {
        strDup(&name, _S"Google Drive");
        ret = true;
    }
    if (ret)
        strDup(service, name);
    xaFree(buf);
    strDestroy(&name);
    return ret;
}
