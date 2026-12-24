#pragma once

#include "hook/module.h"
#include "loader/loader.h"

// Virtual functions can be found by the name of their class, which is part of the type information
// that GCC generates. The names are mangled: the length of the name and then the name itself, i.e.
// "8StoreBox".

// Appends the functions in the virtual table of a class, in order. For a class with several base
// classes that is only the primary table.
bool vtableFunctions(addr_t base, const char* classname, sa_uintptr* out);

// Finds the function with which a class overrides a virtual function of a base class. Returns 0 if
// there is none.
addr_t vtableOverride(addr_t base, const char* classname, const char* basename, addr_t basefunc);
