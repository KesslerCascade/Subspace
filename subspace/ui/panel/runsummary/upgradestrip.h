#pragma once

#include <cxui.h>
#include "ui/panel/runsummary/summaryrow.h"
#include "ui/subspaceui.h"

// The upgrades of a sector: a picture of each system with a bar for each level, those it had before
// and those it gained in different colors. They are in columns, and the reactor is always in the
// last one of the first line.

/// @param row A row made by summaryrowCreateUpgrades
/// @param w Width in pixels that the columns have to fit in
/// @param scale How many pixels one at 96 DPI is
/// @return How tall the strip has to be
int32 upgradeStripHeight(_In_ SummaryRow* row, int32 w, float32 scale);

/// Draws the strip
/// @param row The row, or NULL for one with nothing in it
/// @param box Where to draw it; no narrower than w
/// @param w The width that the height was measured with
void upgradeStripDraw(_In_ SubspaceUI* ui, _In_ CxUiDraw* d, _In_ CxUiFont* font,
                      _In_opt_ SummaryRow* row, CxUiRect box, int32 w, float32 scale);
