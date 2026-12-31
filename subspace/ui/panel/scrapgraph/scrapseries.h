#pragma once

#include "ui/widget/bars.h"

// The series in the chart, in order
enum ScrapGraphSeries {
    SGS_Rewards,
    SGS_Items,      // the value of items that were found, on top of the scrap
    SGS_Count
};

typedef struct ScrapSeries {
    const char* name;       // of its text
    BarStyle style;
    CxUiColor image;        // its color in the summary image
    CxUiColor distinct;     // its color for color-blind users
} ScrapSeries;

extern const ScrapSeries scrapSeries[SGS_Count];

BarStyle scrapSeriesStyle(Subspace* ss, int series, bool image);
