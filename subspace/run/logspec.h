#pragma once

#include <cx/cx.h>
#include <cx/stype/stvar.h>
#include "logentspec.h"

// An entry of the combat log. The strings in it belong to the message it came in.
typedef struct CombatEnt {
    LogEntSpec* spec;
    float64 gametime;
    stvar params[LOG_MAX_PARAMS];
} CombatEnt;

// Finds the spec of an entry by its id, for both logs. NULL if there is none.
_Ret_maybenull_ LogEntSpec* logSpecFind(_In_opt_ strref id);

// Gets the specs of both logs, those of the run log first
LogEntSpec** logSpecList(_Out_ int32* count);
