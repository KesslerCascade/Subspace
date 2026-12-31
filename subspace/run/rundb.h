#pragma once

#include "subspace.h"
#include "run/runinfo.h"

bool rundbSetAbandoned(Subspace* ss, int64 runid);
// Whether anything is in the combat log of the run
bool rundbHasCombat(Subspace* ss, int64 runid);
bool rundbDelete(Subspace* ss, int64 runid);
// The same for one that was deleted on another computer, which doesn't have to be told
bool rundbRemove(Subspace* ss, int64 runid);

// Where in a run a saved game was written
typedef struct SavedRun {
    int64 runid;
    bool active;        // the run hasn't ended, and is still at that beacon
    int64 savepoint;
    int64 before;       // what happened later isn't in the saved game
} SavedRun;

// Finds the run that a saved game is from, by the number of beacons and the time it was written
// @param run Has the seed, stableid, ship, and difficulty of the saved game
// @return false if there is none that was at that beacon at that time
bool rundbFindSaved(Subspace* ss, _Out_ SavedRun* out, RunInfo* run, int beacons, int64 savetime);

// Makes a new run from what happened in another one until the game was saved
// @return its runid, or -1 if that failed
int64 rundbCopy(Subspace* ss, const SavedRun* from, int beacons);
