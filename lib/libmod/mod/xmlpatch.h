#pragma once

#include "mod/xmltree.h"

/// Applies a mod's .append file, with the tags of Slipstream Mod Manager's advanced XML
/// @param root The file to change. If this fails, it's left half done.
/// @param append The file from the mod
/// @param err Receives what is wrong
bool xmlPatch(XmlNode* root, XmlNode* append, _Inout_ string* err);
