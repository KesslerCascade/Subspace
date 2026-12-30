#include <stdio.h>
#include <cx/fs.h>
#include <cx/obj.h>
#include <cx/serialize.h>
#include <cx/string.h>
#include <cx/time/clock.h>
#include <cx/time/time.h>

#if defined(_PLATFORM_UNIX)
#include <unistd.h>
#endif

#define TEST_FILE fstest
#define TEST_FUNCS fstest_funcs
#include "common.h"

// Checks fsStat's verdict on a path.
static void checkFsStat(int* ret, strref path, int want)
{
    int got = fsStat(path, NULL);
    if (got != want) {
        TEST_FAILV(*ret, 1, _SL("fsStat('${string}') == ${int}, wanted ${int}"),
                   stvar(strref, path), stvar(int32, got), stvar(int32, want));
    }
}

// Checks pathMatch(path, pattern, flags) against the expected result, logging all inputs and the
// actual result on mismatch.
static void checkPathMatch(int *ret, strref path, strref pattern, flags_t flags, bool want)
{
    bool got = pathMatch(path, pattern, flags);
    if (got != want)
        TEST_FAILV(*ret, 1, _SL("pathMatch('${string}', '${string}', flags=${uint})=${int} (want ${int})"),
                   stvar(strref, path), stvar(strref, pattern), stvar(uint32, flags), stvar(int32, (int32)got), stvar(int32, (int32)want));
}

