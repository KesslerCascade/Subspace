#pragma once

#include "run/hulltracker.h"
#include "ui/widget/bars.h"

// The series in the chart, in order. Repair is the first since it's in the background.
enum HullGraphSeries {
    HGS_Repair,
    HGS_Projectile,
    HGS_Missile,
    HGS_Beam,
    HGS_Asteroid,
    HGS_Solarflare,
    HGS_Asb,
    HGS_Systemdestroyed,
    HGS_Event,
    HGS_Other,
    HGS_Count
};

typedef struct HullSeries {
    const char* name;       // of its text
    BarStyle style;
    CxUiColor distinct;     // its color for color-blind users
} HullSeries;

extern const HullSeries hullSeries[HGS_Count];

BarStyle hullSeriesStyle(Subspace* ss, int series);
int32 hullSeriesValue(const HullTotals* total, int series);
