#pragma once

#include <cx/container.h>
#include <cx/string.h>
#include "gamemgr/gamefinder.h"

/// Where FTL's program is in the folder that a store installs
#ifdef _PLATFORM_WIN
#define FTL_PROGRAM FTL_FILENAME
#else
#define FTL_PROGRAM _S"data/FTL.amd64"
#endif

/// What was found so far
typedef struct Finder {
    sa_string* exes;
    sa_string* stores;
} Finder;

void finderCleanPath(_Inout_ string* path, _In_opt_ strref in);

/// Adds the copy in a folder, if there is one that isn't known yet
void finderAddDir(_Inout_ Finder* f, _In_opt_ strref dir, _In_opt_ strref store);
void finderAddDirIn(_Inout_ Finder* f, _In_opt_ strref parent, _In_opt_ strref dir,
                    _In_opt_ strref store);

/// Adds the copies in all libraries of Steam
/// @param root Where Steam itself is
void finderAddSteam(_Inout_ Finder* f, _In_opt_ strref root);