static int test_fs_pathmatch()
{
    int ret = 0;
    string tpath1 = 0;
    string tpath2 = 0;
    string tpath3 = 0;
    string tpath4 = 0;

    strCopy(&tpath1, _S"/abs/path/to/dir1/file7.txt");
    strCopy(&tpath2, _S"/abs/other/some/dir2/file99.bin");
    strCopy(&tpath3, _S"rel/path/to/dir1/file7.txt");
    strCopy(&tpath4, _S"rel/other/some/dir2/file99.bin");

    // basic path matching
    checkPathMatch(&ret, tpath1, _S"/abs", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs", PATH_LeadingDir, true);

    checkPathMatch(&ret, tpath3, _S"/rel", 0, false);
    checkPathMatch(&ret, tpath3, _S"/rel", PATH_LeadingDir, false);

    checkPathMatch(&ret, tpath1, _S"abs", 0, false);
    checkPathMatch(&ret, tpath1, _S"abs", PATH_LeadingDir, false);

    checkPathMatch(&ret, tpath3, _S"rel", 0, false);
    checkPathMatch(&ret, tpath3, _S"rel", PATH_LeadingDir, true);

    // longer paths
    checkPathMatch(&ret, tpath1, _S"/abs/path/to", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs/path/to", PATH_LeadingDir, true);
    checkPathMatch(&ret, tpath1, _S"/abs/path/to/dir1", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs/path/to/dir1", PATH_LeadingDir, true);
    checkPathMatch(&ret, tpath1, _S"/abs/path/to/dir1/file*", 0, true);
    checkPathMatch(&ret, tpath1, _S"/abs/path/to/dir1/file*", PATH_LeadingDir, true);

    // wildcards
    checkPathMatch(&ret, tpath1, _S"/abs/path/to/di*/file8.txt", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs/path/to/di*/file7.txt", 0, true);
    checkPathMatch(&ret, tpath1, _S"/abs/path/p?/dir1/file7.txt", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs/path/t?/dir1/file7.txt", 0, true);
    checkPathMatch(&ret, tpath1, _S"/abs/p?h/to/dir1/file7.txt", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs/p*h/to/dir1/file7.txt", 0, true);
    checkPathMatch(&ret, tpath1, _S"/???\?/p*h/to/dir1/file7.txt", 0, false);
    checkPathMatch(&ret, tpath1, _S"/??\?/p*h/to/dir1/file7.txt", 0, true);

    // ignoring paths
    checkPathMatch(&ret, tpath1, _S"/abs/*/file7.txt", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs/*/file7.txt", PATH_IgnorePath, true);
    checkPathMatch(&ret, tpath2, _S"*ile99.bin", 0, false);
    checkPathMatch(&ret, tpath2, _S"*ile99.bin", PATH_IgnorePath, true);
    checkPathMatch(&ret, tpath3, _S"*/file7.txt", 0, false);
    checkPathMatch(&ret, tpath3, _S"*/file7.txt", PATH_IgnorePath, true);
    checkPathMatch(&ret, tpath4, _S"rel/*", 0, false);
    checkPathMatch(&ret, tpath4, _S"rel/*", PATH_IgnorePath, true);

    // case insensitive
    checkPathMatch(&ret, tpath2, _S"/abs/other/some/dir2/File99.bin", 0, false);
    checkPathMatch(&ret, tpath2, _S"/abs/other/some/dir2/File99.bin", PATH_CaseInsensitive, true);
    checkPathMatch(&ret, tpath4, _S"REL/other/some/dir2/file99.bin", 0, false);
    checkPathMatch(&ret, tpath4, _S"REL/other/some/dir2/file99.bin", PATH_CaseInsensitive, true);

    // smart mode
    checkPathMatch(&ret, tpath1, _S"/abs/path", 0, false);
    checkPathMatch(&ret, tpath1, _S"/abs/path", PATH_Smart, true);
    checkPathMatch(&ret, tpath2, _S"/abs/other/s??\?/dir2", 0, false);
    checkPathMatch(&ret, tpath2, _S"/abs/other/s??\?/dir2", PATH_Smart, true);
    checkPathMatch(&ret, tpath3, _S"/rel/path", 0, false);
    checkPathMatch(&ret, tpath3, _S"/rel/path", PATH_Smart, true);
    checkPathMatch(&ret, tpath4, _S"/*/*/*/*/file99.bin", 0, false);
    checkPathMatch(&ret, tpath4, _S"/*/*/*/*/file99.bin", PATH_Smart, true);

    checkPathMatch(&ret, tpath1, _S"file7.txt", 0, false);
    checkPathMatch(&ret, tpath1, _S"file7.txt", PATH_Smart, true);
    checkPathMatch(&ret, tpath2, _S"*.bin", 0, false);
    checkPathMatch(&ret, tpath2, _S"*.bin", PATH_Smart, true);
    checkPathMatch(&ret, tpath3, _S"????7.??t", 0, false);
    checkPathMatch(&ret, tpath3, _S"????7.??t", PATH_Smart, true);
    checkPathMatch(&ret, tpath4, _S"*99*", 0, false);
    checkPathMatch(&ret, tpath4, _S"*2*", PATH_Smart, false);
    checkPathMatch(&ret, tpath4, _S"*99*", PATH_Smart, true);

    strDestroy(&tpath1);
    strDestroy(&tpath2);
    strDestroy(&tpath3);
    strDestroy(&tpath4);
    return ret;
}

#define FSTEST_FILE_NAME "cx_fstest_file.tmp"
STR_CONST(fstestFileContents, "the quick brown fox");

// An open file is a File object whichever layer opened it, so the fs* names, the file* names and
// anything taking a File* all have to work on the same handle -- and the handle has two ways to
// die: fileClose(), which closes and releases in one go, and a bare objRelease() of the last
// reference, which has to close it on the way out.
static int test_fs_file()
{
    int ret         = 0;
    FSFile* f       = NULL;
    FSFile* f2      = NULL;
    StreamBuffer* sb = NULL;
    string readback = 0;
    uint8 buf[64];
    size_t n = 0;

    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Overwrite);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen(_SL(\"" FSTEST_FILE_NAME "\"), FS_Overwrite)"), stvNone);
        goto out;
    }

    size_t wrote = 0;
    // the fs* compatibility names forward to the file* methods
    if (!fsWriteString(f, fstestFileContents, &wrote) || wrote != strLen(fstestFileContents))
        TEST_FAILV(ret, 1, _SL("fsWriteString wrote ${uint} of ${uint} bytes"), stvar(uint32, (uint32)wrote), stvar(uint32, strLen(fstestFileContents)));

    if (fsTell(f) != (int64)strLen(fstestFileContents))
        TEST_FAILV(ret, 1, _SL("fsTell()=${int64} after writing ${uint} bytes"), stvar(int64, fsTell(f)), stvar(uint32, strLen(fstestFileContents)));

    // fileClose closes and drops the caller's reference in one call
    if (!fileClose(&f))
        TEST_FAILV(ret, 1, _SL("!fileClose(&f)"), stvNone);
    if (f)
        TEST_FAILV(ret, 1, _SL("fileClose(&f) did not clear the handle"), stvNone);

    // The same handle reached through the file* names, and through a second reference
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Read);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen(_SL(\"" FSTEST_FILE_NAME "\"), FS_Read)"), stvNone);
        goto out;
    }
    f2 = objAcquire(f);

    if (!fileRead(f, buf, sizeof(buf), &n) || n != strLen(fstestFileContents))
        TEST_FAILV(ret, 1, _SL("fileRead read ${uint} of ${uint} bytes"), stvar(uint32, (uint32)n), stvar(uint32, strLen(fstestFileContents)));
    strFromBytes(&readback, buf, (uint32)n);
    if (!strEq(readback, fstestFileContents))
        TEST_FAILV(ret, 1, _SL("read back '${string}', expected '${string}'"), stvar(strref, readback), stvar(strref, fstestFileContents));

    if (fileSeek(f2, 0, FS_Set) != 0)
        TEST_FAILV(ret, 1, _SL("fileSeek(f2, 0, FS_Set)=${int64}, expected 0"), stvar(int64, fileSeek(f2, 0, FS_Set)));

    // Closing through one reference leaves the other valid; it is the reads that stop working
    if (!fileClose(&f))
        TEST_FAILV(ret, 1, _SL("!fileClose(&f)"), stvNone);
    if (fileRead(f2, buf, sizeof(buf), &n))
        TEST_FAILV(ret, 1, _SL("fileRead succeeded on a closed file"), stvNone);
    if (!fileCloseHandle(f2))
        TEST_FAILV(ret, 1, _SL("closing an already closed file was not harmless"), stvNone);

    // an unset handle is closeable, the way an error path would find it
    File* neverOpened = NULL;
    if (fileClose(&neverOpened))
        TEST_FAILV(ret, 1, _SL("fileClose(&NULL) did not report failure"), stvNone);

    objRelease(&f2);

    // A handle that is only released, never closed: the destructor has to close the OS handle
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Read);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen(_SL(\"" FSTEST_FILE_NAME "\"), FS_Read)"), stvNone);
        goto out;
    }
    objRelease(&f);

    // A file from fsOpen goes into the stream buffer adapters, which take any File
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Read);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen(_SL(\"" FSTEST_FILE_NAME "\"), FS_Read)"), stvNone);
        goto out;
    }
    strClear(&readback);
    sb = sbufCreate(16);
    if (!sbufStrCRegisterPush(sb, &readback)) {
        TEST_FAILV(ret, 1, _SL("!sbufStrCRegisterPush(sb, &readback)"), stvNone);
        fileClose(&f);
        goto out;
    }
    if (!sbufFileIn(sb, f, true))   // closes and releases the file
        TEST_FAILV(ret, 1, _SL("!sbufFileIn(sb, f, true)"), stvNone);
    f = NULL;
    sbufClose(sb);

    if (!strEq(readback, fstestFileContents))
        TEST_FAILV(ret, 1, _SL("streamed back '${string}', expected '${string}'"), stvar(strref, readback), stvar(strref, fstestFileContents));

    // A locked file can be read by others but not written, and a refused open leaves it as it was
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Read | FS_Write | FS_Lock);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("could not open the file with FS_Lock"), stvNone);
        goto out;
    }
    if ((f2 = fsOpen(_SL(FSTEST_FILE_NAME), FS_Write)))
        TEST_FAILV(ret, 1, _SL("a locked file was opened for writing"), stvNone);
    objRelease(&f2);
    if ((f2 = fsOpen(_SL(FSTEST_FILE_NAME), FS_Write | FS_Lock)))
        TEST_FAILV(ret, 1, _SL("a locked file was locked again"), stvNone);
    objRelease(&f2);
    if ((f2 = fsOpen(_SL(FSTEST_FILE_NAME), FS_Overwrite)))
        TEST_FAILV(ret, 1, _SL("a locked file was overwritten"), stvNone);
    objRelease(&f2);
    f2 = fsOpen(_SL(FSTEST_FILE_NAME), FS_Read);
    if (!f2 || !fileRead(f2, buf, sizeof(buf), &n) || n != strLen(fstestFileContents))
        TEST_FAILV(ret, 1, _SL("a locked file could not be read whole"), stvNone);
    objRelease(&f2);

    // files open for writing don't keep each other out, only the lock
    fileClose(&f);
    f  = fsOpen(_SL(FSTEST_FILE_NAME), FS_Write);
    f2 = fsOpen(_SL(FSTEST_FILE_NAME), FS_Write);
    if (!f || !f2)
        TEST_FAILV(ret, 1, _SL("a file could not be opened for writing twice"), stvNone);
    objRelease(&f2);
    if ((f2 = fsOpen(_SL(FSTEST_FILE_NAME), FS_Write | FS_Lock)))
        TEST_FAILV(ret, 1, _SL("a file was locked while open for writing"), stvNone);
    objRelease(&f2);
    fileClose(&f);

    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Overwrite | FS_Lock);
    if (!f || fileSeek(f, 0, FS_End) != 0)
        TEST_FAILV(ret, 1, _SL("FS_Overwrite did not empty the file"), stvNone);

