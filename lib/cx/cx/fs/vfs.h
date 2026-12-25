/// @file vfs.h
/// @brief Virtual Filesystem (VFS)

/// @defgroup fs_vfs Virtual Filesystem
/// @ingroup fs
/// @{
///
/// The VFS provides a unified, layered filesystem abstraction that can combine
/// multiple data sources into a single namespace. This enables powerful features:
///
///   - Mount real OS filesystems at any path
///   - Stack multiple read-only layers with a writable overlay (Copy-On-Write)
///   - Create virtual filesystems backed by archives, memory, network, etc.
///   - Provide sandboxed filesystem access to untrusted code
///
/// VFS Architecture:
///   A VFS is built from one or more "providers" mounted at specific paths.
///   When a file is accessed, the VFS searches mounted providers in order:
///     1. Most recently mounted provider is checked first
///     2. If not found (or read-only), check the next layer
///     3. For writes, COW semantics can copy from lower layers
///
/// Common Use Cases:
///   - Game asset system: Mount game files with mod overlay
///   - Application data: OS filesystem with bundled default files as fallback
///   - Testing: Mock filesystem without touching real disk
///
/// @section fs_vfs_caching Caching
///
/// The VFS remembers the directories it has been asked about and which layer each file came
/// from, so a repeated lookup does not have to try every layer again.
///
/// Some layers can also have whole directory listings remembered: every name in the directory,
/// with its type, size and times. A lookup or search in a directory that every layer has a
/// listing for is answered from memory, including a lookup of a file that is not there. A
/// layer's listings are remembered when:
///   - it was mounted with VFS_Immutable, or its provider reports that flag, because its
///     contents never change
///   - it was mounted with VFS_CacheListings, or the VFS was created with it, and its provider
///     can be watched for changes. The VFS watches it to keep the listings current.
///
/// A VFS_CacheListings layer whose watch cannot be started keeps its listings for a short time
/// instead (see vfsSetListingAge()). So does a directory on disk on Linux and FreeBSD, which is
/// never watched for this: there a watch takes one entry per directory in a limited OS table.
///
/// VFS_NoCache turns both kinds of caching off.
///
/// Changes made through the VFS are seen at once. A change made some other way to a
/// VFS_CacheListings layer, such as directly on disk, is seen once the watch reports it, which
/// usually takes a few milliseconds, or once the listing is older than the listing age on a
/// layer that is not watched. Until then the VFS may still show the old state. Call
/// vfsInvalidate() to have it seen right away.
///
/// Listings take memory for every entry in every listed directory. vfsSetCacheLimits() bounds
/// how much is kept by dropping directories that have not been used recently.
///
/// Example:
/// @code
///   VFS *vfs = vfsCreate(0);
///   vfsMountFS(vfs, _SL("/data"), _SL("c:/gamedata"), VFS_ReadOnly | VFS_CacheListings);
///   // the first lookup in a directory lists it; later ones in it need no disk access
///   bool has = vfsExist(vfs, _SL("/data/textures/foo.png"));
/// @endcode
///
/// See vfsobj.h for vfsCreate().
/// See vfsprovider.h for implementing custom providers.

#pragma once

#include <cx/fs/file.h>
#include <cx/fs/fs.h>
#include <cx/fs/fswatch.h>
#include <cx/time/time.h>
#include <cx/fs/vfsfile.h>
#include <cx/fs/vfsobj.h>
#include <cx/fs/vfsprovider.h>

/// Opaque structure representing a virtual filesystem instance.
/// Create with vfsCreate() and destroy with vfsDestroy().
typedef struct VFS VFS;

CX_C_BEGIN

/// Destroys a VFS and releases all resources
///
/// Unmounts all providers, releases all references, and frees the VFS.
/// All open VFSFile handles must be closed before destroying the VFS.
/// Sets *pvfs to NULL after destruction. Safe to call with NULL.
///
/// To release an acquired VFS object handle without destroying it, use
/// objRelease(&vfs) instead.
///
/// @param pvfs Pointer to VFS handle to destroy
_At_(*pvfs, _Pre_maybenull_ _Post_null_) void vfsDestroy(VFS** pvfs);

