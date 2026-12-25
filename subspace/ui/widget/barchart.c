// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/widget/barchart.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/utils/compare.h>
#include "ui/widget/uitext.h"

#define FONT_SIZE 9

_objfactory_guaranteed BarSeries* BarSeries_create(_In_opt_ strref name, BarStyle style,
                                                   int32 ncategories)
{
    BarSeries* self;
    self = objInstCreate(BarSeries);

    strDup(&self->name, name);
    self->style = style;

    objInstInit(self);
    saSetSize(&self->values, ncategories);
    return self;
}

void BarSeries_destroy(_In_ BarSeries* self)
{
    // Autogen begins -----
    strDestroy(&self->name);
    saDestroy(&self->values);
    // Autogen ends -------
}

// Where a series' bar runs from and to in a category, in values
static void barSpan(BarChart* self, int32 series, int32 cat, int32* from, int32* to)
{
    BarSeries* s = self->series.a[series];
    *from        = 0;
    if (s->style.stacked) {
        for (int32 i = 0; i < series; i++) {
            if (self->series.a[i]->style.stacked)
                *from += self->series.a[i]->values.a[cat];
        }
    }
    *to = *from + s->values.a[cat];
}

static CxUiRect barRect(BarChart* self, int32 series, int32 cat)
{
    CxUiRect p = self->plot;
    int32 from, to, ncat = saSize(self->categories);
    barSpan(self, series, cat, &from, &to);

    int32 left  = p.x + (int32)((int64)p.w * cat / ncat);
    int32 right = p.x + (int32)((int64)p.w * (cat + 1) / ncat);
    int32 w     = (right - left) * self->series.a[series]->style.width / 100;
    int32 y1    = p.y + p.h - (int32)((int64)p.h * to / self->top);
    int32 y2    = p.y + p.h - (int32)((int64)p.h * from / self->top);

    return (CxUiRect){ left + (right - left - w) / 2, y1, w, y2 - y1 };
}

// The smallest of 1, 2 and 5 times a power of ten that leaves minpx between ticks
static int32 tickStep(int32 top, int32 height, int32 minpx)
{
    static const int32 mult[] = { 1, 2, 5 };
    for (int64 pow = 1;; pow *= 10) {
        for (int i = 0; i < 3; i++) {
            if (pow * mult[i] * height >= (int64)minpx * top)
                return (int32)(pow * mult[i]);
        }
    }
}

static int32 drawLegend(BarChart* self, CxUiDraw* d, CxUiFont* font, CxUiSize sz)
{
    float32 scale = cxuiDrawScale(d);
    int32 line = max((int32)scale, 1), pad = (int32)(7 * scale), sample = (int32)(18 * scale);
    int32 gap = (int32)(2 * scale), margin = (int32)(20 * scale), textw = 0;
    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);

    foreach (sarray, idx, BarSeries*, s, self->series) {
        textw = max(textw, cxuiFontAdvance(font, s->name));
    }

    CxUiRect box = { 0, (int32)(14 * scale), pad * 2 + sample + gap + textw,
                     pad * 2 + fm.height * saSize(self->series) };
    box.x        = sz.w - margin - box.w;
    cxuiDrawFrame(d, box.x, box.y, box.w, box.h, line, self->fg);

    int32 y = box.y + pad;
    foreach (sarray, idx, BarSeries*, s, self->series) {
        cxuiDrawFill(d, box.x + pad, y + fm.height / 2, sample, line, s->style.color);
        cxuiDrawText(d, font, box.x + pad + sample + gap, y, s->name, s->style.color);
        y += fm.height;
    }

    return box.w;
}

