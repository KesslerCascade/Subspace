#pragma once

#include <cx/string.h>
#include <cxui/keys.h>

/// Gets FTL's code for a key
/// @return The code, or 0 for a key that can't be bound
int32 keymapFTL(CxUiKey key);

/// Gets what a key is called in the UI
/// @return false, leaving out empty, for a key that can't be bound
bool keymapDisplay(string* out, CxUiKey key);

/// Reads the name of a key in the settings, also as written before settings version 2
/// @return The key, or CXUI_KEY_None if the name isn't valid or the key can't be bound
CxUiKey keymapParse(strref name);
