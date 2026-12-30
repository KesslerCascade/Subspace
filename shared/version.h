#pragma once

#define STRINGIFY1(x)     #x
#define VERSION_TO_STR(x) STRINGIFY1(x)

#define SUBSPACE_MAJOR  0
#define SUBSPACE_MINOR  17
#define SUBSPACE_PATCH  0       // not shown while it's 0
#define SUBSPACE_SERIES "alpha" // "alpha", "beta" and so on, or "" for a final release

#define SUBSPACE_MAJOR_STRING VERSION_TO_STR(SUBSPACE_MAJOR)
#define SUBSPACE_MINOR_STRING VERSION_TO_STR(SUBSPACE_MINOR)
#define SUBSPACE_PATCH_STRING VERSION_TO_STR(SUBSPACE_PATCH)

#if SUBSPACE_PATCH
#define SUBSPACE_NUMBER SUBSPACE_MAJOR_STRING "." SUBSPACE_MINOR_STRING "." SUBSPACE_PATCH_STRING
#else
#define SUBSPACE_NUMBER SUBSPACE_MAJOR_STRING "." SUBSPACE_MINOR_STRING
#endif

extern const int subspace_version_maj;
extern const int subspace_version_min;
extern const int subspace_version_patch;
extern const char* subspace_version_series;
extern const char* subspace_version_str;
