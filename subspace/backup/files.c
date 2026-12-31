#include <cx/format.h>
#include <cx/log.h>
#include <cx/serialize/jsonout.h>
#include <cx/serialize/jsonparse.h>
#include <cx/time.h>
#include "backup/backup_private.h"
#include <ctype.h>
#include <string.h>

#define MAX_JSON (32 * 1024 * 1024)

bool bkReadFile(Buffer* out, strref path, size_t maxsize, int64* time)
{
    FSStat stat = { 0 };
    bufDestroy(out);
    if (fsStat(path, &stat) != FS_File || stat.size > maxsize)
        return false;
    FSFile* file = fsOpen(path, FS_Read);
    if (!file)
        return false;

    size_t got = 0;
    uint8* buf = bufReserve(out, (size_t)stat.size + 1);
    bool ret   = fsRead(file, buf, (size_t)stat.size + 1, &got) && got == stat.size;
    fileClose(&file);
    if (ret)
        (*out)->len = got;
    else
        bufDestroy(out);
    if (time)
        *time = stat.modified;
    return ret;
}

SSDNode* bkReadJson(strref path)
{
    string text  = 0;
    Buffer data  = NULL;
    SSDNode* ret = NULL;
    if (bkReadFile(&data, path, MAX_JSON, NULL)) {
        memcpy(strBuffer(&text, (uint32)bufLen(data)), data->data, bufLen(data));
        strSetLen(&text, (uint32)bufLen(data));
        ret = jsonTreeFromString(text);
    }
    bufDestroy(&data);
    strDestroy(&text);
    return ret;
}

bool bkWriteJson(strref path, SSDNode* tree)
{
    string text = 0, temp = 0;
    strConcat(&temp, path, _S".tmp");
    bool ret     = jsonTreeToString(&text, tree, JSON_Pretty);
    FSFile* file = ret ? fsOpen(temp, FS_Overwrite) : NULL;
    ret          = file && fsWriteString(file, text, NULL);
    if (file)
        fileClose(&file);
    if (ret && fsExist(path))
        fsDelete(path);
    ret = ret && fsRename(temp, path);
    if (!ret && fsExist(temp))
        fsDelete(temp);
    strDestroy(&text);
    strDestroy(&temp);
    return ret;
}

void bkListFiles(sa_string* out, strref dir, strref prefix, strref ext)
{
    FSSearchIter iter;
    saInit(out, string, 32, SA_Sorted);
    if (!fsIsDir(dir))
        return;
    if (fsSearchInit(&iter, dir, NULL, false)) {
        while (fsSearchValid(&iter)) {
            if (iter.type == FS_File && strBeginsWith(iter.name, prefix)) {
                if (strEndsWith(iter.name, ext)) {
                    saPush(out, string, iter.name);
                } else if (strEndsWith(iter.name, _S".tmp")) {
                    string path = 0;
                    pathJoin(&path, dir, iter.name);
                    fsDelete(path);
                    strDestroy(&path);
                }
            }
            fsSearchNext(&iter);
        }
    }
    fsSearchFinish(&iter);
}

void bkListDirs(sa_string* out, strref dir)
{
    FSSearchIter iter;
    saInit(out, string, 8, SA_Sorted);
    if (!fsIsDir(dir))
        return;
    if (fsSearchInit(&iter, dir, NULL, false)) {
        while (fsSearchValid(&iter)) {
            if (iter.type == FS_Directory)
                saPush(out, string, iter.name);
            fsSearchNext(&iter);
        }
    }
    fsSearchFinish(&iter);
}

bool bkSafeName(strref name)
{
    static const char* reserved[] = { "CON", "PRN", "AUX", "NUL", "COM", "LPT" };
    uint32 len = strLen(name);
    if (len == 0 || len > 200 || strGetChar(name, 0) == '.' || strGetChar(name, 0) == ' ' ||
        strGetChar(name, len - 1) == '.' || strGetChar(name, len - 1) == ' ')
        return false;
    for (uint32 i = 0; i < len; i++) {
        uint8 c = strGetChar(name, i);
        if (c < 32 || c == 127 || strchr("\\/:*?\"<>|", c))
            return false;
    }

    // names of devices, with a number and an extension or without
    string stem = 0;
    int32 dot   = strFind(name, 0, _S".");
    strSubStr(&stem, name, 0, dot >= 0 ? dot : (int32)len);
    if (strLen(stem) == 4 && isdigit(strGetChar(stem, 3)))
        strSubStrI(&stem, 0, 3);
    bool ret = true;
    for (int i = 0; i < sizeof(reserved) / sizeof(reserved[0]); i++)
        ret = ret && !strEqi(stem, (strref)reserved[i]);
    strDestroy(&stem);
    return ret;
}

bool bkHashFile(string* out, Buffer* data, strref path, int64* time)
{
    Buffer own  = NULL;
    Buffer* buf = data ? data : &own;
    strClear(out);
    bool ret = bkReadFile(buf, path, MAX_HASHED, time);
    if (ret)
        packHash(out, *buf ? (*buf)->data : (const uint8*)"", bufLen(*buf));
    bufDestroy(&own);
    return ret;
}

void bkDeleteFile(strref dir, strref name)
{
    string path = 0;
    pathJoin(&path, dir, name);
    if (!fsDelete(path))
        logFmt(Warn, _S"Backup: Can't delete ${string}", stvar(string, path));
    strDestroy(&path);
}

void bkDatedName(string* out, int64 time, strref uid)
{
    TimeParts tp;
    timeDecompose(&tp, time);
    strFormat(out,
              _S"${0int(4)}${0int(2)}${0int(2)}-${0int(2)}${0int(2)}${0int(2)}-${string}.zip",
              stvar(int32, tp.year),
              stvar(int32, tp.month),
              stvar(int32, tp.day),
              stvar(int32, tp.hour),
              stvar(int32, tp.minute),
              stvar(int32, tp.second),
              stvar(strref, uid));
}

static int64 datedTime(strref name)
{
    static const uint8 digits[] = { 0, 1, 2, 3, 4, 5, 6, 7, 9, 10, 11, 12, 13, 14 };
    int32 n[14];
    if (strLen(name) < 16 || strGetChar(name, 8) != '-' || strGetChar(name, 15) != '-')
        return 0;
    for (int i = 0; i < 14; i++) {
        n[i] = strGetChar(name, digits[i]) - '0';
        if (n[i] < 0 || n[i] > 9)
            return 0;
    }
    TimeParts tp = { .year   = n[0] * 1000 + n[1] * 100 + n[2] * 10 + n[3],
                     .month  = (uint8)(n[4] * 10 + n[5]),
                     .day    = (uint8)(n[6] * 10 + n[7]),
                     .hour   = (uint8)(n[8] * 10 + n[9]),
                     .minute = (uint8)(n[10] * 10 + n[11]),
                     .second = (uint8)(n[12] * 10 + n[13]) };
    return timeCompose(&tp);
}

void bkListDated(sa_string* names, sa_int64* times, strref dir)
{
    sa_string all;
    saInit(names, string, 32);
    saInit(times, int64, 32);
    bkListFiles(&all, dir, _S"", _S".zip");
    foreach (sarray, idx, string, name, all) {
        int64 time = datedTime(name);
        if (time > 0) {
            saPush(names, string, name);
            saPush(times, int64, time);
        }
    }
    saDestroy(&all);
}
