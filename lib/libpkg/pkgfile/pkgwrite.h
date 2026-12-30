#pragma once

#include "pkgfile/pkgfile.h"

/// Writes the contents of a file to a package
/// @return false to give up
typedef bool (*pkgWriteFunc)(VFSFile* out, PkgDirEnt* ent, void* ctx);

/// Creates a package that FTL can read too
/// @param ents The files; their names and sizes have to be set. This sorts them and sets the offsets.
/// @param write Called for each file. It has to write exactly as much as the file's size.
bool pkgWrite(VFS* vfs, strref filename, sa_PkgDirEnt* ents, pkgWriteFunc write, void* ctx);
