#include "version.h"

const int subspace_version_maj      = SUBSPACE_MAJOR;
const int subspace_version_min      = SUBSPACE_MINOR;
const int subspace_version_patch    = SUBSPACE_PATCH;
const char* subspace_version_series = SUBSPACE_SERIES;
#ifdef SUBSPACE_RELEASE
const char* subspace_version_str = sizeof(SUBSPACE_SERIES) > 1 ?
    SUBSPACE_NUMBER "-" SUBSPACE_SERIES :
    SUBSPACE_NUMBER;
#else
const char* subspace_version_str = "Dev Snapshot";
#endif
