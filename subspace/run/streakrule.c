#include "streakrule.h"
#include <string.h>

// in the order of the hangar
const StreakShip streakShips[STREAK_SHIPS] = {
    { "PLAYER_SHIP_HARD", "Kestrel-A" },      { "PLAYER_SHIP_HARD_2", "Kestrel-B" },
    { "PLAYER_SHIP_HARD_3", "Kestrel-C" },    { "PLAYER_SHIP_CIRCLE", "Engi-A" },
    { "PLAYER_SHIP_CIRCLE_2", "Engi-B" },     { "PLAYER_SHIP_CIRCLE_3", "Engi-C" },
    { "PLAYER_SHIP_FED", "Fed-A" },           { "PLAYER_SHIP_FED_2", "Fed-B" },
    { "PLAYER_SHIP_FED_3", "Fed-C" },         { "PLAYER_SHIP_ENERGY", "Zoltan-A" },
    { "PLAYER_SHIP_ENERGY_2", "Zoltan-B" },   { "PLAYER_SHIP_ENERGY_3", "Zoltan-C" },
    { "PLAYER_SHIP_STEALTH", "Stealth-A" },   { "PLAYER_SHIP_STEALTH_2", "Stealth-B" },
    { "PLAYER_SHIP_STEALTH_3", "Stealth-C" }, { "PLAYER_SHIP_ROCK", "Rock-A" },
    { "PLAYER_SHIP_ROCK_2", "Rock-B" },       { "PLAYER_SHIP_ROCK_3", "Rock-C" },
    { "PLAYER_SHIP_JELLY", "Slug-A" },        { "PLAYER_SHIP_JELLY_2", "Slug-B" },
    { "PLAYER_SHIP_JELLY_3", "Slug-C" },      { "PLAYER_SHIP_MANTIS", "Mantis-A" },
    { "PLAYER_SHIP_MANTIS_2", "Mantis-B" },   { "PLAYER_SHIP_MANTIS_3", "Mantis-C" },
    { "PLAYER_SHIP_ANAEROBIC", "Lanius-A" },  { "PLAYER_SHIP_ANAEROBIC_2", "Lanius-B" },
    { "PLAYER_SHIP_CRYSTAL", "Crystal-A" },   { "PLAYER_SHIP_CRYSTAL_2", "Crystal-B" },
};

int streakFindShip(const char* id)
{
    for (int i = 0; id && i < STREAK_SHIPS; i++) {
        if (!strcmp(id, streakShips[i].id))
            return i;
    }
    return -1;
}

static void newCycle(StreakCount* out, int cycle)
{
    out->cycle = cycle;
    out->done  = 0;
    memset(out->won, 0, sizeof(out->won));
}

static void endStreak(StreakCount* out, bool reset)
{
    // a loss right after another one doesn't end anything
    if (out->current > 0) {
        out->previous = out->current;
        out->wasreset = reset;
    }
    out->current = 0;
    newCycle(out, 1);
}

void streakCount(StreakCount* out, const StreakRun* runs, int nruns, const int64_t* resets, int nresets)
{
    int reset = 0;
    memset(out, 0, sizeof(*out));
    out->cycle   = 1;
    out->playing = -1;

    for (int i = 0; i < nruns; i++) {
        const StreakRun* run = &runs[i];
        int ship             = run->ship >= 0 && run->ship < STREAK_SHIPS ? run->ship : -1;

        for (; reset < nresets && resets[reset] < run->start; reset++) endStreak(out, true);

        if (run->outcome == STREAK_Playing) {
            if (i == nruns - 1)
                out->playing = i;
            continue;
        }

        out->total++;
        if (ship >= 0)
            out->shipruns[ship]++;
        if (run->outcome == STREAK_Lost) {
            endStreak(out, false);
            continue;
        }

        out->wins++;
        out->current++;
        if (out->current > out->longest)
            out->longest = out->current;
        if (ship >= 0) {
            out->shipwins[ship]++;
            if (!out->won[ship]) {
                out->won[ship] = true;
                out->done++;
            }
            if (out->done == STREAK_SHIPS)
                newCycle(out, out->cycle + 1);
        }
    }

    out->fresh = reset < nresets;
    for (; reset < nresets; reset++) endStreak(out, true);
}

bool streakOverplayed(const StreakCount* count, int ship)
{
    // compared with the average, without fractions
    int all = 0, runs = count->shipruns[ship] * STREAK_SHIPS;
    for (int i = 0; i < STREAK_SHIPS; i++) all += count->shipruns[i];
    return runs * 5 >= all * 6 && runs >= all + 3 * STREAK_SHIPS;
}

int streakPick(const StreakCount* count, int playing, bool fair, StreakRandom random, int* passed)
{
    int left[STREAK_SHIPS], n = 0;
    *passed = -1;
    for (int i = 0; i < STREAK_SHIPS; i++) {
        if (!count->won[i] && i != playing)
            left[n++] = i;
    }
    if (n == 0)
        return -1;

    int ship = left[random((uint32_t)n)];
    if (fair && n * 2 >= STREAK_SHIPS && streakOverplayed(count, ship)) {
        *passed = ship;
        ship    = left[random((uint32_t)n)];
    }
    return ship;
}
