#pragma once

#include <cx/fs.h>
#include <cx/log.h>
#include <cx/ssdtree.h>
#include <cx/taskqueue.h>

#define SETTINGS_FILENAME    _S "/subspace.json"
#define LOCK_FILENAME        _S "/subspace.lock"
#define DAT_FILENAME         _S "/subspace.dat"
#define DBDIR_FILENAME       _S "/db"
#define DB_FILENAME          _S "subspace.db"
#define DEVMODE_FILENAME     _S "/is-dev-tree"
#define DATADIR_FILENAME     _S "/data"
#ifdef _PLATFORM_WIN
#define GAMEEXE_FILENAME     _S "/subspacegame.exe"
#define GAMEEXE_DEV_FILENAME _S "/build/game-win32/Debug/subspacegame.exe"
#define NATIVE_SEP           "\\"
#define SAVEOVERRIDE_TIP     _S "settings_saveoverride_tip"
#define NOWRITE_HINT         "Please move it somewhere writable, such as C:\\Games. Not under Program Files, or to a folder that a service such as OneDrive synchronizes."
#else
#define GAMEEXE_FILENAME     _S "/libsubspacegame.so"
#define GAMEEXE_DEV_FILENAME _S "/build/game-linux/Debug/libsubspacegame.so"
#define NATIVE_SEP           "/"
#define SAVEOVERRIDE_TIP     _S "settings_saveoverride_tip_linux"
#define NOWRITE_HINT         "Please check the permissions of the folder, and that there is free space."
#endif
#define FTLDAT_FILENAME      _S "ftl.dat"
#define LOG_FILENAME         _S "/log/subspace.log"
#define LANGDIR_FILENAME     _S "subspace:/lang"
#define LANGLIST_FILENAME    _S "subspace:/lang/languages.json"
#define RUNDIR_FILENAME      _S "/runs"
#define RUNDIRFMT_DEFAULT \
    _S "${year}-${month}-${day} ${hour}${minute}${second} - ${shiptype} - ${shipname}"
#define SAVENAME_DEFAULT     _S "${sector}-${beacon} ${event}"
#define SCREENSHOTNAME_DEFAULT _S "${year}-${month}-${day} ${hour}${minute}${second} - ${shipname}"
#define SCREENSHOTDIR_FILENAME _S "/screenshots"
#define SAVEDIR_FILENAME       _S "/save"

// What the ftl/saveoverride setting is instead of a folder: user in FTL's own, or ours
#define SAVEOVERRIDE_USER     _S "[User]"
#define SAVEOVERRIDE_SUBSPACE _S "[Subspace]"

#define LUA_MAIN_FILENAME _S "subspace.lua"

#define SSNS  _S "subspace:/"
#define FTLNS _S "ftl:/"

extern VFS* filesys;
extern LogChannel* gamechan;

typedef struct ControlServer ControlServer;
typedef struct GameMgr GameMgr;
typedef struct KBMgr KBMgr;
typedef struct FeatureRegistry FeatureRegistry;
typedef struct SubspaceUI SubspaceUI;
typedef struct LanguageDB LanguageDB;
typedef struct GameInst GameInst;
typedef struct GameData GameData;
typedef struct RunInfo RunInfo;
typedef struct Database Database;
typedef struct LogRelay LogRelay;
typedef struct LiveLog LiveLog;
typedef struct Updater Updater;
typedef struct Backup Backup;

typedef struct Subspace {
    string basedir;      // where Subspace keeps what it saves
    string installdir;   // what it came with, usually the same
    VFS* fs;       // basedir
    VFS* rootfs;   // Native FS
    string gamepath;

    SSDNode* settings;
    Event notify;       // notification event for the main thread

    RWLock lock;        // for volatile data (game, run, data)
    GameInst* game;     // active game instance
    RunInfo* run;       // run that is focused in the UI
    GameData* data;     // data parsed from FTL xml files
    LogRelay* runlog;   // run log to UI connector
    LiveLog* livelog;   // file that is written while playing

    TaskQueue* workq;
    ControlServer* svr;
    SubspaceUI* ui;
    GameMgr* gmgr;
    KBMgr* kbmgr;
    FeatureRegistry* freg;
    LanguageDB* lang;
    Database* db;
    Updater* updater;
    Backup* backup;
    string langid;

    // global settings
    uint32_t listenaddr;
    int port;
    string updateurl;   // where to look for updates and the key they are signed with, for tests
    string updatekey;
    bool devmode;
    bool exit;   // application is exiting
    bool restart;   // and starts again
    bool reloadui;
} Subspace;

bool subspaceCheckBaseDir(VFS* vfs, strref path);
bool subspaceFindBaseDir(Subspace* ss, VFS* vfs);
void subspaceSetBaseDir(Subspace* ss, VFS* vfs, strref path);
bool subspaceMount(Subspace* ss);
void subspaceUnmount(Subspace* ss);
void subspaceUpdateUI(Subspace* ss);    // use sparingly, updates entire UI
void spointFormat(string* out, int64 spoint);
// The seed of a stable run is written with S- before the number. The dash may be left out when
// typing it.
void seedFormat(string* out, int32 seed, bool stable);
bool seedParse(int32* seed, bool* stable, strref text);
GameInst* subspaceGame(Subspace* ss);   // acquires gameinst, must release!
void subspaceSetGame(Subspace* ss, GameInst* game);
bool subspaceIsGame(Subspace* ss, GameInst* game);
void subspaceClearGame(Subspace* ss, GameInst* ifgame);
RunInfo* subspaceRun(Subspace* ss);   // acquires runinfo, must release!
void subspaceSetRun(Subspace* ss, RunInfo* run);
bool subspaceIsRun(Subspace* ss, RunInfo* run);
void subspaceClearRun(Subspace* ss, RunInfo* ifrun);
GameData* subspaceData(Subspace* ss);
bool subspaceLoadData(Subspace* ss, strref ftldir);
bool logOpen(VFS* vfs, string filename);
bool logClose(void);
void fatalError(strref msg, bool osdeperr);
// Finds the folder for what Subspace saves, if it isn't the one it's installed in
bool dataFolder(string* out, strref installdir);
bool fileInUse(strref path);   // a program that runs, or on Windows, that another one has open to write to it
bool lockFolder(strref path);  // false if another Subspace has it
void unlockFolder(void);
bool folderInUse(strref path);  // whether another Subspace runs with it
void computerName(string* out);
int64 toLocalTime(int64 time);
// The language that the user has the system in, such as fr-FR
void systemLanguage(string* out);
bool openFolder(strref fpath);
bool openURL(strref url);   // in the web browser
bool openPage(strref fpath);   // an HTML file, also there
void styleControls(void);   // on the UI thread, before there are windows