out:
    if (sb)
        sbufRelease(&sb);
    objRelease(&f2);
    objRelease(&f);
    strDestroy(&readback);
    fsDelete(_SL(FSTEST_FILE_NAME));
    return ret;
}

// A file handed to one of the stream buffer register functions is used long after the call that
// registered it returns -- on whatever thread drives the buffer -- so the registration keeps a
// reference of its own. Owning it is the whole point: an application that opens a file, registers
// it and lets go of its own handle must not be reading and writing through a freed File.
static int test_fs_sbufregister()
{
    int ret          = 0;
    FSFile* f        = NULL;
    StreamBuffer* sb = NULL;
    string readback  = 0;
    uint8 buf[64];
    size_t got = 0;

    // Something to read back.
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Overwrite);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen(_SL(\"" FSTEST_FILE_NAME "\"), FS_Overwrite)"), stvNone);
        goto out;
    }
    size_t wrote = 0;
    if (!fileWriteString(f, fstestFileContents, &wrote))
        TEST_FAILV(ret, 1, _SL("!fileWriteString"), stvNone);
    fileClose(&f);

    // Pull producer, with the caller letting go of its handle the moment it is registered.
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Read);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen(_SL(\"" FSTEST_FILE_NAME "\"), FS_Read)"), stvNone);
        goto out;
    }

    sb = sbufCreate(16);
    if (!sbufFilePRegisterPull(sb, f, false)) {
        TEST_FAILV(ret, 1, _SL("!sbufFilePRegisterPull(sb, f, false)"), stvNone);
        goto out;
    }

    uint64 refs = (uint64)atomicLoad(uintptr, &ObjInst(f)->_ref, Acquire);
    if (refs != 2)
        TEST_FAILV(ret, 1, _SL("file refcount after registering is ${uint}, expected 2"),
                   stvar(uint64, refs));

    objRelease(&f);   // the registration is the only owner now

    if (!sbufCRead(sb, buf, strLen(fstestFileContents), &got) ||
        got != strLen(fstestFileContents))
        TEST_FAILV(ret, 1, _SL("pulled ${uint} bytes, expected ${uint}"),
                   stvar(uint64, (uint64)got), stvar(uint32, strLen(fstestFileContents)));
    strFromBytes(&readback, buf, (uint32)got);
    if (!strEq(readback, fstestFileContents))
        TEST_FAILV(ret, 1, _SL("pulled '${string}', expected '${string}'"),
                   stvar(strref, readback), stvar(strref, fstestFileContents));

    sbufClose(sb);
    sbufRelease(&sb);   // takes the registration with it, and the file with that

    // Push consumer, the same way round: registered, then let go of.
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Overwrite);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen(_SL(\"" FSTEST_FILE_NAME "\"), FS_Overwrite)"), stvNone);
        goto out;
    }

    sb = sbufCreate(16);
    if (!sbufFileCRegisterPush(sb, f, true)) {   // close: the caller's reference goes with it
        TEST_FAILV(ret, 1, _SL("!sbufFileCRegisterPush(sb, f, true)"), stvNone);
        goto out;
    }
    f = NULL;

    if (!sbufPWrite(sb, (const uint8*)"written through a registration", 30))
        TEST_FAILV(ret, 1, _SL("!sbufPWrite"), stvNone);
    sbufClose(sb);
    sbufRelease(&sb);

    // The file is closed by now, so what it holds is only readable through a fresh handle.
    f = fsOpen(_SL(FSTEST_FILE_NAME), FS_Read);
    if (!f) {
        TEST_FAILV(ret, 1, _SL("!fsOpen after the push consumer"), stvNone);
        goto out;
    }
    if (!fileRead(f, buf, sizeof(buf), &got) || got != 30)
        TEST_FAILV(ret, 1, _SL("read back ${uint} bytes, expected 30"), stvar(uint64, (uint64)got));
    strClear(&readback);
    strFromBytes(&readback, buf, (uint32)got);
    if (!strEq(readback, _SL("written through a registration")))
        TEST_FAILV(ret, 1, _SL("read back '${string}'"), stvar(strref, readback));

