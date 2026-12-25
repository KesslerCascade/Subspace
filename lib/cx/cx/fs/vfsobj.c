// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "fs/vfsobj.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "vfs_private.h"
#include "fswatch_private.h"

_objfactory_guaranteed VFS* VFS_create(uint32 flags)
{
    VFS* ret;
    ret               = objInstCreate(VFS);
    ret->flags        = flags;
    ret->dcache.maxdirs = VFS_CACHE_MAXDIRS;
    ret->dcache.ttl     = VFS_CACHE_TTL;
    ret->dcache.listage = VFS_LISTING_AGE;
    objInstInit(ret);
    return ret;
}

_objinit_guaranteed bool VFS_init(_In_ VFS* self)
{
    self->root = _vfsDirCreate(self, NULL);
    strDup(&self->curdir, fsPathSepStr);
    htInit(&self->namespaces, string, VFSDir, 4, HT_CaseInsensitive);
    // Autogen begins -----
    rwlockInit(&self->vfslock);
    rwlockInit(&self->vfsdlock);
    return true;
    // Autogen ends -------
}

void VFS_destroy(_In_ VFS* self)
{
    stDestroy(VFSDir, &stgeneric(ptr, self->root), 0);
    // Autogen begins -----
    htDestroy(&self->namespaces);
    strDestroy(&self->curdir);
    rwlockDestroy(&self->vfslock);
    rwlockDestroy(&self->vfsdlock);
    cchainDestroy(&self->onmountchange);
    // Autogen ends -------
}

_objfactory_guaranteed VFSMount* VFSMount_create(ObjInst* provider, uint32 flags, _In_opt_ strref path)
{
    VFSMount* ret;
    ret = objInstCreate(VFSMount);

    ret->provider = objAcquire(provider);
    ret->flags    = flags;
    strDup(&ret->path, path);

    objInstInit(ret);
    return ret;
}

void VFSMount_destroy(_In_ VFSMount* self)
{
    // Never fsWatchCancel: the last reference can go while a VFS lock is held, and waiting for
    // a callback that wants that lock would deadlock. The callback copes with outliving us.
    if (self->cachewatch)
        _fsWatchStop(self->cachewatch);

    // Autogen begins -----
    objRelease(&self->provider);
    strDestroy(&self->path);
    objRelease(&self->cachewatch);
    // Autogen ends -------
}

_objfactory_check VFS* VFS_createFromFS()
{
    VFS* ret = VFS_create(_vfsIsPlatformCaseSensitive() ? VFS_CaseSensitive : 0);

    if (!vfsMountPlatformFS(ret)) {
        objRelease(&ret);
        return NULL;
    }

    return ret;
}

// Autogen begins -----
// clang-format off
#include "fs/vfsobj.auto.inc"
// clang-format on
// Autogen ends -------
