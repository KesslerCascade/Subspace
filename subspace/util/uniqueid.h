#pragma once

#include "subspace.h"

// Ids that mean the same thing on every computer. They are SUIDs in text form, 26 characters that sort
// by time, and are safe as file names.

typedef enum UniqueIdKind {
    UNIQUEID_Run     = 1,
    UNIQUEID_Install = 2,
    UNIQUEID_State   = 3,   // of the profile and the run, in a backup
    UNIQUEID_Copy    = 4,   // of the whole database
    UNIQUEID_Reset   = 100  // of a streak
} UniqueIdKind;

// Makes a new id. It has a random number where a SUID can have the computer.
void uniqueidNew(_Inout_ string* out, UniqueIdKind kind);

// Whether a text is one of these ids
bool uniqueidIs(_In_opt_ strref text);

// Calculates the id of a run that was recorded without one, so that all copies of its database agree.
// @param nth Tells apart runs that are otherwise the same, starting at 0
void uniqueidForRun(_Inout_ string* out, int64 start, int32 seed, _In_opt_ strref shiptype,
                    int32 difficulty, int32 nth);

// Calculates the id of a run that was continued in two places, for the one that can't keep it.
// @param install The installation where it was continued
void uniqueidForFork(_Inout_ string* out, strref run, strref install);

// Gets the id of this installation. A copy of its directory, or the same directory on another computer,
// has another one.
void uniqueidInstall(_Inout_ string* out, Subspace* ss);
