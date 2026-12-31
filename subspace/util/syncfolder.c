#include "util/syncfolder.h"
#include <cx/fs.h>

// What a program leaves in the folder that it synchronizes
static const struct {
    const char* name;
    const char* service;
    int32 type;
} marks[] = {
    { ".dropbox.cache", "Dropbox", FS_Directory },
    { ".dropbox", "Dropbox", FS_File },   // on Linux, a directory of this name in the home isn't one
    { ".stfolder", "Syncthing", FS_Directory },
    { ".tmp.driveupload", "Google Drive", FS_Directory },
    { ".tmp.drivedownload", "Google Drive", FS_Directory },
    { ".nextcloudsync.log", "Nextcloud", FS_File },
    { ".owncloudsync.log", "ownCloud", FS_File },
    { ".sync/ID", "Resilio Sync", FS_File },
};

bool pathIsSame(strref a, strref b)
{
#ifdef _PLATFORM_WIN
    return strEqi(a, b);
#else
    return strEq(a, b);
#endif
}

bool pathIsInside(strref path, strref dir)
{
    string base = 0, start = 0;
    strDup(&base, dir);
    while (strEndsWith(base, _S"/")) strSubStrI(&base, 0, (int32)strLen(base) - 1);
    uint32 len = strLen(base);
    strSubStr(&start, path, 0, (int32)len);
    bool ret = len > 0 && pathIsSame(start, base) &&
        (strLen(path) == len || strGetChar(path, len) == '/');
    strDestroy(&base);
    strDestroy(&start);
    return ret;
}

// Both have a database in the folder, with a name of its own in each
static bool hasJournal(strref dir)
{
    FSSearchIter iter;
    bool ret = fsSearchInit(&iter, dir, _S".sync_*.db", false) && fsSearchValid(&iter);
    fsSearchFinish(&iter);
    return ret;
}

bool syncFolderFindMark(string* service, strref path)
{
    string dir = 0, file = 0;
    bool ret   = false;
    strDup(&dir, path);
    do {
        for (int i = 0; !ret && i < sizeof(marks) / sizeof(marks[0]); i++) {
            pathJoin(&file, dir, (strref)marks[i].name);
            ret = fsStat(file, NULL) == marks[i].type;
            if (ret)
                strCopy(service, (strref)marks[i].service);
        }
        if (!ret && fsIsDir(dir) && hasJournal(dir)) {
            strDup(service, _S"Nextcloud or ownCloud");
            ret = true;
        }
    } while (!ret && pathParent(&dir, dir));
    strDestroy(&dir);
    strDestroy(&file);
    return ret;
}
