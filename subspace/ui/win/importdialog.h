#pragma once

#include <cxui.h>
#include "subspace.h"

// Asks for the folder of another copy of Subspace, and takes over what is there
// @param all The settings, mods, and FTL's saved games too. Subspace starts again after that.
void importFrom(Subspace* ss, CxUiWindow* parent, bool all);
