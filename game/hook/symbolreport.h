#pragma once

#include "loader/loader.h"

typedef struct ControlState ControlState;
typedef struct Symbol Symbol;

typedef struct SymbolListEntry {
    const char* id;   // the name used with SYM()
    Symbol* sym;
} SymbolListEntry;

// Every symbol that is defined, terminated by an empty entry.
// Generated at build time by cmake/symbollist.cmake.
extern SymbolListEntry symbolList[];

// Values in the "traces" field that aren't an address
#define SYMREPORT_NOMATCH  0xfffffffeu   // the trace didn't match anything
#define SYMREPORT_NOOUTPUT 0xffffffffu   // the trace doesn't output the symbol that uses it

// Resolves every symbol and returns how many there are.
int symbolResolveAll(addr_t base);

// Resolves every symbol and sends where it was found, to check traces against a known version.
// Must be called before anything is patched.
//
// Sends one Symbols message with the load address and the number of symbols, then a Symbol message
// for each:
//    id      the name used with SYM()
//    name    the descriptive name
//    addr    the address or offset, absent if it can't be resolved
//    export  the C++ name it is exported as, if known
//    traces  what each of its traces finds on its own, in order, if it has any
void symbolReport(ControlState* cs, addr_t base);
