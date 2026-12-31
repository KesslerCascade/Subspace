#pragma once

#include <stdbool.h>
#include <stdint.h>

// How a function takes its arguments, to construct wrappers and hooks.
//
// The arguments are listed in the order in which our code declares them. That is usually the order in
// which FTL takes them too, and then the registers follow from it by the System V ABI for amd64. The
// exceptions are functions that return a structure in memory: they take a hidden pointer to it as
// the very first argument, even before a class instance. Declare it as an argument at the place where
// our code has it, as ARG_RET.

typedef enum {
    ARG_NONE = 0,   // end of the list
    ARG_INT,        // any integer or bool
    ARG_PTR,
    ARG_FLOAT,      // passed in one SSE register: a float, a double, or a structure of two floats
    ARG_POINTF = ARG_FLOAT,
    ARG_RET,        // pointer to the returned structure; passed first
    ARG_DAMAGE,     // Damage by value, on the stack
} ArgType;

typedef enum {
    RET_VOID = 0,
    RET_INT,
    RET_BOOL,   // only the lowest byte is what the function returned
    RET_PTR,
    RET_FLOAT,   // in an SSE register
} ReturnType;

#define MAX_FUNC_ARGS 10

typedef struct FuncInfo {
    uint8_t rettype;
    uint8_t args[MAX_FUNC_ARGS + 1];
} FuncInfo;