/// Unmounts all providers at a specific path
///
/// Removes all mounted providers from the specified mount point, and from every mount point
/// below it -- unmounting "/a" also unmounts "/a/b". Any files or directories provided by
/// those providers become inaccessible.
///
/// @param vfs VFS instance
/// @param path Mount path to unmount (must be absolute)
/// @return true if successfully unmounted, false on error
bool vfsUnmount(_Inout_ VFS* vfs, _In_opt_ strref path);

bool _vfsMountProvider(_Inout_ VFS* vfs, _Inout_ ObjInst* provider, _In_opt_ strref path,
                       flags_t flags);

/// bool vfsMountProvider(VFS *vfs, provider, strref path, [flags_t flags]);
///
/// Mounts a custom VFS provider at the specified path
///
/// Attaches a VFS provider (implementing the VFSProvider interface) to the
/// VFS at the given mount point. The provider handles all file operations
/// for paths under this mount point.
///
/// Providers are searched in reverse mount order (most recent first).
/// Multiple providers can be mounted at the same path to create layers.
///
/// @param vfs VFS instance
/// @param provider Provider instance (must implement VFSProvider interface)
/// @param path Absolute path where provider should be mounted
/// @param ... (flags) Optional combination of VFS mount flags
/// @return true if successfully mounted, false on error
///
/// @see VFS_NewFiles, VFS_AlwaysCOW, VFS_Opaque flags
#define vfsMountProvider(vfs, provider, path, ...) \
    _vfsMountProvider(vfs, objInstBase(provider), path, opt_flags(__VA_ARGS__))

bool _vfsMountFS(_Inout_ VFS* vfs, _In_opt_ strref path, _In_opt_ strref fsroot, flags_t flags);

/// bool vfsMountFS(VFS *vfs, strref path, strref fsroot, [flags_t flags]);
///
/// Mounts the OS filesystem into the VFS
///
/// Provides access to the real filesystem through the VFS. The fsroot
/// directory on the OS filesystem is mounted at the specified path in
/// the VFS namespace.
///
/// @param vfs VFS instance
/// @param path VFS path where filesystem should be mounted (e.g., "/")
/// @param fsroot OS filesystem path to mount (e.g., "c:/data")
/// @param ... (flags) Optional combination of VFS mount flags
/// @return true if successfully mounted, false on error
///
/// Example:
/// @code
///   VFS *vfs = vfsCreate(0);
///   vfsMountFS(vfs, _SL("/"), _SL("c:/gamedata"), VFS_ReadOnly);
///   // Now VFS path "/textures/foo.png" maps to "c:/gamedata/textures/foo.png"
/// @endcode
#define vfsMountFS(vfs, path, fsroot, ...) _vfsMountFS(vfs, path, fsroot, opt_flags(__VA_ARGS__))

/// Mounts the OS filesystem into a VFS
///
/// Sets up the same mounts vfsCreateFromFS() does, on a VFS you created yourself, and sets
/// the VFS current directory to the process's current directory:
///   - Windows: each drive letter (c:, d:, etc.) as a namespace, the current drive at "/",
///     and network shares as "unc:/server/share". A drive that appears later is mounted the
///     first time a path on it is used.
///   - Unix: the root filesystem at "/"
///
/// Use this instead of vfsCreateFromFS() when the VFS needs flags of its own, such as a
/// case-insensitive view of a case-sensitive filesystem. These mounts never cache directory
/// listings, even on a VFS created with VFS_CacheListings; mount the directories that should
/// have them with vfsMountFS().
///
/// @param vfs VFS instance
/// @return true if every mount succeeded
///
/// Example:
/// @code
///   VFS *vfs = vfsCreate(0);   // case-insensitive, even on Unix
///   vfsMountPlatformFS(vfs);
/// @endcode
bool vfsMountPlatformFS(_Inout_ VFS* vfs);

