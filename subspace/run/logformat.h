#pragma once

#include <cx/container.h>
#include <cx/string.h>
#include "logentspec.h"
#include "run/runinfo.h"

// How entries of the run log and the combat log look in files, both exported and written while playing.
// Everything here appends to out, whole lines, and names things the way FTL does in any language.

// Goes up when something that reads the files would have to change
#define LOGFORMAT_VERSION 1

typedef struct LogRow {
    LogEntSpec* spec;
    int64 time;
    int64 sectorpoint;
    int64 savepoint;
    float64 gametime;
    int32 fight;       // 0 if it isn't part of one
    stvar* params;     // as many as the spec has
} LogRow;

// Makes a file name, without the extension, out of what the user typed as the name of the live log
void logCustomName(string* name, strref typed);

// Adds the run as a JSON object, without a line break
// @param line Make it a line of a live log, which has it among the entries
void logRunJson(string* out, RunInfo* run, bool line);

// Adds an entry as a JSON object, without a line break
void logRowJson(string* out, const LogRow* row);

// Gets the names of the columns after the fixed ones: every parameter the entries of these logs have
void logCsvColumns(sa_string* columns, bool runlog, bool combat);

// Adds what a file begins with: the mark of UTF-8, without which spreadsheets don't know it, and the
// line with the names of the columns
void logCsvStart(string* out, sa_string columns);

// Adds an entry as a line
void logRowCsv(string* out, sa_string columns, const LogRow* row);
