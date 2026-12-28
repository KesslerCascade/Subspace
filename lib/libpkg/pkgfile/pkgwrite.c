#include "pkgfile/pkgwrite.h"
#include <cx/container.h>
#include <cx/string.h>

static const uint8 pkg_magic[4] = { 'P', 'K', 'G', '\012' };

static uint32 pkgHash(strref path)
{
    uint32 hash = 0;
    foreach (string, si, path) {
        for (uint32 i = 0; i < si.len; i++) {
            uint32 c = si.bytes[i];
            if (c >= 'A' && c <= 'Z')
                c += 0x20;
            hash = hash << 27 | hash >> 5;
            hash ^= c;
        }
    }
    return hash;
}

// PkgFile doesn't need an order, but FTL looks for files with a binary search
static int entCmp(const void* p1, const void* p2)
{
    PkgDirEnt* ent1 = *(PkgDirEnt* const*)p1;
    PkgDirEnt* ent2 = *(PkgDirEnt* const*)p2;
    uint32 hash1    = pkgHash(ent1->name);
    uint32 hash2    = pkgHash(ent2->name);

    if (hash1 != hash2)
        return hash1 < hash2 ? -1 : 1;
    return strCmpi(ent1->name, ent2->name);
}

static bool writeAll(VFSFile* out, const void* data, size_t sz)
{
    size_t didwrite = 0;
    return sz == 0 || (vfsWrite(out, data, sz, &didwrite) && didwrite == sz);
}

static bool writeEnts(VFSFile* out, sa_PkgDirEnt* ents, pkgWriteFunc write, void* ctx)
{
    uint32 nent   = saSize(*ents);
    uint64 namesz = 0;

    for (uint32 i = 0; i < nent; i++) namesz += strLen(ents->a[i]->name) + 1;
    if (namesz > 0xffffff)   // positions of names have 24 bits
        return false;

    PkgHeaderDisk hdr = { .hdrsz  = BSWAPU16(sizeof(PkgHeaderDisk)),
                          .entsz  = BSWAPU16(sizeof(PkgDirEntDisk)),
                          .nent   = BSWAPU32(nent),
                          .namesz = BSWAPU32((uint32)namesz) };
    memcpy(hdr.magic, pkg_magic, sizeof(pkg_magic));
    if (!writeAll(out, &hdr, sizeof(hdr)))
        return false;

    uint32 nameidx = 0;
    uint64 pos     = sizeof(hdr) + (uint64)sizeof(PkgDirEntDisk) * nent + namesz;
    for (uint32 i = 0; i < nent; i++) {
        PkgDirEnt* ent = ents->a[i];
        if (pos + ent->size > INT32_MAX)
            return false;

        ent->off         = (uint32)pos;
        ent->csize       = ent->size;
        uint32 hash      = pkgHash(ent->name);
        PkgDirEntDisk dd = { .hash          = BSWAPU32(hash),
                             .nameidx_flags = BSWAPU32(nameidx),
                             .off           = BSWAPU32(ent->off),
                             .csz           = BSWAPU32(ent->csize),
                             .sz            = BSWAPU32(ent->size) };
        if (!writeAll(out, &dd, sizeof(dd)))
            return false;

        nameidx += strLen(ent->name) + 1;
        pos += ent->size;
    }

    for (uint32 i = 0; i < nent; i++) {
        if (!writeAll(out, strC(ents->a[i]->name), strLen(ents->a[i]->name) + 1))
            return false;
    }

    for (uint32 i = 0; i < nent; i++) {
        PkgDirEnt* ent = ents->a[i];
        if (!write(out, ent, ctx) || vfsTell(out) != (int64)ent->off + ent->size)
            return false;
    }
    return true;
}

bool pkgWrite(VFS* vfs, strref filename, sa_PkgDirEnt* ents, pkgWriteFunc write, void* ctx)
{
    VFSFile* out = vfsOpen(vfs, filename, FS_Overwrite);
    if (!out)
        return false;

    if (saSize(*ents) > 1)
        qsort(ents->a, saSize(*ents), sizeof(ents->a[0]), entCmp);

    bool ret = writeEnts(out, ents, write, ctx);
    ret &= fileClose(&out);
    return ret;
}
