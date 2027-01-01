#include "subspace.h"
#include "version.h"

#include "backup/backup.h"
#include "feature/features.h"
#include "feature/publish/publish.h"
#include "backup/importjob.h"
#include "control/controlserver.h"
#include "db/database.h"
#include "db/kcschema.h"
#include "feature/featureregistry.h"
#include "feature/quantumslipstream/quantumslipstream.h"
#include "gamedata/gamedata.h"
#include "gamemgr/gamemgr.h"
#include "kbmgr/kbmgr.h"
#include "lang/lang.h"
#include "process.h"
#include "menuentry.h"
#include "run/livelog.h"
#include "run/logrelay.h"
#include "ui/subspaceui.h"
#include "update/updater.h"

#include <cx/debug.h>
#include <cx/format.h>
#include <cx/log.h>
#include <cx/settings.h>
#include <cx/sys.h>
#include <cxui/entry.h>

#ifndef _PLATFORM_WIN
#include <arpa/inet.h>
#endif

CXUI_DEFINE_ENTRY_POINT;

VFS* filesys;
Subspace subspace = { .listenaddr = 0x7f000001 };

#define SETTINGS_VER 2

static void parseArgs(Subspace* ss, VFS* vfs)
{
    int nargs = saSize(cmdArgs);
    for (int i = 0; i < nargs; i++) {
        if (strEqi(cmdArgs.a[i], _S"-basedir") && i < nargs - 1) {
            i++;
            subspaceSetBaseDir(ss, vfs, cmdArgs.a[i]);
        }
        if (strEqi(cmdArgs.a[i], _S"-dev")) {
            ss->devmode = true;
        }
        if (strEqi(cmdArgs.a[i], _S"-dbg")) {
            ss->devmode = true;
        }
        if (strEqi(cmdArgs.a[i], _S"-listenaddr") && i < nargs - 1) {
            i++;
            ss->listenaddr = ntohl(inet_addr(strC(cmdArgs.a[i])));
        }
        if (strEqi(cmdArgs.a[i], _S"-port") && i < nargs - 1) {
            i++;
            int nport = 0;
            if (strToInt32(&nport, cmdArgs.a[i], 10, true))
                ss->port = nport;
        }
        if (strEqi(cmdArgs.a[i], _S"-updateurl") && i < nargs - 1) {
            i++;
            strDup(&ss->updateurl, cmdArgs.a[i]);
        }
        if (strEqi(cmdArgs.a[i], _S"-updatekey") && i < nargs - 1) {
            i++;
            strDup(&ss->updatekey, cmdArgs.a[i]);
        }
    }
}

GameInst* subspaceGame(Subspace* ss)
{
    GameInst* ret = NULL;
    withReadLock (&ss->lock) {
        ret = objAcquire(ss->game);
    }
    return ret;
}

RunInfo* subspaceRun(Subspace* ss)
{
    RunInfo* ret = NULL;
    withReadLock (&ss->lock) {
        ret = objAcquire(ss->run);
    }
    return ret;
}

void subspaceSetGame(Subspace* ss, GameInst* game)
{
    withWriteLock (&ss->lock) {
        objRelease(&ss->game);
        ss->game = objAcquire(game);
    }
    // toolbar and info panel
    ssuiUpdateMain(ss->ui, NULL);
    ssuiUpdateMain(ss->ui, _S"gameinfo");
}

bool subspaceIsGame(Subspace* ss, GameInst* game)
{
    bool ret = false;
    withReadLock (&ss->lock) {
        ret = (ss->game == game);
    }
    return ret;
}

void subspaceClearGame(Subspace* ss, GameInst* ifgame)
{
    bool cleared = false;
    withWriteLock (&ss->lock) {
        if (ss->game && (ss->game == ifgame || !ifgame)) {
            objRelease(&ss->game);
            cleared = true;
        }
    }

    if (cleared) {
        // toolbar and info panel
        ssuiUpdateMain(ss->ui, NULL);
        ssuiUpdateMain(ss->ui, _S"gameinfo");
    }
}

void subspaceSetRun(Subspace* ss, RunInfo* run)
{
    RunInfo* oldrun = NULL;

    withWriteLock (&ss->lock) {
        oldrun  = ss->run;
        ss->run = objAcquire(run);
    }

    if (oldrun) {
        runinfoSetFocused(oldrun, false);
        objRelease(&oldrun);
    }
    runinfoSetFocused(run, true);

    logrelayReset(ss->runlog);

    // refresh all UI components
    subspaceUpdateUI(ss);
}

