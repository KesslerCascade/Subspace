#pragma once

#include <cx/string.h>
#include <cxui.h>

// Keys are bound by FTL's codes: the character that a key types without Shift, or one of its own
// for the others. FTL goes by the keyboard layout too.
#define FTLKEY_F1  282
#define FTLKEY_F9  290
#define FTLKEY_F10 291
#define FTLKEY_F12 293
#define FTLKEY_F15 296

/// Gets FTL's code for the key of an event
/// @return The code, or 0 for a key that can't be bound
int32 keymapFromEvent(const CxUiKeyEvent* ev);

/// Gets what a key is called in the UI
/// @return false, leaving out empty, if key isn't a valid code
bool keymapDisplay(string* out, int32 key);

/// Gets the name of a key for the settings
/// @return false, leaving out empty, if key isn't a valid code
bool keymapName(string* out, int32 key);

/// Reads the name of a key in the settings
/// @return FTL's code, or 0 if the name isn't valid
int32 keymapParse(strref name);

/// Finds out if a key types punctuation, the way FTL does
/// @param scancode From a CxUiKeyEvent
/// @param ch Receives the character, or 0 for one that FTL ignores
/// @return false for all other keys
bool keymapPunctuation(uint32 scancode, int32* ch);