bool _vfsMountVFS(_Inout_ VFS* vfs, _In_opt_ strref path, _Inout_ VFS* vfs2,
                  _In_opt_ strref vfs2root, flags_t flags);

/// bool vfsMountVFS(VFS *vfs, strref path, VFS *vfs2, strref vfs2root, [flags_t flags]);
///
/// Mounts one VFS inside another (loopback mode)
///
/// Allows a VFS to be mounted as a provider within another VFS. This enables
/// creating complex filesystem hierarchies and reusing VFS configurations.
///
/// @param vfs VFS to mount into
/// @param path Mount point in vfs
/// @param vfs2 VFS to mount (source)
/// @param vfs2root Root path within vfs2 to expose
/// @param ... (flags) Optional combination of VFS mount flags
/// @return true if successfully mounted, false on error
///
/// Example:
/// @code
///   VFS *main = vfsCreate(0);
///   VFS *sub = vfsCreate(0);
///   vfsMountFS(sub, _SL("/"), _SL("c:/assets"));
///   vfsMountVFS(main, _SL("/game"), sub, _SL("/"));
///   // main VFS path "/game/x" now maps to sub VFS path "/x"
/// @endcode
#define vfsMountVFS(vfs, path, vfs2, vfs2root, ...) \
    _vfsMountVFS(vfs, path, vfs2, vfs2root, opt_flags(__VA_ARGS__))

/// Gets the current directory within the VFS
///
/// Each VFS maintains its own current directory for resolving relative paths.
/// This is independent of the OS's current directory.
///
/// @param vfs VFS instance
/// @param out Receives the current directory path
void vfsCurDir(_Inout_ VFS* vfs, _Inout_ string* out);

/// Sets the current directory within the VFS
///
/// Changes the VFS's current directory. Relative paths in subsequent
/// operations will be resolved against this directory.
///
/// @param vfs VFS instance
/// @param cur New current directory (can be relative or absolute)
/// @return true if successful, false if directory doesn't exist
bool vfsSetCurDir(_Inout_ VFS* vfs, _In_opt_ strref cur);

/// Default number of cached directory nodes above which eviction may run
#define VFS_CACHE_MAXDIRS 4096
/// Default time an unused cached directory survives, in microseconds
#define VFS_CACHE_TTL     timeS(300)

/// Sets how large the directory cache may grow before unused entries are dropped
///
/// The VFS remembers every directory it has been asked about, including ones no provider
/// has, so that repeated lookups do not go back to the providers. Nothing is dropped until
/// the number of remembered directories passes maxdirs; past that, directories that no
/// lookup has touched for ttl are discarded, along with the files remembered inside them.
///
/// Dropping a cached directory never loses data -- the next lookup asks the providers again.
///
/// @param vfs VFS instance
/// @param maxdirs Directory count above which eviction may run (0 for the default)
/// @param ttl How long an untouched directory survives, in microseconds (0 for the default)
///
/// Example:
/// @code
///   // a long-lived VFS serving paths from untrusted callers
///   vfsSetCacheLimits(vfs, 1024, timeS(60));
/// @endcode
void vfsSetCacheLimits(_Inout_ VFS* vfs, uint32 maxdirs, int64 ttl);

/// Default time a listing from a layer that is not watched is used, in microseconds
#define VFS_LISTING_AGE timeS(1)

/// Sets how long a directory listing from a layer that is not watched is used
///
/// Past this age the directory is listed again the next time it is needed, so a change made
/// outside the VFS shows up within that time.
///
/// @param vfs VFS instance
/// @param age How long a listing is used, in microseconds (0 for the default)
///
/// Example:
/// @code
///   // files that other programs change often
///   vfsSetListingAge(vfs, timeMS(100));
/// @endcode
void vfsSetListingAge(_Inout_ VFS* vfs, int64 age);