out:
    if (sb)
        sbufRelease(&sb);
    objRelease(&f);
    strDestroy(&readback);
    fsDelete(_SL(FSTEST_FILE_NAME));
    return ret;
}

// Native fs.h directory and search operations against the real OS filesystem: fsCreateDir /
// fsCreateAll, fsRemoveDir (including its real-filesystem "must be empty" failure, which the
// in-memory VFS test provider does not model), fsRename, fsSetTimes, and a directory search.
static int test_fs_ops()
{
    int ret = 0;
    string cwd = 0, dir = 0, nest1 = 0, nest2 = 0, sub = 0, file1 = 0, file2 = 0, renamed = 0;
    FSFile* fh = NULL;
    FSSearchIter iter;
    sa_string names;

    saInit(&names, string, 4, SA_Sorted);

    fsCurDir(&cwd);
    pathJoin(&dir, cwd, _S"cx_fstest_ops");
    pathJoin(&nest1, dir, _S"nest1");
    pathJoin(&nest2, nest1, _S"nest2");
    pathJoin(&sub, dir, _S"sub");
    pathJoin(&file1, dir, _S"one.txt");
    pathJoin(&file2, sub, _S"two.txt");
    pathJoin(&renamed, dir, _S"renamed.txt");

    if (!fsCreateDir(dir)) {
        TEST_FAILV(ret, 1, _SL("fsCreateDir('${string}') failed"), stvar(strref, dir));
        goto out;
    }
    checkFsStat(&ret, dir, FS_Directory);

    // fsCreateAll makes every missing parent along the way
    if (!fsCreateAll(nest2))
        TEST_FAILV(ret, 1, _SL("fsCreateAll('${string}') failed"), stvar(strref, nest2));
    checkFsStat(&ret, nest1, FS_Directory);
    checkFsStat(&ret, nest2, FS_Directory);

    if (!fsCreateDir(sub))
        TEST_FAILV(ret, 1, _SL("fsCreateDir('${string}') failed"), stvar(strref, sub));

    fh = fsOpen(file2, FS_Overwrite);
    if (!fh) {
        TEST_FAILV(ret, 1, _SL("could not create '${string}'"), stvar(strref, file2));
    } else {
        fileWrite(fh, "x", 1, NULL);
        fileClose(&fh);
    }

    // a non-empty directory cannot be removed -- real OS semantics the in-memory VFS test
    // provider does not model
    if (fsRemoveDir(sub))
        TEST_FAILV(ret, 1, _SL("fsRemoveDir succeeded on a non-empty directory"), stvNone);
    checkFsStat(&ret, sub, FS_Directory);

    fsDelete(file2);
    if (!fsRemoveDir(sub))
        TEST_FAILV(ret, 1, _SL("fsRemoveDir('${string}') failed once empty"), stvar(strref, sub));
    checkFsStat(&ret, sub, FS_Nonexistent);

    // rename
    fh = fsOpen(file1, FS_Overwrite);
    if (!fh) {
        TEST_FAILV(ret, 1, _SL("could not create '${string}'"), stvar(strref, file1));
    } else {
        fileWrite(fh, "y", 1, NULL);
        fileClose(&fh);
    }
    if (!fsRename(file1, renamed)) {
        TEST_FAILV(ret, 1, _SL("fsRename('${string}', '${string}') failed"), stvar(strref, file1),
                   stvar(strref, renamed));
    }
    checkFsStat(&ret, renamed, FS_File);
    checkFsStat(&ret, file1, FS_Nonexistent);

    // fsSetTimes, verified via a following fsStat. A time in the past, rounded to the second, as a
    // download stamped with the server's time has: setting times also bumps the inode change time
    // to "now" on Unix, which must not show through. A couple of seconds of slack allows for
    // filesystems that don't store full microsecond precision.
    {
        FSStat stat = { 0 };
        int64 want  = (clockWall() - timeS(86400)) / timeS(1) * timeS(1);
        if (!fsSetTimes(renamed, want, want))
            TEST_FAILV(ret, 1, _SL("fsSetTimes('${string}') failed"), stvar(strref, renamed));
        fsStat(renamed, &stat);
        int64 diff = stat.modified - want;
        if (diff < 0)
            diff = -diff;
        if (diff > timeS(2)) {
            TEST_FAILV(ret, 1, _SL("fsStat().modified == ${int} after fsSetTimes(${int})"),
                       stvar(int64, stat.modified), stvar(int64, want));
        }
    }

    // search over a small fixed set of entries: nest1 and renamed.txt are all that's left
    if (!fsSearchInit(&iter, dir, NULL, false)) {
        TEST_FAILV(ret, 1, _SL("fsSearchInit('${string}') failed"), stvar(strref, dir));
    } else {
        while (fsSearchValid(&iter)) {
            saPush(&names, string, iter.name);
            fsSearchNext(&iter);
        }
    }
    fsSearchFinish(&iter);

    {
        string joined = 0;
        strJoin(&joined, names, _S",");
        if (!strEq(joined, _S"nest1,renamed.txt")) {
            TEST_FAILV(ret, 1, _SL("directory listing == '${string}', wanted 'nest1,renamed.txt'"),
                       stvar(strref, joined));
        }
        strDestroy(&joined);
    }

    // An empty directory, or one where nothing matches, is still a successful search, on every
    // platform. Only a directory that is not there fails.
    if (!fsSearchInit(&iter, nest2, NULL, false) || fsSearchValid(&iter))
        TEST_FAILV(ret, 1, _SL("search of empty '${string}' failed or found something"),
                   stvar(strref, nest2));
    fsSearchFinish(&iter);
    if (!fsSearchInit(&iter, dir, _S"*.none", false) || fsSearchValid(&iter))
        TEST_FAILV(ret, 1, _SL("search for *.none failed or found something"), stvNone);
    fsSearchFinish(&iter);
    if (fsSearchInit(&iter, sub, NULL, false) || fsSearchValid(&iter))
        TEST_FAILV(ret, 1, _SL("search of missing '${string}' succeeded"), stvar(strref, sub));
    fsSearchFinish(&iter);

out:
    if (fh)
        fileClose(&fh);
    fsDelete(renamed);
    fsDelete(file1);
    fsDelete(file2);
    fsRemoveDir(sub);
    fsRemoveDir(nest2);
    fsRemoveDir(nest1);
    fsRemoveDir(dir);

    saDestroy(&names);
    strDestroy(&cwd);
    strDestroy(&dir);
    strDestroy(&nest1);
    strDestroy(&nest2);
    strDestroy(&sub);
    strDestroy(&file1);
    strDestroy(&file2);
    strDestroy(&renamed);
    return ret;
}

