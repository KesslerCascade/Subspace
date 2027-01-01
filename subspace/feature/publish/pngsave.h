#pragma once

#include "ui/image/image.h"

/// Saves a picture as a PNG file, through a file beside it, so that a part of one is never left
/// @param path A path of the native filesystem
bool pngSave(_In_ Image* img, strref path);
