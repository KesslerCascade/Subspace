#pragma once

#include <stdbool.h>
#include <stdint.h>

// How streaks and cycles are counted, and how the next ship is picked. Nothing here needs the rest of
// Subspace, so that it can be tested by itself.
//
// A victory adds to the streak, and a defeat or an abandoned run ends it. A cycle is a victory with each of
// the ships. It ends with the streak, or when all of them have won, which starts the next one while the
// streak goes on. A victory with a ship that has already won in this cycle counts only for the streak.
// A reset ends both, but isn't a loss.

#define STREAK_SHIPS 28

typedef struct StreakShip {
    const char* id;      ///< FTL's internal name
    const char* label;   ///< such as Slug-A
} StreakShip;

extern const StreakShip streakShips[STREAK_SHIPS];

/// Finds a ship by FTL's internal name
/// @return its place in streakShips, or -1
int streakFindShip(const char* id);

typedef enum StreakOutcome {
    STREAK_Playing,   ///< not over yet; ignored unless it's the last one
    STREAK_Won,
    STREAK_Lost,
} StreakOutcome;

typedef struct StreakRun {
    int ship;   ///< in streakShips, or -1 for one that isn't there
    StreakOutcome outcome;
    int64_t start;
} StreakRun;

typedef struct StreakCount {
    int current;
    int longest;              ///< ever, the current one included
    int previous;             ///< the one before the current one
    bool wasreset;            ///< that one ended with a reset
    bool fresh;               ///< nothing was played since the last reset
    int cycle;                ///< number of the cycle in this streak, from 1
    int done;                 ///< how many ships have won in it
    bool won[STREAK_SHIPS];   ///< which
    int playing;              ///< the run that isn't over yet, or -1

    int total;                ///< all runs that are over, and how many of them were won
    int wins;
    int shipruns[STREAK_SHIPS];
    int shipwins[STREAK_SHIPS];
} StreakCount;

/// @param runs In the order they were started
/// @param resets The times of those that are active, in ascending order
void streakCount(StreakCount* out, const StreakRun* runs, int nruns, const int64_t* resets, int nresets);

/// @return a number from 0 to bound - 1, all equally likely
typedef uint32_t (*StreakRandom)(uint32_t bound);

/// Picks one of the ships that haven't won in this cycle, all with the same chance.
/// @param playing The ship of the run that isn't over yet, which isn't picked, or -1
/// @param fair Picks once more if it's one that was already played a lot more than the others, unless
///             the cycle is more than half over
/// @param passed Receives the ship that it was the first time, or -1
/// @return the ship, or -1 if there is none
int streakPick(const StreakCount* count, int playing, bool fair, StreakRandom random, int* passed);

/// Whether a ship was already played a lot more than the others: by a fifth, and by 3 runs at least
bool streakOverplayed(const StreakCount* count, int ship);
