#pragma once

#include "backup/sync.h"
#include "subspace.h"

// Asks which of several states to continue with
// @return Its index, or -1 for none
int32 chooseState(Subspace* ss, SyncLook* look);
