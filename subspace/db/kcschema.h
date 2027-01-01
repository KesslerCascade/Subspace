#pragma once

#include <stdbool.h>

// Tables that only this branch has. They have a version number of their own, so that whatever the main
// branch does with its tables doesn't get in the way.
//
//   kc_state    small things that belong to no run, by name: see run/streak.h
//   kc_resets   when a streak was started over without a loss. One that was undone stays, but isn't active
//   kc_runs     what is known about a run from elsewhere: the value of its free items, and the weapons it
//               ended with, by FTL's names with commas between them
//
// The first two are the same on every computer that syncs. Each row has the time of its last change.

#define KC_CURRENT_SCHEMA_VER 1

typedef struct sqlite3 sqlite3;

/// Makes the tables that aren't there yet
bool kcEnsureSchema(sqlite3* db);
