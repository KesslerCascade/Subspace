// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "mod/zipfile.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <zlib.h>
#include "mod/modtext.h"

#define END_SIZE     22
#define CENTRAL_SIZE 46
#define LOCAL_SIZE   30
#define MAX_ENTRY    0x20000000   // a file larger than this isn't from a mod

_objfactory_guaranteed ZipEntry* ZipEntry_create(_In_opt_ strref name)
{
    ZipEntry* self;
    self = objInstCreate(ZipEntry);

    strDup(&self->name, name);

    objInstInit(self);
    return self;
}

static uint32 get16(const uint8* p)
{
    return p[0] | (uint32)p[1] << 8;
}

static uint32 get32(const uint8* p)
{
    return get16(p) | get16(p + 2) << 16;
}

static bool readAt(VFSFile* file, int64 off, uint8* buf, size_t sz)
{
    size_t didread = 0;
    return vfsSeek(file, off, FS_Set) == off && vfsRead(file, buf, sz, &didread) && didread == sz;
}

static int entCmp(const void* p1, const void* p2)
{
    uint32 off1 = (*(ZipEntry* const*)p1)->off;
    uint32 off2 = (*(ZipEntry* const*)p2)->off;
    return off1 < off2 ? -1 : off1 > off2;
}

static bool readDirectory(ZipFile* self, const uint8* dir, uint32 dirsize, uint32 count)
{
    uint32 pos = 0;
    for (uint32 i = 0; i < count; i++) {
        const uint8* p = dir + pos;
        if (dirsize - pos < CENTRAL_SIZE || memcmp(p, "PK\1\2", 4) != 0)
            return false;

        uint32 namelen = get16(p + 28);
        uint32 total   = CENTRAL_SIZE + namelen + get16(p + 30) + get16(p + 32);
        if (dirsize - pos < total)
            return false;

        string name = 0;
        modTextDecode(&name, p + CENTRAL_SIZE, namelen);
        strReplaceChar(&name, name, '\\', '/');

        ZipEntry* ent  = zipentryCreate(name);
        ent->encrypted = get16(p + 8) & 1;
        ent->method    = (uint16)get16(p + 10);
        ent->crc       = get32(p + 16);
        ent->csize     = get32(p + 20);
        ent->size      = get32(p + 24);
        ent->off       = get32(p + 42);
        saPushC(&self->entries, object, &ent);

        strDestroy(&name);
        pos += total;
    }

    // Slipstream reads zip files from front to back
    if (saSize(self->entries) > 1)
        qsort(self->entries.a, saSize(self->entries), sizeof(self->entries.a[0]), entCmp);
    return true;
}

static bool load(ZipFile* self)
{
    uint8 end[END_SIZE];
    bool ret   = false;
    int64 size = vfsSeek(self->file, 0, FS_End);
    if (size < END_SIZE)
        return false;

    // the end record is the last thing in the file, except for a comment
    int64 tailsize = min(size, END_SIZE + 0xffff);
    uint8* tail    = xaAlloc((size_t)tailsize);
    int64 pos      = -1;
    if (readAt(self->file, size - tailsize, tail, (size_t)tailsize)) {
        for (pos = tailsize - END_SIZE; pos >= 0; pos--) {
            if (memcmp(tail + pos, "PK\5\6", 4) == 0)
                break;
        }
    }
    if (pos >= 0)
        memcpy(end, tail + pos, END_SIZE);
    xaFree(tail);
    if (pos < 0)
        return false;

    uint32 dirsize = get32(end + 12), diroff = get32(end + 16);
    if ((int64)diroff + dirsize > size)
        return false;

    uint8* dir = xaAlloc((size_t)dirsize + 1);
    ret        = readAt(self->file, diroff, dir, dirsize) &&
        readDirectory(self, dir, dirsize, get16(end + 10));
    xaFree(dir);
    return ret;
}

_objinit_guaranteed bool ZipFile_init(_In_ ZipFile* self)
{
    // Autogen begins -----
    saInit(&self->entries, object, 1);
    return true;
    // Autogen ends -------
}

_objfactory_check ZipFile* ZipFile_open(VFS* vfs, _In_opt_ strref path, _Inout_ string* err)
{
    ZipFile* self;
    self = objInstCreate(ZipFile);

    self->file = vfsOpen(vfs, path, FS_Read);

    objInstInit(self);

    if (!self->file) {
        strDup(err, _S"the file can't be opened");
        objRelease(&self);
    } else if (!load(self)) {
        strDup(err, _S"it isn't a zip file, or is damaged");
        objRelease(&self);
    }
    return self;
}

static bool inflateAll(uint8* out, uint32 size, const uint8* in, uint32 csize)
{
    z_stream zs = { .next_in = (Bytef*)in, .avail_in = csize, .next_out = out, .avail_out = size };
    if (inflateInit2(&zs, -MAX_WBITS) != Z_OK)
        return false;
    int res = inflate(&zs, Z_FINISH);
    inflateEnd(&zs);
    return res == Z_STREAM_END && zs.total_out == size;
}

bool ZipFile_read(_In_ ZipFile* self, ZipEntry* ent, _Inout_ Buffer* out, _Inout_ string* err)
{
    uint8 local[LOCAL_SIZE];
    bool ret = false;

    bufDestroy(out);
    if (ent->encrypted || (ent->method != 0 && ent->method != Z_DEFLATED) ||
        ent->size > MAX_ENTRY || ent->csize > MAX_ENTRY) {
        strConcat(err, ent->name, _S": it can't be unpacked");
        return false;
    }

    // the local header has lengths of its own, but the sizes in it may be missing
    if (readAt(self->file, ent->off, local, LOCAL_SIZE) && memcmp(local, "PK\3\4", 4) == 0) {
        uint8* data = bufReserve(out, (size_t)ent->size + 1);
        int64 off   = (int64)ent->off + LOCAL_SIZE + get16(local + 26) + get16(local + 28);
        if (ent->method == 0) {
            ret = ent->csize == ent->size && readAt(self->file, off, data, ent->size);
        } else {
            uint8* cdata = xaAlloc((size_t)ent->csize + 1);
            ret          = readAt(self->file, off, cdata, ent->csize) &&
                inflateAll(data, ent->size, cdata, ent->csize);
            xaFree(cdata);
        }
        ret = ret && crc32(0, data, ent->size) == ent->crc;
        if (ret)
            (*out)->len = ent->size;
    }

    if (!ret) {
        bufDestroy(out);
        strConcat(err, ent->name, _S": it is damaged");
    }
    return ret;
}

void ZipFile_destroy(_In_ ZipFile* self)
{
    if (self->file)
        fileClose(&self->file);
    // Autogen begins -----
    saDestroy(&self->entries);
    // Autogen ends -------
}
void ZipEntry_destroy(_In_ ZipEntry* self)
{
    // Autogen begins -----
    strDestroy(&self->name);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "mod/zipfile.auto.inc"
// clang-format on
// Autogen ends -------
