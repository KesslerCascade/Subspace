#include "syncrule.h"

bool syncCovers(const int64_t* parts, const int64_t* other, int computers)
{
    for (int i = 0; i < computers; i++) {
        if (parts[i] < other[i])
            return false;
    }
    return true;
}

void syncMerge(int64_t* parts, const int64_t* other, int computers)
{
    for (int i = 0; i < computers; i++) {
        if (parts[i] < other[i])
            parts[i] = other[i];
    }
}

SyncChoice syncChoose(int64_t* parts, int states, int computers, const bool* same, bool changed, bool* pick)
{
    // what is already here, whoever has played it
    for (int i = 1; i < states; i++) {
        if (same[i]) {
            // one from before is no news: the files here were changed back to it
            if (!syncCovers(parts, parts + i * computers, computers))
                changed = false;
            syncMerge(parts, parts + i * computers, computers);
        }
    }

    // only those count that no other has everything of
    int count = 0, last = 0;
    for (int i = 1; i < states; i++) {
        const int64_t* mine = parts + i * computers;
        pick[i]             = !syncCovers(parts, mine, computers);
        for (int j = 1; pick[i] && j < states; j++) {
            const int64_t* other = parts + j * computers;
            if (i != j && syncCovers(other, mine, computers) && (j < i || !syncCovers(mine, other, computers)))
                pick[i] = false;
        }
        if (pick[i]) {
            count++;
            last = i;
        }
    }

    // what is here is one of them if it has something that one of the others doesn't
    pick[0] = changed;
    for (int i = 1; i < states; i++) {
        if (pick[i] && !syncCovers(parts + i * computers, parts, computers))
            pick[0] = true;
    }

    if (count == 0)
        return SYNC_Keep;
    return count == 1 && !pick[0] && last > 0 ? SYNC_Take : SYNC_Ask;
}
