#pragma once

#include <cx/fs.h>
#include "backup/backup.h"
#include "backup/pack.h"
#include "backup/parts.h"
#include "backup/sync.h"

typedef struct sqlite3 sqlite3;

#define BACKUP_FORMAT 1
#define CACHE_DIR     _S"/cache"

#define SETTING_FORGOTTEN _S"backup/forgotten"   // the last state that the user didn't want back

// How the run stood when a state was made. These are saved.
enum RunStatus {
    RUNSTATUS_None    = 0,   // there wasn't one, or it was over
    RUNSTATUS_Saved   = 1,   // its saved game is there
    RUNSTATUS_Missing = 2,   // there was one, but no saved game, as after a crash
};

// What all files say about themselves. This raises the counter of this installation.
SSDNode* bkMakeInfo(Backup* self, strref kind, strref uid, int64 now);
bool bkStopping(Backup* self);
// Whether something else is waiting that is more urgent than reading and writing runs
bool bkOutOfTime(Backup* self);

/* ---------- Files, by path or in a directory ---------- */

bool bkReadFile(_Inout_ Buffer* out, strref path, size_t maxsize, _Out_opt_ int64* time);
SSDNode* bkReadJson(strref path);
bool bkWriteJson(strref path, SSDNode* tree);
// The names of the files in a directory that begin with something, in ascending order. What an
// interrupted backup has left there is deleted.
void bkListFiles(_Out_ sa_string* out, strref dir, strref prefix, strref ext);
void bkListDirs(_Out_ sa_string* out, strref dir);
void bkDeleteFile(strref dir, strref name);
// Whether a file or folder can have this name. Those that come from other computers are only used if so.
bool bkSafeName(_In_opt_ strref name);
#define MAX_HASHED (64 * 1024 * 1024)
// @param data Receives what is in the file
bool bkHashFile(_Inout_ string* out, _Inout_opt_ Buffer* data, strref path, _Out_opt_ int64* time);
// Writes a file in place of the one that is there, if any
bool bkPutFile(strref path, const PackFile* file);
// States and whole copies are called after the time they were made, in UTC, and their id
void bkDatedName(_Inout_ string* out, int64 time, strref uid);
// The dated files in a directory. Others aren't ours, and are left alone.
void bkListDated(_Out_ sa_string* names, _Out_ sa_int64* times, strref dir);

/* ---------- On the queue ---------- */

// Where FTL keeps its files
typedef struct SaveFiles {
    string save;
    string folder;
} SaveFiles;

// Lets FTL's files keep what is known about them after they went to another folder
void bkMoveSet(Backup* self, strref from, strref to);
bool bkFindSaves(Backup* self, _Out_ SaveFiles* out);   // false if it isn't known
void saveFilesDestroy(_Inout_ SaveFiles* files);

// Reads FTL's profile and saved game. What isn't there has no data.
// @param files Three of them, whose names are set
// @param profile, save Whether it should be there, so that it is worth waiting for
// @return false if one of them can't be read
bool bkReadLive(_Out_writes_(3) PackFile* files, const SaveFiles* where, bool profile, bool save);

// Makes sure that the folder is there
bool bkOpenFolder(Backup* self);
// @param reason BackupReason
// @param uid The run that the saved game is from, if it's known without inst
bool bkWriteState(Backup* self, int32 reason, GameInst* inst, bool played, strref uid);
BackupState* bkReadState(Backup* self, strref path);
// The hash of a profile and a saved game, by their own hashes
void bkContent(_Inout_ string* out, _In_opt_ strref profile, _In_opt_ strref save);
// Remembers what this computer has now, with the counters in self->known
void bkSaveKnown(Backup* self, strref content, strref profile);
// What tells whether a saved game fits: the version, the mods, and the size of ftl.dat
void bkDescribeGame(Backup* self, SSDNode* info, GameInst* inst);

// Puts files in the place of those that FTL has
bool bkPutProfile(const SaveFiles* where, const PackFile* profile, const PackFile* older);
bool bkPutSave(const SaveFiles* where, const PackFile* save, const PackFile* extra);
// Backs up what is there if any of it would be lost
bool bkKeepCurrent(Backup* self, const SaveFiles* where, Buffer profile, Buffer save);

/* ---------- Runs, on the queue ---------- */

// The index has these for each run that is here, under runs/<run>:
//   print   what the run was when it was last written or taken
//   by      the installation that has changed it last
//   parts   its counters
//   gone    its file may not be in the folder anymore
// and under seen/<run>, the files of others that were read.
void bkLoadIndex(Backup* self);
void bkSaveIndex(Backup* self);
void bkRunPath(_Inout_ string* out, strref uid, _In_opt_ strref what);
void bkOwnRecords(Backup* self, _Out_ sa_string* out, strref dir);
// Writes the runs that have changed
bool bkWriteRuns(Backup* self, int32 reason, sqlite3* db);
// Marks runs that the user has deleted, and deletes the files of those that were marked long ago
void bkDeletedRuns(Backup* self, sqlite3* db);
// Notes a run to be marked by the next bkDeletedRuns
void bkMarkDeleted(Backup* self, strref uid, int64 time);

// A run, and the folder in runs that it has
typedef struct RunRef {
    int64 runid;
    string uid;
    string folder;
} RunRef;
saDeclare(RunRef);

void bkListRuns(_Out_ sa_RunRef* out, sqlite3* db);   // the newest first
void bkListRunsDestroy(_Inout_ sa_RunRef* list);
// @return false if it has none
bool bkRunFolder(Backup* self, _Inout_ string* out, const RunRef* run);

/* ---------- Other computers, on the queue ---------- */

// Reads what all computers say about themselves
void syncReadNotes(Backup* self, _Out_ sa_SyncComputer* out);
// Writes what is new about this one
void syncWriteNote(Backup* self);
void syncDropNote(Backup* self);
// Notes a state that was just written
void syncNoteState(Backup* self, SSDNode* info, strref name);

// Takes the runs that are new in the folder, and deletes those that were deleted elsewhere
void syncRuns(Backup* self, sqlite3* db, sa_SyncComputer computers);
// Shows the runs that aren't what they were, by their numbers
void syncShowChanged(Backup* self, sa_int64 changed);
// Whether there is anything that syncRuns hasn't seen
bool syncHasNew(Backup* self, sa_SyncComputer computers);
// Deletes the files of another computer, once what is in them was taken
bool syncForget(Backup* self, strref install);
// Exchanges what is in the folders of the runs
// @param take Whether to take from others too, or only to give
void syncRunFiles(Backup* self, sqlite3* db, bool take);
bool syncHasRunFiles(Backup* self);
// Deletes what this computer has written for a run
void syncDropRunFiles(Backup* self, strref uid);
void syncForgetRunFiles(Backup* self, strref install);

// Exchanges screenshots
void syncPictures(Backup* self, sqlite3* db, bool give, bool take);
void syncForgetPictures(Backup* self, strref install);

// Finds out how much there is
void syncMeasure(Backup* self, sqlite3* db);
void syncMeasureRunFiles(Backup* self, const RunRef* run, _Inout_ SyncSize* out);

// Exchanges the state of the streak, see kcsync.c
// @param take Whether to take from others too, or only to write ours
void kcSync(Backup* self, bool take);
void kcForget(Backup* self, strref install);

// The counters of all marks for a run
void syncMarksOf(Backup* self, SSDNode* parts, strref uid);
