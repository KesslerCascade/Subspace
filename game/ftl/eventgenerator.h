#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

extern DisasmTrace EventGenerator_GetBaseEvent_trace;

// FTL functions & wrappers below

// The event is made with this seed, or from where the generator is if it is -1
typedef LocationEvent* (*FUNCTYPE(EventGenerator_GetBaseEvent))(EventGenerator* self,
                                                                basic_string* name, int worldLevel,
                                                                bool isUnique, int seed);
DECLFUNC(EventGenerator_GetBaseEvent);