bool subspaceIsRun(Subspace* ss, RunInfo* run)
{
    bool ret = false;
    withReadLock (&ss->lock) {
        ret = (ss->run == run);
    }
    return ret;
}

void subspaceClearRun(Subspace* ss, RunInfo* ifrun)
{
    RunInfo* oldrun = NULL;
    bool cleared = false;
    withWriteLock (&ss->lock) {
        if (ss->run && (ss->run == ifrun || !ifrun)) {
            oldrun  = ss->run;
            ss->run = NULL;
            cleared = true;
        }
    }

    if (oldrun) {
        runinfoSetFocused(oldrun, false);
        objRelease(&oldrun);
    }

    logrelayReset(ss->runlog);

    if (cleared) {
        // refresh all UI components
        subspaceUpdateUI(ss);
    }
}

GameData* subspaceData(Subspace* ss)
{
    GameData* ret = NULL;
    withReadLock (&ss->lock) {
        ret = objAcquire(ss->data);
    }
    return ret;
}

bool subspaceLoadData(Subspace* ss, strref ftldir)
{
    bool ret        = false;
    GameData* ndata = gamedataCreate();

    string ftldat = 0, overlay = 0;
    QuantumSlipstream* qs = fregGet(QuantumSlipstream, ss->freg);
    pathJoin(&ftldat, ftldir, FTLDAT_FILENAME);
    if (qs)
        quantumslipstreamOverlayFor(qs, &overlay, ftldat);
    ret = gamedataLoad(ndata, ss, ss->rootfs, ftldir, overlay);
    strDestroy(&ftldat);
    strDestroy(&overlay);

    if (ret) {
        withWriteLock (&ss->lock) {
            objRelease(&ss->data);
            ss->data = ndata;
        }
    } else {
        objRelease(&ndata);
    }

    return ret;
}

// FTL's own names are read in the language of the UI
static void reloadData(Subspace* ss)
{
    GameData* data = subspaceData(ss);
    string ftldir  = 0;
    if (data && ssdStringOut(ss->settings, _S"ftl/exe", &ftldir)) {
        pathParent(&ftldir, ftldir);
        subspaceLoadData(ss, ftldir);
    }
    strDestroy(&ftldir);
    objRelease(&data);
}

void subspaceUpdateUI(Subspace* ss)
{
    ssuiUpdate(ss->ui);
}

static void upgradeSettings(SSDNode* settings)
{
    int curver    = ssdVal(int32, settings, _S"configver", 0);
    string tmpstr = 0;

    if (curver < 1) {
        // update user save override
        ssdStringOut(settings, _S"ftl/saveoverride", &tmpstr);
        if (strEq(tmpstr, _S"user/"))
            ssdSet(settings, _S"ftl/saveoverride", false, stvar(string, SAVEOVERRIDE_USER));
    }

    if (curver < 2) {
        // The window size was in quarters of a character's 6 pixels of width and eighths of its 15
        // of height, frame included. Now it's the inside, in device-independent pixels.
        int32 width  = ssdVal(int32, settings, _S"ui/size/width", 0);
        int32 height = ssdVal(int32, settings, _S"ui/size/height", 0);
        if (width > 0 && height > 0) {
            ssdSet(settings, _S"ui/size/width", false, stvar(int32, width * 6 / 4 - 16));
            ssdSet(settings, _S"ui/size/height", false, stvar(int32, height * 15 / 8 - 39));
        }
    }

    ssdSet(settings, _S"configver", false, stvar(int32, SETTINGS_VER));
    strDestroy(&tmpstr);
}

// Explains why something in Subspace's own folder can't be used, and exits
static void folderError(strref fmt)
{
    string dir = 0, msg = 0;
    pathToPlatform(&dir, subspace.basedir);
    strFormat(&msg, fmt, stvar(string, dir));
    fatalError(msg, false);
}

static void openDatabase(void)
{
    DbStatus status = dbOpen(subspace.db) ? dbCheck(subspace.db) : DB_Error;
    if (status == DB_Ready && !kcEnsureSchema(subspace.db->db))
        status = DB_Error;

    if (status == DB_TooNew)
        folderError(
            _S
            "The run database was created by a newer version of Subspace. Please install the latest version.\n\nIf you are reverting to an older version on purpose, look for a backup copy from before the upgrade here:\n\n${string}" NATIVE_SEP "db");
    if (status == DB_NoBackup)
        folderError(
            _S
            "The run database needs an upgrade for this version of Subspace, but it couldn't be backed up. Please check that there is enough free space for this folder:\n\n${string}" NATIVE_SEP "db");
    if (status != DB_Ready)
        fatalError(_S"Failed to open database.", false);
}

