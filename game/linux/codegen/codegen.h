#pragma once
#include <cx/cx.h>
#include <stdint.h>

#include "codegen/funcinfo.h"

typedef uintptr_t addr_t;

// Creates a function that takes the arguments in the order in which our code declares them and calls
// the one at addr. It is the function itself if there is nothing to adapt.
void* wrapCreate(addr_t addr, const FuncInfo* fi);

// Creates a function that can stand in for the one at addr: it calls pre, addr, and post.
void* hookCreate(addr_t addr, const FuncInfo* fi, void* pre, void* post);

// Memory for a variable that FTL's code can refer to, which has to be in the low 2 GB. Never freed.
void* cgAllocData(size_t size);

// Creates a function that can stand in for one of FTL's and calls replacement instead.
void* replacementCreate(const FuncInfo* fi, void* replacement);
