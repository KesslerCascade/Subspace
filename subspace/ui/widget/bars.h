#pragma once

#include "ui/widget/barchart.h"

// What bar charts have in common, whatever they look like

/// Where a series' bar runs from and to in a category, in values
void barSpan(sa_BarSeries list, int32 series, int32 cat, int32* from, int32* to);

/// The highest any bar goes, at least 1
int32 barTop(sa_BarSeries list, int32 ncategories);

/// The smallest of 1, 2 and 5 times a power of ten that leaves minpx between ticks
int32 barTickStep(int32 top, int32 height, int32 minpx);
