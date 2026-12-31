#pragma once

#include "subspace.h"

/// With this folder beside the program, Subspace is portable and saves everything there
#define PORTABLE_FOLDER _S"subspace-data"

/// The AppImage that this program is in
/// @param out Its path, which is left alone if there is none
/// @return false if it isn't in one, also if another AppImage started it
bool appImagePath(_Inout_ string* out, _In_opt_ strref installdir);
