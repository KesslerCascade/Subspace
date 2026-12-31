#pragma once

#include <cx/buffer.h>
#include <cx/container.h>
#include <cx/fs.h>
#include <cx/ssdtree.h>
#include <cx/string.h>

// The files in the backup folder are zip files, so that what is in them can be taken out without
// Subspace. Each has an info.json that says what it is, with the size and hash of the others.

typedef struct PackEntry {
    string name;
    uint32 method;
    uint32 crc;
    uint32 csize;
    uint32 size;
    uint32 off;
    uint32 dostime;
} PackEntry;
saDeclare(PackEntry);

typedef struct Pack {
    FSFile* file;
    string path;
    string temp;        // what it's called until it's complete
    SSDNode* files;     // for info.json
    sa_PackEntry entries;
    bool failed;
} Pack;

// Starts a file. Whatever fails after this makes packEnd fail, so there's no need to check.
void packBegin(_Out_ Pack* pack, strref path);
// @param time When it was last changed
void packAdd(_Inout_ Pack* pack, strref name, _In_opt_ Buffer data, int64 time);
void packAddFile(_Inout_ Pack* pack, strref name, strref path);
// Completes the file and gives it its name
// @param info What is in info.json, to which the list of files is added; NULL to give up on it
bool packEnd(_Inout_ Pack* pack, _In_opt_ SSDNode* info);

// Something to take out of a file, or that was
typedef struct PackFile {
    strref name;
    Buffer data;        // NULL if it isn't there
    int64 time;
} PackFile;

// Takes files out, and checks that they are what was put in
// @param files Which ones, by their names
// @return What info.json says, or NULL if any of it is damaged; there is no data then
SSDNode* packRead(strref path, _Inout_updates_(count) PackFile* files, int32 count);
void packFilesDestroy(_Inout_updates_(count) PackFile* files, int32 count);

// Reads only what info.json says, or returns NULL if the file isn't a complete one
SSDNode* packInfo(strref path);

// The hash of something as text
void packHash(_Inout_ string* out, _In_reads_bytes_(size) const uint8* data, size_t size);
