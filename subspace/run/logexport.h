#pragma once

#include "subspace.h"

typedef struct LogExportDesc {
    int64 runid;
    bool csv;      // JSON otherwise
    bool runlog;   // what is in it
    bool combat;
} LogExportDesc;

// Writes the logs of a run to a file of the native filesystem, in the order things happened. If that
// fails, the file is deleted.
// @return the number of entries written, or -1
int32 logExport(Subspace* ss, const LogExportDesc* desc, strref path);
