#pragma once

#include "subspace.h"

/// Where the downloaded program goes, for the system to run
#if defined(_PLATFORM_WIN)
#define UPDATE_PROGRAM _S"/cache/update/Subspace-Setup.exe"
#else
#define UPDATE_PROGRAM _S"/cache/update/Subspace.AppImage"
#endif

/// Whether this copy of Subspace is one that an update can replace, and not a development tree
bool updateCanRun(Subspace* ss);

/// Starts the downloaded program, which waits for this one to exit, replaces it and starts it again
bool updateRun(Subspace* ss);

/// Removes the downloaded program
/// @return false if it's still running
bool updateCleanup(Subspace* ss);
