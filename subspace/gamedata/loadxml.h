#pragma once

#include <cx/fs/vfsobj.h>
#include <mod/xmltree.h>

/// Reads one of FTL's XML files. Reading is forgiving, since mods may have changed it, and what
/// can't be read at all is only logged.
/// @return Everything in the file without its <FTL> tag, or NULL
XmlNode* gamedataLoadXml(VFS* vfs, _In_opt_ strref fname);

/// Gets the first text directly in an element
_Ret_opt_valid_ strref gamedataElementText(XmlNode* node);
