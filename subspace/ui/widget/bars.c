#include "ui/widget/bars.h"

#include <cx/utils/compare.h>

#define LEGEND_SAMPLE 10
#define LEGEND_GAP 4        // between a square and its name
#define LEGEND_SPACE 11     // after a name

BarStyle barStyle(Subspace* ss, BarStyle style, CxUiColor distinct)
{
    if (ssdVal(bool, ss->settings, SETTING_COLORBLIND, false)) {
        style.color    = distinct;
        style.distinct = true;
    }
    return style;
}

CxUiColor barInk(CxUiColor c)
{
    return c.r * 299 + c.g * 587 + c.b * 114 > 130000 ? cxuiHex(0x000000) : cxuiHex(0xffffff);
}

void barFill(CxUiDraw* d, sa_BarSeries list, int32 series, int32 cat, CxUiRect r, float32 scale,
             CxUiColor bg)
{
    BarSeries* s = list.a[series];
    int32 gap    = max((int32)scale, 1), from, to;

    cxuiDrawFill(d, r.x, r.y, r.w, r.h, s->style.color);
    barSpan(list, series, cat, &from, &to);
    if (s->style.distinct && from > 0 && r.h > gap)
        cxuiDrawFill(d, r.x, r.y + r.h - gap, r.w, gap, bg);
}

void barSpan(sa_BarSeries list, int32 series, int32 cat, int32* from, int32* to)
{
    BarSeries* s = list.a[series];
    *from        = 0;
    if (s->style.stacked) {
        for (int32 i = 0; i < series; i++) {
            if (list.a[i]->style.stacked)
                *from += list.a[i]->values.a[cat];
        }
    }
    *to = *from + s->values.a[cat];
}

int32 barTop(sa_BarSeries list, int32 ncategories)
{
    int32 top = 1;
    for (int32 s = 0; s < saSize(list); s++) {
        for (int32 i = 0; i < ncategories; i++) {
            int32 from, to;
            barSpan(list, s, i, &from, &to);
            top = max(top, to);
        }
    }
    return top;
}

int32 barTickStep(int32 top, int32 height, int32 minpx)
{
    static const int32 mult[] = { 1, 2, 5 };
    for (int64 pow = 1;; pow *= 10) {
        for (int i = 0; i < 3; i++) {
            if (pow * mult[i] * height >= (int64)minpx * top)
                return (int32)(pow * mult[i]);
        }
    }
}

bool barUsed(BarSeries* s)
{
    foreach (sarray, idx, int32, value, s->values) {
        if (value > 0)
            return true;
    }
    return false;
}

int32 barLegend(_In_opt_ CxUiDraw* d, CxUiFont* font, sa_BarSeries list, CxUiRect box,
                float32 scale, CxUiColor color)
{
    int32 rowh = (int32)(BAR_LEGEND_ROW * scale), sample = (int32)(LEGEND_SAMPLE * scale);
    int32 gap = (int32)(LEGEND_GAP * scale), space = (int32)(LEGEND_SPACE * scale);
    int32 y = box.y, n = saSize(list);

    for (int32 from = 0, to; from < n; from = to) {
        // what fits in this row
        int32 w = 0;
        for (to = from; to < n; to++) {
            if (!barUsed(list.a[to]))
                continue;
            int32 add = sample + gap + cxuiFontAdvance(font, list.a[to]->name) + space;
            if (w > 0 && w + add > box.w)
                break;
            w += add;
        }
        if (w == 0)
            break;

        int32 x = box.x + box.w + space - w;
        for (int32 i = from; d && i < to; i++) {
            BarSeries* s = list.a[i];
            if (!barUsed(s))
                continue;
            int32 textw = cxuiFontAdvance(font, s->name);
            cxuiDrawFill(d, x, y + (rowh - sample) / 2, sample, sample, s->style.color);
            x += sample + gap;
            cxuiDrawTextBox(d,
                            font,
                            (CxUiRect){ x, y, textw + space, rowh },
                            s->name,
                            CXUI_TEXT_Left | CXUI_TEXT_Middle,
                            color);
            x += textw + space;
        }
        y += rowh;
    }
    return y - box.y;
}
