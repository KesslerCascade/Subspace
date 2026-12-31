#include "pack.h"
#include <cx/digest/digest.h>
#include <cx/format.h>
#include <cx/log.h>
#include <cx/serialize/jsonout.h>
#include <cx/serialize/jsonparse.h>
#include <cx/time.h>
#include <mod/zipfile.h>
#include <zlib.h>
#include "subspace.h"

#define INFO_NAME    _S"info.json"
#define LOCAL_SIZE   30
#define CENTRAL_SIZE 46
#define END_SIZE     22
#define CHUNK        65536
#define MAX_PACKED   0x7fffffff

#define ZIP_VERSION 20
#define ZIP_UTF8    0x800   // the names are

static uint8* put16(uint8* p, uint32 val)
{
    p[0] = (uint8)val;
    p[1] = (uint8)(val >> 8);
    return p + 2;
}

static uint8* put32(uint8* p, uint32 val)
{
    return put16(put16(p, val), val >> 16);
}

static void hashText(_Inout_ string* out, _In_reads_(32) const uint8* hash)
{
    static const char digits[] = "0123456789abcdef";
    char* buf                  = strBuffer(out, 64);
    for (int i = 0; i < 32; i++) {
        buf[i * 2]     = digits[hash[i] >> 4];
        buf[i * 2 + 1] = digits[hash[i] & 15];
    }
    strSetLen(out, 64);
}

void packHash(_Inout_ string* out, _In_reads_bytes_(size) const uint8* data, size_t size)
{
    uint8 hash[32];
    Digest digest;
    digestInit(&digest, DIGEST_SHA256);
    digestUpdate(&digest, data, (uint32)size);
    digestFinish(&digest, hash);
    hashText(out, hash);
}

static uint32 dosTime(int64 time)
{
    TimeParts tp;
    timeDecompose(&tp, toLocalTime(time));
    if (tp.year < 1980 || tp.year > 2107)
        return 0x210000;   // the first day there is
    return (uint32)(tp.year - 1980) << 25 | (uint32)tp.month << 21 | (uint32)tp.day << 16 |
        (uint32)tp.hour << 11 | (uint32)tp.minute << 5 | tp.second / 2;
}

void packBegin(_Out_ Pack* pack, strref path)
{
    *pack = (Pack) { 0 };
    strDup(&pack->path, path);
    strConcat(&pack->temp, path, _S".tmp");
    pack->files = ssdCreateArray();
    saInit(&pack->entries, opaque(PackEntry), 4);
    pack->file   = fsOpen(pack->temp, FS_Overwrite);
    pack->failed = !pack->file;
}

static void put(Pack* pack, const void* data, size_t size)
{
    pack->failed = pack->failed || !fsWrite(pack->file, data, size, NULL);
}

static void putLocal(Pack* pack, const PackEntry* ent)
{
    uint8 buf[LOCAL_SIZE];
    uint8* p = buf;
    p        = put32(p, 0x04034b50);
    p        = put16(p, ZIP_VERSION);
    p        = put16(p, ZIP_UTF8);
    p        = put16(p, ent->method);
    p        = put32(p, ent->dostime);
    p        = put32(p, ent->crc);
    p        = put32(p, ent->csize);
    p        = put32(p, ent->size);
    p        = put16(p, strLen(ent->name));
    p        = put16(p, 0);
    put(pack, buf, sizeof(buf));
}

