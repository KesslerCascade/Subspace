#pragma once

#include "backup/backup.h"
#include "backup/backuplist.h"

enum RestoreResult {
    RESTORE_Done,
    RESTORE_Playing,    // FTL is running
    RESTORE_NoSaves,    // where FTL keeps its files isn't known
    RESTORE_Damaged,    // what is in the backup
    RESTORE_NotKept,    // what is there now couldn't be backed up
    RESTORE_Taken,      // there are saves already where these should go
    RESTORE_Failed,     // the files or the database couldn't be written
};

// Runs something on the queue for backups, before the runs that aren't written yet. All of these need
// that, except for restorePlaying.
bool restoreQueue(Backup* backup, closure cls);

// Finds out what there is to restore
BackupList* restoreList(Backup* backup);

// Puts the profile, the saved game, or both back in place of those that are there now, which are backed up
// first. The run gets its history back too if it's gone.
// @return RestoreResult
int32 restoreState(Backup* backup, BackupState* state, bool profile, bool run);

// Puts runs back into the history
// @param count Receives how many
// @return RestoreResult
int32 restoreRuns(Backup* backup, sa_BackupRun runs, _Out_ int32* count);

// Takes the saved game out of a state, for practice mode
// @param path Receives where it is
bool restoreForPractice(Backup* backup, BackupState* state, _Inout_ string* path);

// Gets where FTL has its files; empty if that isn't known. Any thread may ask.
void restoreSavesFolder(Backup* backup, _Inout_ string* out);

// Copies FTL's files to another folder, and has FTL use it from then on. The old ones stay where they are.
// @param to The folder, or empty for Subspace's own
// @return RestoreResult
int32 restoreMoveSaves(Backup* backup, _In_opt_ strref to);

// Whether FTL is running, with Subspace or without
bool restorePlaying(Subspace* ss);

// After a look at FTL's files: finds the last state of the run if its saved game is gone
// @param crashed Whether FTL has just ended while it was played
void restoreFindLost(Backup* backup, GameInst* inst, bool crashed);