static void subspaceStartup(void)
{
    // Basic prerequisites
    rwlockInit(&subspace.lock);

    // 01 -------- event that workers can use to notify the main thread of something
    eventInit(&subspace.notify);

    // 02 -------- Filesystem setup
    subspace.rootfs = objAcquire(filesys);
    subspace.fs = vfsCreate(0);
    fsSetCurDir(subspace.basedir);   // for pathMakeAbsolute
    vfsMountVFS(subspace.fs, _S"/", subspace.rootfs, subspace.basedir);

    // 03 -------- mount subspace:/ namespace
    if (!subspaceMount(&subspace)) {
        fatalError(
            _S
            "Required data files are missing. Please ensure the Subspace installation is complete.",
            false);
    }
    vfsSetCurDir(subspace.fs, SSNS);

    if (!lockFolder(subspace.basedir))
        fatalError(_S"Subspace is already running.", false);

    // 04 -------- Load Settings
    importSettings(&subspace);
    subspace.settings = setsOpen(subspace.fs, SETTINGS_FILENAME, 0);
    upgradeSettings(subspace.settings);

    // 05 -------- Log file setup
    if (!logOpen(subspace.fs, LOG_FILENAME)) {
        string logpath = 0;
        strConcat(&logpath, subspace.basedir, LOG_FILENAME);
        if (fileInUse(logpath))
            fatalError(_S"Subspace is already running.", false);
        folderError(
            _S
            "Subspace can't write to its folder:\n\n${string}\n\n" NOWRITE_HINT);
    }
    logBootWindowEnd();
    logFmt(Notice, _S"Subspace ${string} starting up!", stvar(strref, (strref)subspace_version_str));
    logFmt(Info, _S"Install directory is ${string}.", stvar(string, subspace.installdir));
    if (!strEq(subspace.basedir, subspace.installdir))
        logFmt(Info, _S"Data directory is ${string}.", stvar(string, subspace.basedir));
    if (subspace.devmode)
        logStr(Notice, _S"Developer mode engaged. Good luck and have fun!");

    // 06 -------- Keybind manager
    subspace.kbmgr = kbmgrCreate(&subspace);

    // 07 -------- Feature registry
    subspace.freg = fregCreate(&subspace);

    // 08 -------- GameMgr
    subspace.gmgr = gmgrCreate(&subspace);

    // 09 -------- Task queue setup
    int ncores   = osPhysicalCPUs();
    int nthreads = osLogicalCPUs();
    TaskQueueConfig conf;
    bool ret = true;

    tqPresetBalanced(&conf);
    tqEnableMonitor(&conf);
    conf.pool.wInitial = ncores;
    conf.pool.wIdle    = ncores;
    conf.pool.wBusy    = nthreads;
    conf.pool.wMax     = nthreads * 2;
    subspace.workq     = tqCreate(_S"Main", &conf);
    if (subspace.workq)
        ret &= tqStart(subspace.workq);

    // 10 -------- Database
    subspace.db = dbCreate(&subspace);
    openDatabase();

    // 11 -------- Log relay, live log, and backups
    subspace.runlog  = logrelayCreate(&subspace);
    subspace.livelog = livelogCreate(&subspace);
    subspace.backup  = backupCreate(&subspace);

    // 12 -------- UI setup
    subspace.ui = ssuiCreate(&subspace);
    if (!ssuiInitialize(subspace.ui)) {
        fatalError(_S"Failed to initialize UI.", false);
    }

    // 13 -------- Control Server setup
    subspace.svr = cserverCreate(&subspace);
    if (!cserverStart(subspace.svr)) {
        fatalError(_S"Failed to start control server.", false);
    }

    // 14 -------- Updates
    subspace.updater = updaterCreate(&subspace);

    // 15 -------- Game data
    string ftldir = 0;
    ssdStringOut(subspace.settings, _S"ftl/exe", &ftldir);
    if (!strEmpty(ftldir)) {
        // making an overlay takes a moment, so the data is loaded without one first
        QuantumSlipstream* qs = fregGet(QuantumSlipstream, subspace.freg);
        bool ready            = !qs || quantumslipstreamPrepare(qs, true);

        pathParent(&ftldir, ftldir);
        subspaceLoadData(&subspace, ftldir);
        if (!ready)
            quantumslipstreamChanged(qs);
    }
    strDestroy(&ftldir);

    // corrects the entry in the applications menu if this program has moved
    menuEntryState(&subspace);

    // Misc extra - startup validation
    gmgrCheckGame(subspace.gmgr);
}

