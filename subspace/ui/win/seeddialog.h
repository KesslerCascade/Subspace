#pragma once

#include <cxui.h>
#include "subspace.h"

/// Asks which seed new runs have, and sets it
void changeSeed(Subspace* ss, CxUiWindow* parent);

/// The same, but the dialog shows this seed at first
/// @param seed 0 for a random one
void changeSeedTo(Subspace* ss, CxUiWindow* parent, int32 seed, bool stable);
