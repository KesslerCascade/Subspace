#include "retention.h"
#include <cx/time.h>
#include "subspace.h"

#define DAY   timeS(24 * 60 * 60)
#define ALL   (2 * DAY)
#define DAILY (30 * DAY)

// A number that is the same for all times of one of the user's days, or one month if they are that old
static int32 period(int64 time, int64 now)
{
    TimeParts tp;
    timeDecompose(&tp, toLocalTime(time));
    int32 month = tp.year * 12 + tp.month;
    return now - time < DAILY ? month * 32 + tp.day : -month;
}

void retainStates(_In_reads_(count) const int64* times, _Out_writes_(count) bool* keep, int32 count,
                  int64 now)
{
    for (int32 i = 0; i < count; i++) {
        keep[i] = i == count - 1 || now - times[i] < ALL ||
            period(times[i], now) != period(times[i + 1], now);
    }
}

void retainCopies(_In_reads_(count) const int64* times, _Out_writes_(count) bool* keep, int32 count,
                  int64 now)
{
    int32 old = -1;
    for (int32 i = 0; i < count; i++) {
        if (now - times[i] >= DAILY)
            old = i;
    }
    for (int32 i = 0; i < count; i++) keep[i] = i == old || i == old + 1 || i == count - 1;
}
