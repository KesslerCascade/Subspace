#pragma once
#include "codegen/codegen.h"

// Memory for generated code. It is in the low 2 GB, as all of FTL is, so that FTL's 32-bit relative
// calls can reach it. Holds a lock between Reserve and Complete.
uint8_t* cgReserve(size_t maxsize);
bool cgComplete(size_t actualsize);
