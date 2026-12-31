#pragma once

#include <cx/container.h>
#include <cx/string.h>

// Which backups are kept, by when they were made. Nothing here touches a file.

// All states of the last two days, then the last one of each day for a month, then of each month
// @param times In ascending order
// @param keep Receives whether to keep each of them
void retainStates(_In_reads_(count) const int64* times, _Out_writes_(count) bool* keep, int32 count,
                  int64 now);

// Three whole copies: the latest, one that is at least a month old, and the first one after that
void retainCopies(_In_reads_(count) const int64* times, _Out_writes_(count) bool* keep, int32 count,
                  int64 now);