static void subspaceShutdown()
{
    // 16 -------- Running state
    withWriteLock (&subspace.lock) {
        objRelease(&subspace.game);
        objRelease(&subspace.run);
    }

    // 15 -------- Game data
    objRelease(&subspace.data);

    // 14 -------- Updates
    updaterStop(subspace.updater);

    // 13 -------- Control Server shutdown
    cserverStop(subspace.svr);

    // 12 -------- UI teardown
    ssuiShutdown(subspace.ui);

    // 11 -------- Log relay, live log, and backups
    livelogStop(subspace.livelog);
    backupStop(subspace.backup);
    Streaks* streaks = fregGet(Streaks, subspace.freg);
    if (streaks)
        publisherStop(streaks->publisher);
    objRelease(&subspace.runlog);

    // 10 -------- Database shutdown
    dbClose(subspace.db);
    objRelease(&subspace.db);

    // 09 -------- Task queue shutdown
    tqShutdown(subspace.workq, true);

    // 08 -------- Game manager
    objRelease(&subspace.gmgr);

    // 07 -------- Feature registry
    objRelease(&subspace.freg);

    // 06 -------- Keybind manager
    objRelease(&subspace.kbmgr);

    // 05 -------- Log file
    logClose();

    // 04 -------- Load Settings
    setsClose(&subspace.settings);

    // 03 -------- unmount the subspace:/ namespace
    vfsSetCurDir(subspace.fs, _S"/");
    subspaceUnmount(&subspace);

    // 02 -------- Filesystem setup
    vfsDestroy(&subspace.fs);
    objRelease(&subspace.rootfs);

    // 01 -------- event that workers can use to notify the main thread of something
    eventDestroy(&subspace.notify);

    // Another Subspace can start here now
    unlockFolder();

    // Release some objects that were kept avialable during shutdown
    objRelease(&subspace.updater);
    objRelease(&subspace.svr);
    objRelease(&subspace.livelog);
    objRelease(&subspace.backup);
    objRelease(&subspace.workq);

    // Final cleanup
    rwlockDestroy(&subspace.lock);
}

static void startAgain(void)
{
    string exe = 0;
    fsExe(&exe);
    ProcessHandle proc = procRun(exe, cmdArgs);
    if (proc)
        procCloseHandle(&proc);
    strDestroy(&exe);
}

int entryPoint()
{
    // do memory logging for crash dumps
    dbgLogEnable(LOG_Info);

    // capture early log messages for the log file, however long it takes to open it
    logBootWindowBegin(LOG_Debug, 0, 0, -1);

    filesys = vfsCreateFromFS();
    if (!filesys)
        fatalError(_S"Could not open filesystem", false);

    if (!netInit())
        fatalError(_S"Could not initialize networking", true);

    parseArgs(&subspace, filesys);

    // try to find basedir
    if (strEmpty(subspace.basedir)) {
        if (!subspaceFindBaseDir(&subspace, filesys)) {
            fatalError(
                _S
                "Could not find Subspace installation folder. Please ensure that the required files are present.",
                false);
        }
        if (!dataFolder(&subspace.basedir, subspace.installdir))
            folderError(_S"Subspace can't create its folder:\n\n${string}\n\n" NOWRITE_HINT);
    }

    subspaceStartup();
    langChooseFirst(&subspace);

    do {
        subspace.reloadui = false;
        ssuiStart(subspace.ui);
        do {
            eventWaitTimeout(&subspace.notify, timeS(10));
            updaterTick(subspace.updater);
            backupTick(subspace.backup);
        } while (!(subspace.exit || subspace.reloadui));
        ssuiStop(subspace.ui);
        if (subspace.reloadui)
            reloadData(&subspace);
    } while (subspace.reloadui);

    bool restart = subspace.restart;
    subspaceShutdown();
    if (restart)
        startAgain();

    return 0;
}
