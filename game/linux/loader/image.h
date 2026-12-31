#pragma once

#include <elf.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The file of the program this library is loaded into. The names and the debugging information that
// FTL is found by aren't in memory otherwise.

typedef struct ImageSection {
    const Elf64_Shdr* hdr;
    const uint8_t* data;   // in the file
    size_t size;
} ImageSection;

// Maps the file of the running program
bool imageOpen(void);
void imageClose(void);

bool imageIsOpen(void);

// Finds a section by its name. Returns false if there is none.
bool imageSection(ImageSection* out, const char* name);

// Goes through all of the sections. Returns false after the last one.
bool imageSectionAt(ImageSection* out, int idx, const char** name);
