#pragma once

#include "run/runinfo.h"

// Texts about a run. Hold its lock, if it is given.

/// The type of ship
void runTextShip(string* out, Subspace* ss, RunInfo* run);
/// The sector it's in, or ended in
void runTextSector(string* out, Subspace* ss, GameData* data, RunInfo* run);
strref runTextDifficulty(Subspace* ss, RunInfo* run);
/// The seed, and whether it has Advanced Edition if that is known
void runTextSeed(string* out, Subspace* ss, RunInfo* run);
/// How it ended; empty for a run in progress
strref runTextResult(Subspace* ss, RunInfo* run);
/// The same for a list of runs
strref runTextResultInList(Subspace* ss, int32 result);
strref runTextShipOf(Subspace* ss, strref shiptype);
/// A time in the user's time zone, to the minute
void runTextTime(string* out, Subspace* ss, int64 time);
