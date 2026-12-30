#pragma once

#include <cx/string.h>
#include <cxui.h>

/// Formats a number with its sign, a real minus rather than a hyphen
void summaryFormatChange(string* out, int32 change);

/// The color for how much hull is left
CxUiColor summaryHullColor(int32 hull);
