#include <cx/container.h>
#include <cx/fs.h>
#include <cx/string.h>
#include <cx/sys.h>
#include <stdio.h>
#include "pkgfile/pkgwrite.h"

DEFINE_ENTRY_POINT

#define BLOCKSZ 65536

// Paths in the package that are left out of it
static bool isLeftOut(strref path)
{
    for (int32 i = 2; i < saSize(cmdArgs); i++) {
        if (strEqi(cmdArgs.a[i], path))
            return true;
    }
    return false;
}

static void recurseFS(VFS* vfs, sa_PkgDirEnt* out, strref path, strref destpath)
{
    FSSearchIter iter;
    vfsSearchInit(&iter, vfs, path, NULL, 0, true);
    string subpath = 0;
    string subdest = 0;

    while (vfsSearchValid(&iter)) {
        pathJoin(&subdest, destpath, iter.name);

        if (isLeftOut(subdest)) {
            // not in the package
        } else if (iter.type == FS_File) {
            PkgDirEnt* nent = pkgdirentCreate(subdest, 0, iter.stat.size, iter.stat.size);
            saPushC(out, object, &nent);
        } else if (iter.type == FS_Directory) {
            pathJoin(&subpath, path, iter.name);

            recurseFS(vfs, out, subpath, subdest);
        }
        vfsSearchNext(&iter);
    }

    vfsSearchFinish(&iter);
    strDestroy(&subpath);
    strDestroy(&subdest);
}

typedef struct SourceDir {
    VFS* vfs;
    strref path;
} SourceDir;

static bool writeFile(VFSFile* out, PkgDirEnt* ent, void* ctx)
{
    SourceDir* src = ctx;
    string srcname = 0;
    pathJoin(&srcname, src->path, ent->name);
    VFSFile* in = vfsOpen(src->vfs, srcname, FS_Read);
    strDestroy(&srcname);
    if (!in)
        return false;

    uint8* buf     = xaAlloc(BLOCKSZ);
    uint32 left    = ent->size;
    size_t didread = 0, didwrite = 0;
    while (left > 0 && vfsRead(in, buf, min(left, BLOCKSZ), &didread) && didread > 0) {
        if (!vfsWrite(out, buf, didread, &didwrite))
            break;
        left -= (uint32)didread;
    }

    xaFree(buf);
    fileClose(&in);
    return left == 0;
}

static bool makePkg(VFS* vfs, strref filename, strref path)
{
    SourceDir src = { .vfs = vfs, .path = path };
    sa_PkgDirEnt ents;
    saInit(&ents, object, 32);
    recurseFS(vfs, &ents, path, _S"");

    bool ret = pkgWrite(vfs, filename, &ents, writeFile, &src);
    saDestroy(&ents);
    return ret;
}

int entryPoint()
{
    // very very simple program to geneate a dat (pkg) file from a subdirectory, while stripping out
    // the first path entry

    VFS* vfs = vfsCreateFromFS();
    if (saSize(cmdArgs) < 2 || vfsStat(vfs, cmdArgs.a[1], NULL) != FS_Directory) {
        puts("Usage:");
        puts("    mkdat file.dat dirname [path to leave out, such as lang/xx.json]...");
        return 1;
    }

    // a misspelled one would end up in the package unnoticed
    for (int32 i = 2; i < saSize(cmdArgs); i++) {
        string path = 0;
        pathJoin(&path, cmdArgs.a[1], cmdArgs.a[i]);
        FSPathStat stat = vfsStat(vfs, path, NULL);
        strDestroy(&path);
        if (stat != FS_File && stat != FS_Directory) {
            puts("A path to leave out doesn't exist.");
            return 1;
        }
    }

    if (!makePkg(vfs, cmdArgs.a[0], cmdArgs.a[1])) {
        puts("Failed to create the package.");
        return 1;
    }

    return 0;
}