// Adds what is in data, or in a file if there is one
static void add(Pack* pack, strref name, Buffer data, FSFile* src, int64 time, string* hash)
{
    if (pack->failed)
        return;

    PackEntry ent = { .method = Z_DEFLATED, .dostime = dosTime(time) };
    strDup(&ent.name, name);
    int64 start = fsSeek(pack->file, 0, FS_Cur);
    int64 size  = 0, csize = 0;
    ent.off     = (uint32)start;

    // the sizes are only known at the end, and go there then
    putLocal(pack, &ent);
    put(pack, strC(ent.name), strLen(ent.name));

    z_stream zs = { 0 };
    uint8* in   = src ? xaAlloc(CHUNK) : NULL;
    uint8* out  = xaAlloc(CHUNK);
    Digest digest;
    digestInit(&digest, DIGEST_SHA256);
    if (deflateInit2(&zs, Z_DEFAULT_COMPRESSION, Z_DEFLATED, -MAX_WBITS, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
        pack->failed = true;
        goto out;
    }

    bool last = false;
    while (!last && !pack->failed) {
        const uint8* chunk = in;
        size_t got         = 0;
        if (src) {
            if (!fsRead(src, in, CHUNK, &got))
                pack->failed = true;
            last = got == 0;
        } else {
            chunk = data ? data->data : (const uint8*)"";
            got   = bufLen(data);
            last  = true;
        }
        digestUpdate(&digest, chunk, (uint32)got);
        ent.crc = crc32(ent.crc, chunk, (uInt)got);
        size += got;

        zs.next_in  = (Bytef*)chunk;
        zs.avail_in = (uInt)got;
        do {
            zs.next_out  = out;
            zs.avail_out = CHUNK;
            deflate(&zs, last ? Z_FINISH : Z_NO_FLUSH);
            put(pack, out, CHUNK - zs.avail_out);
            csize += CHUNK - zs.avail_out;
        } while (zs.avail_out == 0 && !pack->failed);
        if (size > MAX_PACKED || start + csize > MAX_PACKED)
            pack->failed = true;
    }
    deflateEnd(&zs);

    uint8 sum[32];
    digestFinish(&digest, sum);
    hashText(hash, sum);

    ent.size  = (uint32)size;
    ent.csize = (uint32)csize;
    pack->failed = pack->failed || fsSeek(pack->file, start, FS_Set) != start;
    putLocal(pack, &ent);
    pack->failed = pack->failed || fsSeek(pack->file, 0, FS_End) < 0;

out:
    xaFree(in);
    xaFree(out);
    saPush(&pack->entries, opaque, ent);
}

static void addListed(Pack* pack, strref name, Buffer data, FSFile* src, int64 time)
{
    string hash = 0;
    add(pack, name, data, src, time, &hash);
    if (!pack->failed) {
        SSDNode* node = ssdCreateHashtable();
        int32 last    = saSize(pack->entries) - 1;
        ssdSet(node, _S"name", true, stvar(strref, name));
        ssdSet(node, _S"size", true, stvar(int64, pack->entries.a[last].size));
        ssdSet(node, _S"time", true, stvar(int64, time));
        ssdSet(node, _S"sha256", true, stvar(string, hash));
        ssdAppend(pack->files, NULL, false, stvar(object, node));
        objRelease(&node);
    }
    strDestroy(&hash);
}

void packAdd(_Inout_ Pack* pack, strref name, _In_opt_ Buffer data, int64 time)
{
    addListed(pack, name, data, NULL, time);
}

void packAddFile(_Inout_ Pack* pack, strref name, strref path)
{
    FSStat stat  = { 0 };
    FSFile* file = fsStat(path, &stat) == FS_File ? fsOpen(path, FS_Read) : NULL;
    if (file) {
        addListed(pack, name, NULL, file, stat.modified);
        fileClose(&file);
    } else {
        pack->failed = true;
    }
}

static void putDirectory(Pack* pack)
{
    int64 start = pack->failed ? 0 : fsSeek(pack->file, 0, FS_Cur);
    foreach (sarray, idx, PackEntry, ent, pack->entries) {
        uint8 buf[CENTRAL_SIZE] = { 0 };
        uint8* p                = buf;
        p                       = put32(p, 0x02014b50);
        p                       = put16(p, ZIP_VERSION);
        p                       = put16(p, ZIP_VERSION);
        p                       = put16(p, ZIP_UTF8);
        p                       = put16(p, ent.method);
        p                       = put32(p, ent.dostime);
        p                       = put32(p, ent.crc);
        p                       = put32(p, ent.csize);
        p                       = put32(p, ent.size);
        p                       = put16(p, strLen(ent.name));
        put32(buf + 42, ent.off);
        put(pack, buf, sizeof(buf));
        put(pack, strC(ent.name), strLen(ent.name));
    }

    if (pack->failed)
        return;
    uint8 end[END_SIZE] = { 0 };
    put32(end, 0x06054b50);
    put16(end + 8, saSize(pack->entries));
    put16(end + 10, saSize(pack->entries));
    put32(end + 12, (uint32)(fsSeek(pack->file, 0, FS_Cur) - start));
    put32(end + 16, (uint32)start);
    put(pack, end, sizeof(end));
}

bool packEnd(_Inout_ Pack* pack, _In_opt_ SSDNode* info)
{
    string text = 0, hash = 0;
    Buffer data = NULL;

    if (info && !pack->failed) {
        ssdGraft(info, _S"files", pack->files, NULL);
        jsonTreeToString(&text, info, JSON_Pretty);
        bufAppendBytes(&data, (const uint8*)strC(text), strLen(text));
        add(pack, INFO_NAME, data, NULL, clockWall(), &hash);
        putDirectory(pack);
        pack->failed = pack->failed || !fsFlush(pack->file);
    }

    if (pack->file)
        fileClose(&pack->file);
    bool ret = info && !pack->failed && fsRename(pack->temp, pack->path);
    if (!ret && fsExist(pack->temp))
        fsDelete(pack->temp);

    foreach (sarray, idx, PackEntry, ent, pack->entries) {
        strDestroy(&pack->entries.a[idx].name);
    }
    saDestroy(&pack->entries);
    objRelease(&pack->files);
    strDestroy(&pack->path);
    strDestroy(&pack->temp);
    strDestroy(&text);
    strDestroy(&hash);
    bufDestroy(&data);
    return ret;
}

static bool readEntry(Buffer* out, ZipFile* zip, strref name)
{
    string err = 0;
    bool ret   = false;
    foreach (sarray, idx, ZipEntry*, ent, zip->entries) {
        if (strEq(ent->name, name)) {
            ret = zipfileRead(zip, ent, out, &err);
            break;
        }
    }
    strDestroy(&err);
    return ret;
}

static SSDNode* readInfo(ZipFile* zip)
{
    string text  = 0;
    Buffer data  = NULL;
    SSDNode* ret = NULL;
    if (readEntry(&data, zip, INFO_NAME)) {
        memcpy(strBuffer(&text, (uint32)bufLen(data)), data->data, bufLen(data));
        strSetLen(&text, (uint32)bufLen(data));
        ret = jsonTreeFromString(text);
    }
    strDestroy(&text);
    bufDestroy(&data);
    return ret;
}

// @return false if it should be there, but isn't as it was
static bool readListed(PackFile* file, ZipFile* zip, SSDNode* info)
{
    string path = 0, name = 0, listed = 0, hash = 0;
    int32 count = ssdCount(info, _S"files", false);
    bool ret    = true;
    for (int32 i = 0; i < count; i++) {
        strFormat(&path, _S"files[${int}]/name", stvar(int32, i));
        ssdStringOut(info, path, &name);
        if (!strEq(name, file->name))
            continue;

        ret = readEntry(&file->data, zip, name);
        if (ret) {
            packHash(&hash, file->data ? file->data->data : (const uint8*)"", bufLen(file->data));
            strFormat(&path, _S"files[${int}]/sha256", stvar(int32, i));
            ssdStringOut(info, path, &listed);
            strFormat(&path, _S"files[${int}]/time", stvar(int32, i));
            file->time = ssdVal(int64, info, path, 0);
            ret        = strEq(hash, listed);
        }
        break;
    }
    strDestroy(&path);
    strDestroy(&name);
    strDestroy(&listed);
    strDestroy(&hash);
    return ret;
}

void packFilesDestroy(_Inout_updates_(count) PackFile* files, int32 count)
{
    for (int32 i = 0; i < count; i++) bufDestroy(&files[i].data);
}

SSDNode* packRead(strref path, _Inout_updates_(count) PackFile* files, int32 count)
{
    string err    = 0;
    ZipFile* zip  = zipfileOpen(filesys, path, &err);
    SSDNode* info = zip ? readInfo(zip) : NULL;
    bool ok       = info != NULL;
    for (int32 i = 0; ok && i < count; i++) ok = readListed(&files[i], zip, info);
    if (!ok) {
        logFmt(Warn, _S"Backup: ${string} is damaged: ${string}", stvar(strref, path), stvar(string, err));
        packFilesDestroy(files, count);
        objRelease(&info);
    }
    objRelease(&zip);
    strDestroy(&err);
    return info;
}

SSDNode* packInfo(strref path)
{
    string err    = 0;
    ZipFile* zip  = zipfileOpen(filesys, path, &err);
    SSDNode* info = zip ? readInfo(zip) : NULL;
    objRelease(&zip);
    strDestroy(&err);
    return info;
}
