#pragma once

#include <cx/string.h>
#include <stdbool.h>
#include <stdint.h>

// Subspace's own data about a saved game, in a second file beside it that has the same name with
// .subspace at the end. FTL knows nothing about it.
//
// Each module has a block of its own, a structure that is written as it is. Add members only at the
// end: those that an older file doesn't have are zero when it is loaded.

typedef struct SaveDataModule {
    uint32_t id;
    uint32_t size;
    void* data;
    bool (*save)(void);    // fills in data; false if there is nothing to save
    void (*load)(void);    // data has been loaded
} SaveDataModule;

// Writes the data for a saved game that was just written. Without any, it removes what is there.
void saveDataWrite(strref savefile);

typedef enum SaveDataResult {
    SAVEDATA_NONE,      // there is no data
    SAVEDATA_LOADED,
    SAVEDATA_CHANGED,   // the data belongs to another saved game, so nothing was loaded
} SaveDataResult;
SaveDataResult saveDataLoad(strref savefile);

void saveDataDelete(strref savefile);
