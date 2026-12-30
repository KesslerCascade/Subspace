#include "ui/panel/hullgraph/hullseries.h"

const HullSeries hullSeries[HGS_Count] = {
    { "damagesource_repair",          { CXUI_HEX(0x28c828), 90, false, false } },   // slightly wider
    { "damagesource_projectile",      { CXUI_HEX(0xc82828), 60, true, true } },
    { "damagesource_missile",         { CXUI_HEX(0xa0a0a0), 60, true, true } },
    { "damagesource_beam",            { CXUI_HEX(0x6464f0), 60, true, true } },
    { "damagesource_asteroid",        { CXUI_HEX(0x28c8c8), 60, true, true } },
    { "damagesource_solarflare",      { CXUI_HEX(0xc87878), 60, true, true } },
    { "damagesource_asb",             { CXUI_HEX(0xc828c8), 60, true, true } },
    { "damagesource_systemdestroyed", { CXUI_HEX(0xf07828), 60, true, true } },
    { "damagesource_event",           { CXUI_HEX(0xc8c800), 60, true, true } },
    { "damagesource_other",           { CXUI_HEX(0xffaaff), 60, true, true } },
};

int32 hullSeriesValue(const HullTotals* total, int series)
{
    switch (series) {
    case HGS_Repair:
        return total->repair;
    case HGS_Projectile:
        return total->projectile;
    case HGS_Missile:
        return total->missile;
    case HGS_Beam:
        return total->beam;
    case HGS_Asteroid:
        return total->asteroid;
    case HGS_Solarflare:
        return total->solarflare;
    case HGS_Asb:
        return total->asb;
    case HGS_Systemdestroyed:
        return total->systemdestroyed;
    case HGS_Event:
        return total->event;
    case HGS_Other:
        return total->other;
    }
    return 0;
}