static void drawAxes(BarChart* self, CxUiDraw* d, CxUiFont* font, int32 step)
{
    CxUiRect p    = self->plot;
    float32 scale = cxuiDrawScale(d);
    int32 line = max((int32)scale, 1), tick = (int32)(6 * scale), minor = (int32)(3 * scale);
    int32 bottom = p.y + p.h, over = (int32)(6 * scale);
    string temp  = 0;
    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);

    // lines, ending in an arrow
    cxuiDrawFill(d, p.x, p.y - over, line, p.h + over + line, self->fg);
    cxuiDrawFill(d, p.x, bottom, p.w + over, line, self->fg);
    for (int32 i = 0; i < (int32)(5 * scale); i++) {
        cxuiDrawFill(d, p.x - i, p.y - over + i, i * 2 + line, 1, self->fg);
        cxuiDrawFill(d, p.x + p.w + over - i, bottom - i, 1, i * 2 + line, self->fg);
    }

    // five small ticks for each one with a value, where there is room for them
    bool small = (int64)p.h * step / self->top >= 5 * 4 * scale;
    for (int32 i = 0;; i++) {
        int32 value5 = i * step;   // five times the value
        int32 y      = bottom - (int32)((int64)p.h * value5 / 5 / self->top);
        if (y < p.y)
            break;
        if (i % 5 == 0) {
            cxuiDrawFill(d, p.x - tick, y, tick, line, self->fg);
            strFromInt32(&temp, value5 / 5, 10);
            cxuiDrawTextBox(d,
                            font,
                            (CxUiRect){ 0, y - fm.height / 2, p.x - (int32)(10 * scale), fm.height },
                            temp,
                            CXUI_TEXT_Right,
                            self->fg);
        } else if (small) {
            cxuiDrawFill(d, p.x - minor, y, minor, line, self->fg);
        }
    }

    // names of the categories, leaving some out if they don't fit
    int32 ncat = saSize(self->categories), widest = 0;
    foreach (sarray, idx, string, name, self->categories) {
        widest = max(widest, cxuiFontAdvance(font, name));
    }
    int32 every = ((widest + 1) * ncat + p.w - 1) / max(p.w, 1);
    every       = max(every, 1);
    foreach (sarray, idx, string, name, self->categories) {
        int32 center = p.x + (int32)((int64)p.w * (idx * 2 + 1) / (ncat * 2));
        cxuiDrawFill(d, center, bottom, line, tick, self->fg);
        if (idx % every == 0) {
            cxuiDrawText(d,
                         font,
                         center - cxuiFontAdvance(font, name) / 2,
                         bottom + (int32)(10 * scale),
                         name,
                         self->fg);
        }
    }

    strDestroy(&temp);
}

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    BarChart* self = stvlNextPtr(cvars);
    CxUiDraw* d    = ev->draw;
    CxUiSize sz    = cxuiDrawSize(d);
    float32 scale  = cxuiDrawScale(d);
    int32 ncat     = saSize(self->categories);
    string temp    = 0;

    cxuiDrawFill(d, 0, 0, sz.w, sz.h, self->bg);
    self->plot = (CxUiRect){ 0 };
    if (ncat == 0 || saSize(self->series) == 0)
        return CXUI_Handled;

    CxUiFont* font = uiFontFor(&self->font, CxUiWidget(self->canvas), NULL, FONT_SIZE, 0);
    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);

    self->top = 1;
    foreach (sarray, sidx, BarSeries*, s, self->series) {
        for (int32 i = 0; i < ncat; i++) {
            int32 from, to;
            barSpan(self, sidx, i, &from, &to);
            self->top = max(self->top, to);
        }
    }

    CxUiRect p = { 0, (int32)(12 * scale), 0, 0 };
    p.h        = sz.h - p.y - fm.height - (int32)(17 * scale);
    int32 step = tickStep(self->top, max(p.h, 1), (int32)(fm.height * 1.6f));
    strFromInt32(&temp, self->top / step * step, 10);
    p.x = cxuiFontAdvance(font, temp) + (int32)(33 * scale);
    p.w = sz.w - p.x - (int32)(20 * scale);
    if (self->legend)
        p.w -= drawLegend(self, d, font, sz);
    self->plot = p;

    if (p.w > 0 && p.h > 0) {
        foreach (sarray, sidx, BarSeries*, s, self->series) {
            for (int32 i = 0; i < ncat; i++) {
                if (s->values.a[i] <= 0)
                    continue;
                CxUiRect r = barRect(self, sidx, i);
                cxuiDrawFill(d, r.x, r.y, r.w, r.h, s->style.color);

                strFromInt32(&temp, s->values.a[i], 10);
                CxUiSize tsz = cxuiFontMeasure(font, temp);
                if (s->style.labels && tsz.h <= r.h + 4 * scale && tsz.w <= p.w / ncat) {
                    cxuiDrawText(d,
                                 font,
                                 r.x + (r.w - tsz.w) / 2,
                                 r.y + (r.h - tsz.h) / 2,
                                 temp,
                                 self->fg);
                }
            }
        }
        drawAxes(self, d, font, step);
    }

    strDestroy(&temp);
    return CXUI_Handled;
}

