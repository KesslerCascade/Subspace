#pragma once

#include <cx/string.h>
#include "process.h"

/// Starts FTL with Subspace in it
/// @param gamepath Subspace's part that goes into the game
/// @param ftlexe FTL's own program
/// @param port Where the control server listens
/// @param cookie What the game says it is when it connects
/// @return NULL if it can't be started
ProcessHandle gameStart(_In_opt_ strref gamepath, _In_opt_ strref ftlexe, int32 port, uint32 cookie);