/// Drops cached directories that have not been used recently
///
/// Runs the same pass the VFS runs on its own once the cache grows past the limit set with
/// vfsSetCacheLimits(), regardless of the current size. Call this to release memory at a
/// moment of your choosing.
///
/// @param vfs VFS instance
void vfsPruneCache(_Inout_ VFS* vfs);

/// Converts a relative path to absolute within the VFS
///
/// Resolves a path against the VFS's current directory to produce an
/// absolute path. If the path is already absolute, it is normalized.
///
/// @param vfs VFS instance
/// @param out Receives the absolute path
/// @param path Path to convert (relative or absolute)
void vfsAbsolutePath(_Inout_ VFS* vfs, _Inout_ string* out, _In_opt_ strref path);

#define _vfsStatAnno _Success_(return != FS_Nonexistent)

/// Gets information about a filesystem object in the VFS
///
/// Queries the VFS for information about a path. Searches mounted providers
/// to find the object and retrieve its metadata.
///
/// @param vfs VFS instance
/// @param path Path to query (can be relative or absolute)
/// @param stat Optional pointer to receive detailed metadata
/// @return FS_Nonexistent if not found, FS_Directory or FS_File otherwise
_vfsStatAnno FSPathStat vfsStat(_Inout_ VFS* vfs, _In_opt_ strref path, _Out_opt_ FSStat* stat);

/// Checks if a path exists in the VFS
///
/// @param vfs VFS instance
/// @param path Path to check
/// @return true if path exists (as any type), false otherwise
_meta_inline bool vfsExist(_Inout_ VFS* vfs, _In_opt_ strref path)
{
    return vfsStat(vfs, path, NULL) != FS_Nonexistent;
}

/// Checks if a path exists and is a directory
///
/// @param vfs VFS instance
/// @param path Path to check
/// @return true if path exists and is a directory, false otherwise
_meta_inline bool vfsIsDir(_Inout_ VFS* vfs, _In_opt_ strref path)
{
    return vfsStat(vfs, path, NULL) == FS_Directory;
}

/// Checks if a path exists and is a file
///
/// @param vfs VFS instance
/// @param path Path to check
/// @return true if path exists and is a regular file, false otherwise
_meta_inline bool vfsIsFile(_Inout_ VFS* vfs, _In_opt_ strref path)
{
    return vfsStat(vfs, path, NULL) == FS_File;
}

/// Sets modification and access times on a VFS object
///
/// Updates timestamps through the VFS layer. The path must be in a
/// writable provider.
///
/// @param vfs VFS instance
/// @param path Path to modify
/// @param modified New modification time (CX time format)
/// @param accessed New access time (CX time format)
/// @return true if successful, false on error
bool vfsSetTimes(_Inout_ VFS* vfs, _In_opt_ strref path, int64 modified, int64 accessed);

/// Creates a directory in the VFS
///
/// Creates a single directory. Parent must exist. Uses the writable provider
/// configured with VFS_NewFiles, or the first writable provider found.
///
/// @param vfs VFS instance
/// @param path Directory path to create
/// @return true if created or already exists, false on error
bool vfsCreateDir(_Inout_ VFS* vfs, _In_opt_ strref path);

/// Creates a directory and all parent directories
///
/// Recursively creates all missing directories in the path.
/// Similar to 'mkdir -p'.
///
/// @param vfs VFS instance
/// @param path Full directory path to create
/// @return true if all directories created or exist, false on error
bool vfsCreateAll(_Inout_ VFS* vfs, _In_opt_ strref path);

/// Removes an empty directory from the VFS
///
/// Deletes a directory that contains no files or subdirectories.
///
/// @param vfs VFS instance
/// @param path Directory to remove
/// @return true if successful, false on error (not empty, doesn't exist, etc.)
bool vfsRemoveDir(_Inout_ VFS* vfs, _In_opt_ strref path);

/// Deletes a file from the VFS
///
/// Removes a file through the VFS layer. The file must be in a writable
/// provider.
///
/// @param vfs VFS instance
/// @param path File to delete
/// @return true if successful, false on error
bool vfsDelete(_Inout_ VFS* vfs, _In_opt_ strref path);

