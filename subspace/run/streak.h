#pragma once

#include <cx/container.h>
#include <cx/string.h>
#include "run/streakrule.h"
#include "subspace.h"

// Streaks, from the runs in the database. Those that count are in a category of their own. What belongs to
// no run is kept in tables that are the same on all computers that sync (see db/kcschema.h).

/// Gets the category of the runs that count
void streakCategory(_Inout_ string* out, Subspace* ss);

/// Counts them all. The run that isn't over yet, if there is one, goes in run, or else that gets ship -1.
/// @param runid Receives the number of that run, or -1
bool streakGet(_Out_ StreakCount* out, _Out_ StreakRun* run, _Out_ int64* runid, Subspace* ss);

/// Lists the runs that count and are over, in the order they were started
void streakListRuns(_Out_ sa_int64* out, Subspace* ss);

/// Lists the times of the resets that are active, the oldest first
void streakListResets(_Out_ sa_int64* out, Subspace* ss);

/// Whether new runs count
bool streakMode(Subspace* ss);
void streakSetMode(Subspace* ss, bool on);

/// The ship that was picked for the next run, or -1
int32 streakOnDeck(Subspace* ss);
void streakSetOnDeck(Subspace* ss, int32 ship);

/// The title of the website, the default one if none is chosen
#define STREAK_SITE_TITLE _S"FTL runs"
void streakSiteTitle(_Inout_ string* out, Subspace* ss);
/// @param title Empty for the default one
void streakSetSiteTitle(Subspace* ss, _In_opt_ strref title);

/// Picks a ship for the next run
/// @param passed Receives the ship that it was the first time, if it was picked again, or -1
/// @return the ship, which is on deck then, or -1 if there is none
int32 streakPickNext(Subspace* ss, bool fair, _Out_ int32* passed);

/// Starts over without a loss. Runs from now on count.
bool streakReset(Subspace* ss);

/// When the last reset that is active was, or 0
int64 streakLastReset(Subspace* ss);

/// Undoes that one
bool streakUndoReset(Subspace* ss);

/// The category that a new run gets for counting, or nothing if it doesn't
/// @param seed A seed that the user has chosen never counts
bool streakTakesRun(_Inout_ string* category, Subspace* ss, int32 seed);

/// Called when a run that counts was started, which takes its ship from the deck
void streakRunStarted(Subspace* ss, _In_opt_ strref shiptype);

/// Called when a run that was recorded is over
void streakRunFinished(Subspace* ss, _In_opt_ strref category);

/// Called after any of it has changed, here or on another computer
void streakChanged(Subspace* ss);
