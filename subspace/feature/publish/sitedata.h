#pragma once

#include "subspace.h"

// The numbers that the website is made from, and FTL's pictures of what is in them. The site calculates
// everything from one record per run.
//
// It is public, so the names of computers and crew, folders, seeds, the time of day, unfinished runs, and runs
// of other categories aren't in it.

/// Goes up when the pages have to change to read it
#define SITEDATA_VERSION 1

#define SITEDATA_FILE _S "data.js"
#define SITEDATA_PICTURES _S "img"

/// Writes the file with the numbers, and the pictures that aren't there yet
/// @param data FTL's data, which has to be available
/// @param dir A folder of the native filesystem
/// @return the number of runs, or -1
int32 siteDataWrite(Subspace* ss, GameData* data, strref dir);
