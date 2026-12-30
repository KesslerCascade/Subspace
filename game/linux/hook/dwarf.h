#pragma once

#include <stdbool.h>
#include <stdint.h>

// Finds the offset of a member in a class by the debugging information of the program. The member
// may be in one of the base classes, a member of a member ("starMap.worldLevel"), or an entry of an
// array ("preLoadProgress[1]").
bool dwarfMember(const char* classname, const char* member, uintptr_t* out);

// Frees what was read
void dwarfCleanup(void);
