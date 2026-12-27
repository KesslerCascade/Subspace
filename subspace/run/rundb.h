#pragma once

#include "subspace.h"
#include "run/runinfo.h"

bool rundbSetAbandoned(Subspace* ss, int64 runid);
// Whether anything is in the combat log of the run
bool rundbHasCombat(Subspace* ss, int64 runid);
bool rundbDelete(Subspace* ss, int64 runid);
