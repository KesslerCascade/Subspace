#pragma once

#include "subspace.h"

/// The AppImage that this program is in
/// @param out Its path, which is left alone if there is none
/// @return false if it isn't in one, also if another AppImage started it
bool appImagePath(_Inout_ string* out, _In_opt_ strref installdir);
