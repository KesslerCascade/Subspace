#pragma once

#include "subspace.h"
#include "ui/widget/barchart.h"

// What bar charts have in common, whatever they look like

/// The setting for colors that color-blind users can tell apart
#define SETTING_COLORBLIND _S"ui/colorblind"

/// A series' style, with the other color and easier to tell apart if the user has chosen that
BarStyle barStyle(Subspace* ss, BarStyle style, CxUiColor distinct);

/// Black or white, whichever is easier to read on a color
CxUiColor barInk(CxUiColor c);

/// Fills a series' bar in a category, with a gap of the background's color to the one that it's on top
/// of if its style asks for that
void barFill(CxUiDraw* d, sa_BarSeries list, int32 series, int32 cat, CxUiRect r, float32 scale,
             CxUiColor bg);

/// Where a series' bar runs from and to in a category, in values
void barSpan(sa_BarSeries list, int32 series, int32 cat, int32* from, int32* to);

/// The highest any bar goes, at least 1
int32 barTop(sa_BarSeries list, int32 ncategories);

/// The smallest of 1, 2 and 5 times a power of ten that leaves minpx between ticks
int32 barTickStep(int32 top, int32 height, int32 minpx);

#define BAR_LEGEND_ROW 18    // height of a row of the legend at a scale of 1

/// Whether a series has any bars
bool barUsed(BarSeries* s);

/// Draws the legend, a square and a name for each series that has bars, at the right of a box and in
/// as many rows as its width needs. Returns the height of those; with no d it only measures.
int32 barLegend(_In_opt_ CxUiDraw* d, CxUiFont* font, sa_BarSeries list, CxUiRect box,
                float32 scale, CxUiColor color);
