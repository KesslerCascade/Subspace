#include "ui/panel/scrapgraph/scrapseries.h"

const ScrapSeries scrapSeries[SGS_Count] = {
    { "scrapsource_rewards", { CXUI_HEX(0xc82828), 70, true, true }, CXUI_HEX(0xc82828), CXUI_HEX(0xffa000) },
    { "scrapsource_items",   { CXUI_HEX(0x28c828), 70, true, true }, CXUI_HEX(0x28a828), CXUI_HEX(0x5078ff) },
};

BarStyle scrapSeriesStyle(Subspace* ss, int series, bool image)
{
    BarStyle style = scrapSeries[series].style;
    if (image)
        style.color = scrapSeries[series].image;
    return barStyle(ss, style, scrapSeries[series].distinct);
}
