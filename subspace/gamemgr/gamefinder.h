#pragma once

#include <cx/container.h>
#include <cx/string.h>

#ifdef _PLATFORM_WIN
#define FTL_FILENAME _S"FTLGame.exe"
#define FTL_FILTER   _S"*.exe"
#else
#define FTL_FILENAME _S"FTL.amd64"
#define FTL_FILTER   FTL_FILENAME
#endif

/// Looks for copies of FTL in the places where stores and installers put them. Takes a moment, so
/// don't call it on the UI thread.
/// @param exes Receives the full path of each FTL_FILENAME, the likeliest first; an initialized
/// string array
/// @param stores Receives the name of the store each came from, or an empty string; as many as exes
void gameFind(_Inout_ sa_string* exes, _Inout_ sa_string* stores);

/// Gets the path of a copy of FTL that is running without Subspace
/// @return false if there is none, or its path can't be read
bool gameFindRunning(_Inout_ string* exe);

// Text that changes when the file does
void gameStamp(_Inout_ string* out, _In_opt_ strref exe);