#if defined(_PLATFORM_UNIX)
// A search types a link by what it points at, so a case-insensitive VFS, which walks the listings,
// goes through a linked directory (macOS's /tmp is one)
static int test_fs_symlinks()
{
    int ret = 0;
    string cwd = 0, dir = 0, real = 0, file = 0, link = 0, broken = 0, pdir = 0, preal = 0;
    FSFile* fh   = NULL;
    VFS* vfs     = NULL;
    bool sawlink = false, sawbroken = false;
    FSSearchIter iter;

    fsCurDir(&cwd);
    pathJoin(&dir, cwd, _S"cx_fstest_links");
    pathJoin(&real, dir, _S"real");
    pathJoin(&file, real, _S"f.txt");
    pathJoin(&link, dir, _S"link");
    pathJoin(&broken, dir, _S"broken");
    if (!fsCreateAll(real)) {
        TEST_FAILV(ret, 1, _SL("fsCreateAll('${string}') failed"), stvar(strref, real));
        goto out;
    }
    fh = fsOpen(file, FS_Overwrite);
    if (!fh) {
        TEST_FAILV(ret, 1, _SL("could not create '${string}'"), stvar(strref, file));
        goto out;
    }
    fileWrite(fh, "x", 1, NULL);
    fileClose(&fh);

    pathToPlatform(&pdir, link);
    pathToPlatform(&preal, real);
    if (symlink(strC(preal), strC(pdir)) != 0) {
        TEST_FAILV(ret, 1, _SL("symlink to '${string}' failed"), stvar(strref, preal));
        goto out;
    }
    pathToPlatform(&pdir, broken);
    if (symlink("nowhere", strC(pdir)) != 0) {
        TEST_FAILV(ret, 1, _SL("symlink '${string}' failed"), stvar(strref, pdir));
        goto out;
    }

    if (!fsSearchInit(&iter, dir, NULL, false)) {
        TEST_FAILV(ret, 1, _SL("fsSearchInit('${string}') failed"), stvar(strref, dir));
    } else {
        for (; fsSearchValid(&iter); fsSearchNext(&iter)) {
            if (strEq(iter.name, _S"link")) {
                sawlink = true;
                if (iter.type != FS_Directory)
                    TEST_FAILV(ret, 1, _SL("a link to a directory listed as ${int}"),
                               stvar(int32, iter.type));
            } else if (strEq(iter.name, _S"broken")) {
                sawbroken = true;
                if (iter.type != FS_File)
                    TEST_FAILV(ret, 1, _SL("a dangling link listed as ${int}"),
                               stvar(int32, iter.type));
            }
        }
    }
    fsSearchFinish(&iter);
    if (!sawlink || !sawbroken)
        TEST_FAILV(ret, 1, _SL("the links weren't listed"), stvNone);

    vfs = vfsCreate(0);
    if (!vfsMountFS(vfs, _S"/", dir)) {
        TEST_FAILV(ret, 1, _SL("vfsMountFS('${string}') failed"), stvar(strref, dir));
    } else {
        if (vfsStat(vfs, _S"/link/f.txt", NULL) != FS_File)
            TEST_FAILV(ret, 1, _SL("/link/f.txt not found through the link"), stvNone);
        if (vfsStat(vfs, _S"/LINK/F.TXT", NULL) != FS_File)
            TEST_FAILV(ret, 1, _SL("/LINK/F.TXT not found through the link"), stvNone);
    }

out:
    if (vfs)
        vfsDestroy(&vfs);
    if (fh)
        fileClose(&fh);
    fsDelete(link);
    fsDelete(broken);
    fsDelete(file);
    fsRemoveDir(real);
    fsRemoveDir(dir);
    strDestroy(&cwd);
    strDestroy(&dir);
    strDestroy(&real);
    strDestroy(&file);
    strDestroy(&link);
    strDestroy(&broken);
    strDestroy(&pdir);
    strDestroy(&preal);
    return ret;
}
#endif

testfunc fstest_funcs[] = {
    { "pathmatch", test_fs_pathmatch },
    { "file", test_fs_file },
    { "sbufregister", test_fs_sbufregister },
    { "ops", test_fs_ops },
#if defined(_PLATFORM_UNIX)
    { "symlinks", test_fs_symlinks },
#endif
    { 0, 0 }
};
