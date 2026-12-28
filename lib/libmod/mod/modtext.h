#pragma once

#include <cx/buffer.h>
#include <cx/string.h>

/// Decodes the text of a file in a mod: UTF-8, UTF-16 with a byte order mark, or else Windows-1252.
/// Lines end with a line feed afterwards.
void modTextDecode(_Inout_ string* out, const uint8* data, size_t sz);

/// Encodes text for FTL, as UTF-8 with CR-LF. Some of its own files don't load with anything else.
void modTextEncode(_Inout_ Buffer* out, strref text);
