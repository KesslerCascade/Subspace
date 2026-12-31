#pragma once

#include <cx/container.h>
#include "subspace.h"

// What the user changes about runs that are in the database. A run that is shown or being played
// changes along with it.

/// Puts runs in a category
/// @param category Its name, or empty for none
bool runeditSetCategory(Subspace* ss, sa_int64 runids, _In_opt_ strref category);

/// Gets the category that runs are in
/// @return false if they aren't all in the same
bool runeditGetCategory(_Inout_ string* out, Subspace* ss, sa_int64 runids);

bool runeditSetNotes(Subspace* ss, int64 runid, _In_opt_ strref notes);

/// Counts the entries in the combat logs of runs, and about how many bytes they take
void runeditCombatSize(_Out_ int64* count, _Out_ int64* size, Subspace* ss, sa_int64 runids);

/// Deletes the combat logs of runs, and nothing else about them
bool runeditDeleteCombat(Subspace* ss, sa_int64 runids);

/// Gets the category and notes of the run that is shown, and the one being played, from the database
void runeditRefresh(Subspace* ss);

/// The run the game is in, or -1. More may be added to it at any time.
int64 runeditActive(Subspace* ss);