/// Copies a file within the VFS
///
/// Copies data from one VFS path to another. Source and destination can
/// be in different providers. This is implemented as read + write.
///
/// @param vfs VFS instance
/// @param from Source file path
/// @param to Destination file path (will be created or overwritten)
/// @return true if successful, false on error
bool vfsCopy(_Inout_ VFS* vfs, _In_opt_ strref from, _In_opt_ strref to);

/// Renames or moves a file within the VFS
///
/// Moves a file from one path to another. If source and destination are
/// in the same provider, this may be a fast rename. Otherwise, it falls
/// back to copy + delete.
///
/// @param vfs VFS instance
/// @param from Current file path
/// @param to New file path
/// @return true if successful, false on error
bool vfsRename(_Inout_ VFS* vfs, _In_opt_ strref from, _In_opt_ strref to);

/// Forgets what the VFS has cached about a path
///
/// Changes made through the VFS, and changes the watch on a VFS_CacheListings mount reports,
/// keep the cache current on their own. Call this after changing a provider's files some other
/// way, or when a change must be seen before its watch event arrives.
///
/// @param vfs VFS instance
/// @param path File or directory that changed
/// @param recursive Also forget everything below path
///
/// Example:
/// @code
///   fsDelete(_SL("c:/data/old.txt"));   // behind the VFS's back
///   vfsInvalidate(vfs, _SL("/data/old.txt"), false);
/// @endcode
void vfsInvalidate(_Inout_ VFS* vfs, _In_opt_ strref path, bool recursive);

/// Retrieves the real OS filesystem path (VFSFS provider only)
///
/// If the specified VFS path is backed by a VFSFS provider (OS filesystem),
/// this returns the actual underlying OS path. This is useful for passing
/// paths to external tools or system APIs that don't understand VFS.
///
/// This only works for paths backed by VFSFS. Returns false for other
/// provider types (memory, archive, etc.).
///
/// @param out Receives the OS filesystem path
/// @param vfs VFS instance
/// @param path VFS path to resolve
/// @return true if path is backed by VFSFS and OS path retrieved, false if path uses a different
/// provider type
bool vfsGetFSPath(_Inout_ string* out, _Inout_ VFS* vfs, _In_opt_ strref path);

/// Looks up a path and where it is on disk, in one lookup
///
/// Returns what vfsStat() would, and fills in the OS filesystem path that vfsGetFSPath() would
/// return. Use it instead of calling both.
///
/// @param fspath Receives the OS filesystem path; cleared if the path does not exist or is not
/// backed by the OS filesystem (for example, a file inside an archive)
/// @param vfs VFS instance
/// @param path Path to look up (can be relative or absolute)
/// @param stat Optional pointer to receive detailed metadata
/// @return FS_Nonexistent if not found, FS_Directory or FS_File otherwise
///
/// Example:
/// @code
///   string disk = 0;
///   if (vfsLocate(&disk, vfs, _SL("/data/tex/a.dds"), NULL) == FS_File) {
///       if (!strEmpty(disk))
///           loadLooseFile(disk);   // on disk
///       else
///           loadFromVFS(vfs, _SL("/data/tex/a.dds"));   // inside an archive
///   }
///   strDestroy(&disk);
/// @endcode
_vfsStatAnno FSPathStat vfsLocate(_Inout_ string* fspath, _Inout_ VFS* vfs, _In_opt_ strref path,
                                  _Out_opt_ FSStat* stat);

typedef struct FSSearchIter FSSearchIter;

