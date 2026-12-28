#include <cx/console.h>
#include <cx/container.h>
#include <cx/fs.h>
#include <cx/string.h>
#include <cx/sys.h>
#include <mod/overlay.h>

DEFINE_ENTRY_POINT

// Applies mods the way Subspace does, and writes the files they change or add to a package

static bool fail(strref what)
{
    conFmt(conErr(), _S"${string}", stvar(strref, what));
    conNL(conErr());
    return false;
}

static bool makeOverlay(VFS* vfs)
{
    VFSFile* datfile = vfsOpen(vfs, cmdArgs.a[1], FS_Read);
    PkgFile* base    = datfile ? pkgfileOpen(datfile) : NULL;
    if (!base)
        return fail(_S"Can't read ftl.dat");

    bool ret         = true;
    Overlay* overlay = overlayCreate(base);
    for (int32 i = 2; i < saSize(cmdArgs); i++) {
        string err = 0;
        sa_string warnings;
        saInit(&warnings, string, 4);

        if (!overlayAddMod(overlay, vfs, cmdArgs.a[i], &warnings, &err)) {
            conFmt(conErr(),
                   _S"${string} failed: ${string}",
                   stvar(string, cmdArgs.a[i]),
                   stvar(string, err));
            conNL(conErr());
            ret = false;
        }
        foreach (sarray, idx, string, warning, warnings) {
            conFmt(conErr(),
                   _S"${string}: ${string}",
                   stvar(string, cmdArgs.a[i]),
                   stvar(string, warning));
            conNL(conErr());
        }

        saDestroy(&warnings);
        strDestroy(&err);
    }

    if (!overlayWrite(overlay, vfs, cmdArgs.a[0]))
        ret = fail(_S"Can't write the overlay");

    objRelease(&overlay);
    objRelease(&base);
    return ret;
}

int entryPoint()
{
    VFS* vfs = vfsCreateFromFS();
    bool ret = false;
    if (saSize(cmdArgs) < 3) {
        fail(_S"Usage: mkoverlay overlay.dat ftl.dat mod.ftl...");
    } else {
        for (int32 i = 0; i < saSize(cmdArgs); i++) {
            pathMakeAbsolute(&cmdArgs.a[i], cmdArgs.a[i]);
        }
        ret = makeOverlay(vfs);
    }
    objRelease(&vfs);
    conShutdown();
    return ret ? 0 : 1;
}
