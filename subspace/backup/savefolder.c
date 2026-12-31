#include <cx/log.h>
#include "backup/backup_private.h"
#include "backup/restore.h"
#include "util/syncfolder.h"

// Whatever FTL and we keep beside the profile. Anything else in the folder isn't needed.
static const char* const endings[] = { ".sav", ".subspace", ".ini", ".inf" };

static bool isWanted(strref name)
{
    for (int i = 0; i < sizeof(endings) / sizeof(endings[0]); i++) {
        if (strEndsWithi(name, (strref)endings[i]))
            return true;
    }
    return false;
}

static bool putCopy(strref from, strref dir, strref name)
{
    string path   = 0;
    PackFile file = { .name = name };
    pathJoin(&path, dir, name);
    bool ret = bkReadFile(&file.data, from, MAX_HASHED, &file.time) && bkPutFile(path, &file);
    bufDestroy(&file.data);
    strDestroy(&path);
    return ret;
}

static bool hasSaves(strref dir)
{
    static const strref names[] = { _S"ae_prof.sav", _S"prof.sav", _S"continue.sav" };
    string path = 0;
    bool ret    = false;
    for (int i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        pathJoin(&path, dir, names[i]);
        ret = ret || fsExist(path);
    }
    strDestroy(&path);
    return ret;
}

void restoreSavesFolder(Backup* self, _Inout_ string* out)
{
    SaveFiles where;
    strClear(out);
    if (bkFindSaves(self, &where))
        strDup(out, where.folder);
    saveFilesDestroy(&where);
}

int32 restoreMoveSaves(Backup* self, strref to)
{
    SaveFiles where, now;
    string dir = 0, path = 0;
    int32 ret  = RESTORE_Done;
    if (restorePlaying(self->ss))
        return RESTORE_Playing;
    if (strEmpty(to))
        strConcat(&dir, self->ss->basedir, SAVEDIR_FILENAME);
    else
        strDup(&dir, to);

    if (!bkFindSaves(self, &where))
        ret = RESTORE_NoSaves;
    else if (hasSaves(dir))
        ret = RESTORE_Taken;
    else if (!fsIsDir(dir) && !fsCreateAll(dir))
        ret = RESTORE_Failed;

    if (ret == RESTORE_Done) {
        sa_string names;
        bkListFiles(&names, where.folder, _S"", _S"");
        // the profile last, as that is what tells whether it was done
        for (int pass = 0; pass < 2; pass++) {
            foreach (sarray, idx, string, name, names) {
                pathJoin(&path, where.folder, name);
                if (isWanted(name) && strEndsWithi(name, _S"prof.sav") == (pass == 1) && ret == RESTORE_Done &&
                    !putCopy(path, dir, name))
                    ret = RESTORE_Failed;
            }
        }
        saDestroy(&names);

        // FTL may have that one somewhere else
        pathJoin(&path, where.folder, _S"continue.sav");
        if (ret == RESTORE_Done && !pathIsSame(path, where.save)) {
            if (fsExist(where.save) && !putCopy(where.save, dir, _S"continue.sav"))
                ret = RESTORE_Failed;
            strConcat(&path, where.save, _S".subspace");
            if (fsExist(path) && !putCopy(path, dir, _S"continue.sav.subspace"))
                ret = RESTORE_Failed;
        }

        if (ret != RESTORE_Done) {
            // there was nothing in it that FTL would use, and that has to stay so
            bkListFiles(&names, dir, _S"", _S".sav");
            foreach (sarray, didx, string, name, names) {
                bkDeleteFile(dir, name);
            }
            saDestroy(&names);
        }
    }

    if (ret == RESTORE_Done) {
        ssdSet(self->ss->settings,
               _S"ftl/saveoverride",
               true,
               stvar(strref, strEmpty(to) ? SAVEOVERRIDE_SUBSPACE : to));
        if (bkFindSaves(self, &now))
            bkMoveSet(self, where.folder, now.folder);
        saveFilesDestroy(&now);
        logFmt(Notice,
               _S"Backup: FTL's saves are in ${string} now, instead of ${string}",
               stvar(string, dir),
               stvar(string, where.folder));
    }
    saveFilesDestroy(&where);
    strDestroy(&dir);
    strDestroy(&path);
    return ret;
}