/// Begins directory iteration through the VFS
///
/// Searches the specified directory in the VFS, merging results from all
/// mounted providers. Files in higher-priority (more recent) mounts shadow
/// files with the same name in lower layers.
///
/// Use vfsSearchNext() in a loop to retrieve entries. Always call
/// vfsSearchFinish() when done, even if breaking early.
///
/// @param iter Iterator structure to initialize
/// @param vfs VFS instance
/// @param path Directory to search
/// @param pattern Optional wildcard pattern (NULL for all entries)
/// @param typefilter FS_File, FS_Directory, or 0 for both
/// @param stat If true, populate stat field for each entry (slower)
/// @return true if the directory exists, false otherwise. A directory with nothing in it, or
/// nothing matching the filters, returns true with no entries.
bool vfsSearchInit(_Out_ FSSearchIter* iter, _Inout_ VFS* vfs, _In_opt_ strref path,
                   _In_opt_ strref pattern, int typefilter, bool stat);

/// Advances to the next directory entry in VFS search
///
/// @param iter Active search iterator
/// @return true if another entry found, false if no more entries
bool vfsSearchNext(_Inout_ FSSearchIter* iter);

/// Completes VFS directory search and releases resources
///
/// Must be called after vfsSearchInit() to clean up. Safe to call
/// multiple times.
///
/// @param iter Search iterator to finish
void vfsSearchFinish(_Inout_ FSSearchIter* iter);

/// Checks if a VFS search iterator is valid
///
/// @param iter Search iterator to check
/// @return true if iterator has a valid current entry, false otherwise
_meta_inline bool vfsSearchValid(_In_ FSSearchIter* iter)
{
    return iter->_search;
}

/// Opens a file through the VFS
///
/// Opens a file for I/O using the VFS layer. File operations are routed
/// through the appropriate mounted provider. For writes, the VFS may
/// implement Copy-On-Write if configured with VFS_AlwaysCOW.
///
/// @param vfs VFS instance
/// @param path File path to open (can be relative or absolute)
/// @param flags Combination of FS_Read, FS_Write, FS_Create, etc.
/// @return VFSFile handle on success, NULL on failure
///
/// @see FSOpenFlags in file.h
_Ret_opt_valid_ VFSFile* vfsOpen(_Inout_ VFS* vfs, _In_opt_ strref path, flags_t flags);

/// Reads data from a VFS file
///
/// Reads up to sz bytes from the current position. See fsRead() for
/// detailed semantics.
///
/// @param file Open VFS file handle
/// @param buf Buffer to receive data
/// @param sz Maximum bytes to read
/// @param bytesread Receives actual bytes read
/// @return true on success (even if 0 bytes at EOF), false on I/O error
_meta_inline bool vfsRead(_Inout_ VFSFile* file, _Out_writes_bytes_to_(sz, *bytesread) void* buf,
                          size_t sz, _Out_ _Deref_out_range_(0, sz) size_t* bytesread)
{
    if (!file) {
        *bytesread = 0;
        return false;
    }
    return fileRead(file, buf, sz, bytesread);
}

/// Writes data to a VFS file
///
/// Writes sz bytes to the file. May trigger Copy-On-Write if the file
/// is from a read-only layer and COW is configured.
///
/// @param file Open VFS file handle
/// @param buf Data to write
/// @param sz Number of bytes to write
/// @param byteswritten Optional pointer to receive bytes written
/// @return true on success, false on I/O error
_meta_inline bool vfsWrite(_Inout_ VFSFile* file, _In_reads_bytes_(sz) const void* buf, size_t sz,
                           _Out_opt_ _Deref_out_range_(0, sz) size_t* byteswritten)
{
    if (!file) {
        if (byteswritten)
            *byteswritten = 0;
        return false;
    }
    return fileWrite(file, buf, sz, byteswritten);
}

/// Writes a string to a VFS file
///
/// Convenience function to write string contents to a file. The string
/// is written as-is (no line endings added).
///
/// @param file Open VFS file handle
/// @param str String to write
/// @param byteswritten Optional pointer to receive bytes written
/// @return true on success, false on I/O error
_meta_inline bool vfsWriteString(_Inout_ VFSFile* file, _In_opt_ strref str,
                                 _Out_opt_ size_t* byteswritten)
{
    if (!file) {
        if (byteswritten)
            *byteswritten = 0;
        return false;
    }
    return fileWriteString(file, str, byteswritten);
}

