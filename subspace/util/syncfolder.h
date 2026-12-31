#pragma once

#include <cx/string.h>

// Finds out whether a program such as OneDrive synchronizes a folder.
// @param service Receives what the program is called
// @return false if it isn't, or if nothing tells
bool syncFolderFind(_Inout_ string* service, _In_opt_ strref path);

// The same, only by what such a program leaves in the folder or one that it's in
bool syncFolderFindMark(_Inout_ string* service, _In_opt_ strref path);

// Whether two paths are the same for the file system
bool pathIsSame(_In_opt_ strref a, _In_opt_ strref b);

// Whether a path is a folder or somewhere in it
bool pathIsInside(_In_opt_ strref path, _In_opt_ strref dir);