// Shows the value under the mouse in a tip
static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    BarChart* self = stvlNextPtr(cvars);
    CxUiRect p     = self->plot;
    string tip     = 0;

    if (ev->action == CXUI_MOUSE_Move && ev->x >= p.x && ev->x < p.x + p.w && p.h > 0) {
        int32 cat = (int32)((int64)(ev->x - p.x) * saSize(self->categories) / p.w);
        for (int32 i = saSize(self->series) - 1; i >= 0 && strEmpty(tip); i--) {
            CxUiRect r = barRect(self, i, cat);
            if (ev->x >= r.x && ev->x < r.x + r.w && ev->y >= r.y && ev->y < r.y + r.h) {
                strFormat(&tip,
                          _S"${string}: ${int}",
                          stvar(string, self->series.a[i]->name),
                          stvar(int32, self->series.a[i]->values.a[cat]));
            }
        }
    }
    if (!strEq(tip, cxuiWidgetTip(self->canvas)))
        cxuiWidgetSetTip(self->canvas, tip);

    strDestroy(&tip);
    return CXUI_Default;
}

_objfactory_guaranteed BarChart* BarChart_create(CxUiColor bg, CxUiColor fg, bool legend)
{
    BarChart* self;
    self = objInstCreate(BarChart);

    self->bg     = bg;
    self->fg     = fg;
    self->legend = legend;
    self->canvas = cxuiCanvasCreate(NULL);
    cxuiWidgetSetExpand(self->canvas, CXUI_EXPAND_Both);
    cxuiOnPaint(self->canvas, onPaint, stvar(ptr, self));
    cxuiOnMouse(self->canvas, onMouse, stvar(ptr, self));

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool BarChart_init(_In_ BarChart* self)
{
    // Autogen begins -----
    saInit(&self->categories, string, 1);
    saInit(&self->series, object, 1);
    return true;
    // Autogen ends -------
}

void BarChart_clear(_In_ BarChart* self)
{
    saClear(&self->categories);
    saClear(&self->series);
}

int32 BarChart_addSeries(_In_ BarChart* self, _In_opt_ strref name, BarStyle style)
{
    BarSeries* s = barseriesCreate(name, style, saSize(self->categories));
    return saPushC(&self->series, object, &s);
}

void BarChart_insertCategory(_In_ BarChart* self, int32 at, _In_opt_ strref name)
{
    saInsert(&self->categories, at, strref, name);
    foreach (sarray, idx, BarSeries*, s, self->series) {
        saInsert(&s->values, at, int32, 0);
    }
}

void BarChart_setCategory(_In_ BarChart* self, int32 at, _In_opt_ strref name)
{
    if (at >= 0 && at < saSize(self->categories))
        strDup(&self->categories.a[at], name);
}

void BarChart_setValue(_In_ BarChart* self, int32 series, int32 category, int32 value)
{
    if (series >= 0 && series < saSize(self->series) && category >= 0 &&
        category < saSize(self->categories))
        self->series.a[series]->values.a[category] = value;
}

void BarChart_redraw(_In_ BarChart* self)
{
    cxuiCanvasInvalidateAll(self->canvas);
}

void BarChart_destroy(_In_ BarChart* self)
{
    cxuiDestroy(self->canvas);
    // Autogen begins -----
    objRelease(&self->canvas);
    objRelease(&self->font);
    saDestroy(&self->categories);
    saDestroy(&self->series);
    // Autogen ends -------
}

_objinit_guaranteed bool BarSeries_init(_In_ BarSeries* self)
{
    // Autogen begins -----
    saInit(&self->values, int32, 1);
    return true;
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/widget/barchart.auto.inc"
// clang-format on
// Autogen ends -------