/// Gets current position in a VFS file
///
/// @param file Open VFS file handle
/// @return Current byte offset from start of file, -1 on error
_meta_inline int64 vfsTell(_Inout_ VFSFile* file)
{
    if (!file)
        return -1;
    return fileTell(file);
}

/// Changes position in a VFS file
///
/// Seeks to a new position for subsequent I/O. See fsSeek() for details.
///
/// @param file Open VFS file handle
/// @param off Offset in bytes
/// @param seektype FS_Set, FS_Cur, or FS_End
/// @return New file position, -1 on error
_meta_inline int64 vfsSeek(_Inout_ VFSFile* file, int64 off, FSSeekType seektype)
{
    if (!file)
        return -1;
    return fileSeek(file, off, seektype);
}

/// Flushes buffered writes to storage
///
/// Forces pending writes through the VFS layer to the underlying provider.
///
/// @param file Open VFS file handle
/// @return true if successful, false on error
_meta_inline bool vfsFlush(_Inout_ VFSFile* file)
{
    if (!file)
        return false;
    return fileFlush(file);
}

/// Creates a watch on a VFS
///
/// Works like fsWatchCreate(), but the paths given to fsWatchAdd() and reported to the callback
/// are VFS paths. A path is watched through every mounted provider that can see it and supports
/// watching; see @ref fs_watch_vfs.
///
/// @param vfs VFS to watch
/// @param cls Closure called for every change, made with closureCreateAs(FSWatchCB, ...)
/// @return The new watch; release it with objRelease()
///
/// Example:
/// @code
///   FSWatch* w = vfsWatchCreate(vfs, closureCreateAs(FSWatchCB, onChange, stvNone));
///   fsWatchAdd(w, _SL("/assets"), FSW_Subtree);
/// @endcode
_Ret_valid_ FSWatch* vfsWatchCreate(_In_ VFS* vfs, _In_ closure cls);

/// VFS configuration and mount flags
///
/// These flags control VFS behavior and provider mounting options.
enum VFSFlags {
    // Flags valid for both VFS creation and provider mounting:

    VFS_ReadOnly = 0x00000001,   ///< Disallow write operations on this VFS/layer. Read-only
                                 ///< providers can serve as base layers with writable overlays on
                                 ///< top

    VFS_CaseSensitive = 0x00000002,   ///< Case-sensitive path matching. Efficiency of this flag (as
                                      ///< well as of the default case-insensitive mode) may vary
                                      ///< depending on if the underlying operating system provider
                                      ///< is natively case sensitive or not.

    VFS_NoCache = 0x00000004,   ///< Disable the VFS file cache and directory listings. Saves
                                ///< memory and always asks the providers, at the cost of slower
                                ///< repeated access. The directory tree itself is still
                                ///< remembered; use vfsSetCacheLimits() to bound that.

    VFS_CacheListings = 0x00000080,   ///< Remember whole directory listings from the provider,
                                      ///< watching it for changes to keep them current. Lookups
                                      ///< and searches are then answered from memory. A provider
                                      ///< that cannot be watched is left uncached. See
                                      ///< @ref fs_vfs_caching.

    // Flags valid only for provider mounting:

    VFS_NewFiles = 0x00000008,   ///< Direct new file creation to this layer. When multiple writable
                                 ///< layers exist, this determines where new files are created

    VFS_AlwaysCOW = 0x00000010,   ///< Force Copy-On-Write for all writes. Writing to files from
                                  ///< lower layers creates a copy in this layer, even if lower
                                  ///< layer is writable. Useful for mod overlays.

    VFS_Opaque = 0x00000020,      ///< Hide all lower layers completely. Files in lower layers are
                                  ///< invisible even if not shadowed by this layer

    VFS_Immutable = 0x00000040,   ///< The layer's contents never change, so its directory
                                  ///< listings are always cached, with no watch. A provider can
                                  ///< also return this from its flags() method.
};

/// @}

CX_C_END
