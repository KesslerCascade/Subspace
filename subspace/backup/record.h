#pragma once

#include <cx/buffer.h>
#include <cx/container.h>
#include <cx/string.h>
#include "subspace.h"

typedef struct sqlite3 sqlite3;
typedef struct BackupRun BackupRun;

// Goes up when the print of a run is made of something else
#define RECORD_PRINTS 3

// A run in the database, and what tells whether it changed since it was last backed up
typedef struct RunPrint {
    int64 runid;
    string uid;
    string print;
} RunPrint;
saDeclare(RunPrint);

// A connection of its own to the run database, only to read from it. NULL if that failed.
sqlite3* recordOpenDb(Subspace* ss);

// Gets all runs that have an id
bool recordList(_Inout_ sa_RunPrint* out, sqlite3* db);
void recordListDestroy(_Inout_ sa_RunPrint* list);

// Whether the database has a run at this moment. The list may be older.
bool recordExists(sqlite3* db, strref uid);

// Makes a database with only one run in it, which has the same tables as ours
// @param rows Receives how many rows the run has; each entry of the combat log counts as one
bool recordBuild(_Inout_ Buffer* out, _Out_ int64* rows, Subspace* ss, int64 runid);

// The same from another database that recordOpenOther has opened, by the path of its file
bool recordBuildFrom(_Inout_ Buffer* out, _Out_ int64* rows, strref path, int64 runid);

// Opens a copy of a database that another Subspace has made, and gives it the tables that ours has
// @param newer Receives whether it's from a newer version, so that nothing can be read
sqlite3* recordOpenOther(strref path, _Out_ bool* newer);

// Copies the whole database to a new file, and checks the copy
bool recordCopyDb(Subspace* ss, strref path);

// What a run was, as its record says
// @return false if it isn't a record, or if a newer version of Subspace has made it
bool recordDescribe(_Inout_ BackupRun* out, Buffer data);

// Puts a run back into the database, from what recordBuild made. An older version may have done that.
// @param runid The run that it replaces, or 0. A category or notes that were set later there stay.
// @param uid The id that it gets, if that may be another
// @param own Whether it was made here, so that the run has the folder that it says
// @return Its number, or 0 if that failed
int64 recordImport(Subspace* ss, Buffer data, int64 runid, _In_opt_ strref uid, bool own);

// Gets the folder in runs that a run has on this computer
// @param wanted What to call it if it has none yet; it gets another name if that one is taken
// @return false if there is none, or if it can't be used as the name of a folder
bool recordFolder(_Inout_ string* out, Subspace* ss, int64 runid, _In_opt_ strref wanted);

// Takes over the category and the notes from another record of the same run, each if it was set later there
// @param changed Receives whether that was so
bool recordMergeEdits(_Inout_ Buffer* data, Buffer from, _Out_ bool* changed);
// The same for a run in the database
bool recordTakeEdits(Subspace* ss, int64 runid, Buffer from, _Out_ bool* changed);

// Whether a run continues where another one ends, by their logs
bool recordContinues(Buffer data, Buffer from);
// Gives a run another id, as one that comes from the one it had
bool recordRename(Subspace* ss, int64 runid, strref uid);
int64 recordFind(sqlite3* db, strref uid);   // its number, or 0
void recordGetFolder(_Inout_ string* out, sqlite3* db, int64 runid);   // what its row says
