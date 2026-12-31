#pragma once

#include <cx/container.h>
#include <cxui.h>
#include "subspace.h"

/// Lets the user change the category and notes of a run, and delete its combat log. With several
/// runs, all of them get the category, and there are no notes.
/// @return true if anything was changed
bool editRunDialog(Subspace* ss, CxUiWindow* parent, sa_int64 runids);
