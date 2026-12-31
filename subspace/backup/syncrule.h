#pragma once

#include <stdbool.h>
#include <stdint.h>

// Which of the states that several computers have left is the newest. Clocks can't tell, so each state has a
// counter for every computer that had a part in it. One that is at least as high in all of them has everything
// that is in the other. If each is higher somewhere, both were played from the same point.
//
// This depends on nothing else, so that it can be tried with all kinds of histories.

typedef enum SyncChoice {
    SYNC_Keep,   // there's nothing newer
    SYNC_Take,   // one is newer than all others, and nothing here is lost with it
    SYNC_Ask,    // only the user can tell
} SyncChoice;

// Whether a state has everything that another has
bool syncCovers(const int64_t* parts, const int64_t* other, int computers);

// Raises the counters to those of another state
void syncMerge(int64_t* parts, const int64_t* other, int computers);

// Decides what to continue with
// @param parts The counters of all states, one after the other. The first is the last one that this computer had
//              a part in or took. It gets those of others with the same files.
// @param same Whether the files of a state are the ones that are here now
// @param changed Whether the files here aren't those of the first state anymore
// @param pick Receives which states to choose from, or the only one to take. The first stands for what is here.
SyncChoice syncChoose(int64_t* parts, int states, int computers, const bool* same, bool changed, bool* pick);
