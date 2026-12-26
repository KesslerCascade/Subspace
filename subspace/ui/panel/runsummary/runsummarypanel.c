// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/runsummary/runsummarypanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "gamedata/blueprint.h"
#include "gamedata/gamedata.h"
#include "run/runinfo.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"
#include "ui/widget/uitext.h"

// Sizes are in 96 DPI pixels
#define WIDTH_WIDE 440     // from here on, a bar has one line
#define WIDTH_NARROW 250   // below this, only what is most important

#define BAR_LINE 18
#define BAR_PAD 2
#define BAR_ICON 15
#define LINE_HEIGHT 20
#define ICON_COLUMN 28
#define ICON_WIDTH 25
#define ICON_HEIGHT 18
#define FATE_COLUMN 34
#define PRICE_COLUMN 40
#define SCRAP_COLUMN 50
#define SCROLL_LINES 3

#define MINUS _S"\xe2\x88\x92"

static const CxUiColor colorBar       = CXUI_HEX(0x000080);
static const CxUiColor colorBarStart  = CXUI_HEX(0x3a3a5e);
static const CxUiColor colorBarNumber = CXUI_HEX(0xa8b4ff);
static const CxUiColor colorLineHover = CXUI_HEX(0x2a2a3c);
static const CxUiColor colorLineEdge  = CXUI_HEX(0x2c2c2c);
static const CxUiColor colorPrice     = CXUI_HEX(0xa0a0a0);
static const CxUiColor colorVictory   = CXUI_HEX(0x80ff80);
static const CxUiColor colorDefeat    = CXUI_HEX(0xff7878);
static const CxUiColor colorHullGood  = CXUI_HEX(0x7dff7d);
static const CxUiColor colorHullWorn  = CXUI_HEX(0xffe066);
static const CxUiColor colorHullBad   = CXUI_HEX(0xff8080);

static const struct {
    const char* image;
    const char* text;
    CxUiColor color;
} fates[] = {
    [SUMFATE_None]      = { NULL, NULL, CXUI_HEX(0xffffff) },
    [SUMFATE_Installed] = { "fate-installed", "summary_fate_installed", CXUI_HEX(0x64d264) },
    [SUMFATE_Cargo]     = { "fate-cargo", "summary_fate_cargo", CXUI_HEX(0x909090) },
    [SUMFATE_Sold]      = { "fate-sold", "summary_fate_sold", CXUI_HEX(0xffd34d) },
    [SUMFATE_Lost]      = { "fate-lost", "summary_fate_lost", CXUI_HEX(0xff7878) },
    [SUMFATE_Died]      = { "fate-died", "summary_fate_died", CXUI_HEX(0xff7878) },
    [SUMFATE_Dismissed] = { "fate-dismissed", "summary_fate_dismissed", CXUI_HEX(0xb8b8b8) },
};

typedef enum SummaryWidth { WIDTH_Narrow, WIDTH_Normal, WIDTH_Wide } SummaryWidth;

_objfactory_guaranteed RunSummaryPanel* RunSummaryPanel_create(SubspaceUI* ui)
{
    RunSummaryPanel* self;
    self = objInstCreate(RunSummaryPanel);

    self->ss = ui->ss;
    self->ui = ui;
    strDup(&self->title, langGet(self->ss, _S"panel_runsummary"));
    self->name  = _S"runsummary";
    self->hover = -1;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool RunSummaryPanel_init(_In_ RunSummaryPanel* self)
{
    // Autogen begins -----
    saInit(&self->rows, object, 1);
    saInit(&self->folded, int64, 1, SA_Sorted);
    return true;
    // Autogen ends -------
}

// -------- What the rows say

static void formatChange(string* out, int32 change)
{
    string num = 0;
    strFromInt32(&num, change < 0 ? -change : change, 10);
    strConcat(out, change > 0 ? _S"+" : change < 0 ? MINUS : _S"", num);
    strDestroy(&num);
}

static void tipLine(string* tip, strref line)
{
    if (!strEmpty(*tip))
        strAppend(tip, _S"\n");
    strAppend(tip, line);
}

static void tipNumber(RunSummaryPanel* self, string* tip, strref text, int32 num)
{
    string line = 0;
    strFormat(&line, langGet(self->ss, text), stvar(int32, num));
    tipLine(tip, line);
    strDestroy(&line);
}

static void tipResource(RunSummaryPanel* self, string* tip, strref text, SummaryResource* res)
{
    string line = 0, change = 0;
    formatChange(&change, res->end - res->start);
    strFormat(&line,
              langGet(self->ss, text),
              stvar(string, change),
              stvar(int32, res->gained),
              stvar(int32, res->used));
    tipLine(tip, line);
    strDestroy(&line);
    strDestroy(&change);
}

static void tipTotals(RunSummaryPanel* self, string* tip, SummaryTotals* tot)
{
    string line = 0, change = 0;

    if (tot->beacons > 0)
        tipNumber(self, tip, _S"summary_tip_beacons", tot->beacons);
    if (tot->havestores)
        tipNumber(self, tip, _S"summary_tip_stores", tot->stores);

    formatChange(&change, tot->scrapcollected + tot->scrapsold - tot->scrapspent);
    strFormat(&line,
              langGet(self->ss, _S"summary_tip_scrap"),
              stvar(string, change),
              stvar(int32, tot->scrapcollected),
              stvar(int32, tot->scrapsold),
              stvar(int32, tot->scrapspent));
    tipLine(tip, line);

    if (tot->haveresources) {
        tipResource(self, tip, _S"summary_tip_fuel", &tot->fuel);
        tipResource(self, tip, _S"summary_tip_missiles", &tot->missiles);
        tipResource(self, tip, _S"summary_tip_drones", &tot->drones);
    }
    if (tot->havehull) {
        strFormat(&line,
                  langGet(self->ss, _S"summary_tip_hull"),
                  stvar(int32, tot->hull),
                  stvar(int32, tot->hullmax),
                  stvar(int32, tot->damage),
                  stvar(int32, tot->repaired));
        tipLine(tip, line);
    }

    strDestroy(&line);
    strDestroy(&change);
}

static void addBar(RunSummaryPanel* self, GameData* data, RunInfo* run, SummarySector* sec)
{
    SummaryRow* row  = summaryrowCreate(true);
    row->sectorpoint = sec->sectorpoint;
    row->totals      = sec->totals;
    spointFormat(&row->number, sec->sectorpoint);

    string type = 0, key = 0;
    strDup(&type, sec->type);
    if (strEmpty(type)) {
        // the log may start after the sector was entered
        SectorInfo* info = runinfoGetSector(run, sec->sectorpoint);
        if (info)
            strDup(&type, info->type);
        objRelease(&info);
    }

    if (strEmpty(type)) {
        strDup(&row->name, langGet(self->ss, _S"runinfo_sector_unknown"));
    } else {
        strConcat(&key, _S"sectorname_", type);
        strDup(&row->name, gamedataGetTextD(data, key, type));
        strConcat(&key, _S"sector_shortname_", type);
    }
    strDup(&row->shortname, strEmpty(key) ? row->name : langGetD(self->ss, key, row->name));

    strFormat(&row->tip,
              langGet(self->ss, _S"runinfo_sector_format"),
              stvar(string, row->number),
              stvar(string, row->name));
    tipTotals(self, &row->tip, &row->totals);

    strDestroy(&type);
    strDestroy(&key);
    saPushC(&self->rows, object, &row);
}

// The title of an item, a system or a race in the game's language, or its internal name
static void blueprintTitle(GameData* data, Blueprint* bp, bool shorter, strref name, string* out)
{
    strref ret = NULL;
    if (bp && shorter)
        ret = gamedataGetTextD(data, bp->shortid, bp->shorttitle);
    if (bp && strEmpty(ret))
        ret = gamedataGetTextD(data, bp->titleid, bp->title);
    strDup(out, strEmpty(ret) ? name : ret);
}

static void addLine(RunSummaryPanel* self, GameData* data, SummaryLine* line)
{
    SummaryRow* row = summaryrowCreate(false);
    Blueprint* bp   = NULL;
    string title = 0, icon = 0;

    switch (line->kind) {
    case SUMMARY_Item:
        bp = gamedataGetBlueprint(data, line->type, line->name);
        blueprintTitle(data, bp, true, line->name, &row->name);
        blueprintTitle(data, bp, false, line->name, &title);
        if (strEq(line->type, _S"Augment"))
            row->image = _S"augment";
        else if (bp)
            row->icon = objAcquire(ssuiGameImage(self->ui, line->type, bp->icon));
        break;
    case SUMMARY_System:
        bp = gamedataGetBlueprint(data, _S"System", line->name);
        blueprintTitle(data, bp, false, line->name, &title);
        strDup(&row->name, title);
        strDup(&icon, line->name);
        strLower(&icon);   // the log has it capitalized
        row->icon = objAcquire(ssuiGameImage(self->ui, _S"System", icon));
        break;
    case SUMMARY_Crew:
        bp = gamedataGetBlueprint(data, _S"Crew", line->type);
        blueprintTitle(data, bp, false, line->type, &title);
        strDup(&row->name, strEmpty(line->name) ? title : line->name);
        if (!strEmpty(line->name))
            strNConcat(&title, line->name, _S" (", title, _S")");
        row->icon = objAcquire(ssuiGameImage(self->ui, _S"Crew", line->type));
        break;
    case SUMMARY_Victory:
        strDup(&row->name, langGet(self->ss, _S"summary_victory"));
        row->image = _S"victory";
        row->color = colorVictory;
        break;
    case SUMMARY_Defeat:
        strDup(&row->name, langGet(self->ss, _S"summary_defeat"));
        row->image = _S"fate-lost";
        row->color = colorDefeat;
        break;
    }

    // there is room for one price only
    if (line->paid > 0)
        formatChange(&row->price, -line->paid);
    else if (line->soldfor > 0)
        formatChange(&row->price, line->soldfor);

    strDup(&row->tip, strEmpty(title) ? row->name : title);
    if (line->paid > 0)
        tipNumber(self, &row->tip, _S"summary_tip_paid", line->paid);
    if (line->fate != SUMFATE_None) {
        string text = 0;
        if (line->fate >= SUMFATE_Sold)
            spointFormat(&row->fatesector, line->fatesector);
        row->fateimage = (strref)fates[line->fate].image;
        row->fatecolor = fates[line->fate].color;
        strFormat(&text,
                  langGet(self->ss, (strref)fates[line->fate].text),
                  stvar(string, row->fatesector));
        tipLine(&row->tip, text);
        strDestroy(&text);
    }
    if (line->soldfor > 0)
        tipNumber(self, &row->tip, _S"summary_tip_soldfor", line->soldfor);

    strDestroy(&title);
    strDestroy(&icon);
    objRelease(&bp);
    saPushC(&self->rows, object, &row);
}

static bool isFolded(RunSummaryPanel* self, int64 sectorpoint)
{
    return saFind(self->folded, int64, sectorpoint) >= 0;
}

static void addRows(RunSummaryPanel* self, GameData* data, RunInfo* run, SummaryTracker* summary)
{
    // Of what the ship started with, only what didn't last
    bool have = false;
    foreach (sarray, idx, SummaryLine*, line, summary->start) {
        have = have || line->fate >= SUMFATE_Sold;
    }
    if (have) {
        SummaryRow* row = summaryrowCreate(true);
        strDup(&row->name, langGet(self->ss, _S"summary_start"));
        strDup(&row->shortname, langGet(self->ss, _S"summary_start_short"));
        strDup(&row->tip, langGet(self->ss, _S"summary_start_tip"));
        saPushC(&self->rows, object, &row);

        if (!isFolded(self, 0)) {
            foreach (sarray, idx, SummaryLine*, line, summary->start) {
                if (line->fate >= SUMFATE_Sold)
                    addLine(self, data, line);
            }
        }
    }

    foreach (sarray, idx, SummarySector*, sec, summary->sectors) {
        addBar(self, data, run, sec);
        if (isFolded(self, sec->sectorpoint))
            continue;
        foreach (sarray, lidx, SummaryLine*, line, sec->lines) {
            addLine(self, data, line);
        }
    }
}

// -------- Where they are

// Goes by the whole panel. If it went by the part beside the scroll bar, then a bar that takes less
// room could make the scroll bar go away, and then need it again.
static SummaryWidth panelWidth(RunSummaryPanel* self)
{
    int32 w = uiWidgetRect(CxUiWidget(self->box)).w;
    if (w >= cxuiPx(self->canvas, WIDTH_WIDE))
        return WIDTH_Wide;
    return w < cxuiPx(self->canvas, WIDTH_NARROW) ? WIDTH_Narrow : WIDTH_Normal;
}

static int32 rowHeight(RunSummaryPanel* self, SummaryRow* row, SummaryWidth width)
{
    if (!row->bar)
        return cxuiPx(self->canvas, LINE_HEIGHT);

    // the last pixel keeps bars apart
    int32 lines = width == WIDTH_Wide || row->sectorpoint == 0 ? 1 : 2;
    return cxuiPx(self->canvas, BAR_LINE) * lines + cxuiPx(self->canvas, BAR_PAD) * 2 +
        cxuiPx(self->canvas, 1);
}

static void updateScroll(RunSummaryPanel* self)
{
    CxUiSize sz = { 0 };
    if (!cxuiCanvasSize(self->canvas, &sz) || sz.h <= 0)
        return;

    int32 all          = 0;
    SummaryWidth width = panelWidth(self);
    foreach (sarray, idx, SummaryRow*, row, self->rows) {
        all += rowHeight(self, row, width);
    }
    cxuiDScrollBarSetRange(self->scroll, all, sz.h);
    if (self->follow)
        cxuiDScrollBarSetPos(self->scroll, all);
}

// Remembers if the end is in view after the user has scrolled
static void scrolled(RunSummaryPanel* self)
{
    int64 pos = cxuiDScrollBarPos(self->scroll);
    cxuiDScrollBarSetPos(self->scroll, INT32_MAX);
    self->follow = pos == cxuiDScrollBarPos(self->scroll);
    cxuiDScrollBarSetPos(self->scroll, pos);
    cxuiCanvasInvalidateAll(self->canvas);
}

static int32 rowAt(RunSummaryPanel* self, int32 y)
{
    int32 top          = -(int32)cxuiDScrollBarPos(self->scroll);
    SummaryWidth width = panelWidth(self);
    foreach (sarray, idx, SummaryRow*, row, self->rows) {
        int32 h = rowHeight(self, row, width);
        if (y >= top && y < top + h)
            return idx;
        top += h;
    }
    return -1;
}

static void setHover(RunSummaryPanel* self, int32 row)
{
    SummaryRow* at = row >= 0 && row < saSize(self->rows) ? self->rows.a[row] : NULL;
    self->hover    = at ? row : -1;
    cxuiWidgetSetTip(self->canvas, at ? at->tip : NULL);
    cxuiCanvasSetCursor(self->canvas, at && at->bar ? CXUI_CURSOR_Hand : CXUI_CURSOR_Arrow);
    cxuiCanvasInvalidateAll(self->canvas);
}

static void rebuild(RunSummaryPanel* self)
{
    saClear(&self->rows);

    RunInfo* run            = subspaceRun(self->ss);
    GameData* data          = subspaceData(self->ss);
    SummaryTracker* summary = run ? runinfoGetSummary(run) : NULL;
    if (run && (run->runid != self->runid || run->startTime != self->runstart)) {
        self->runid    = run->runid;
        self->runstart = run->startTime;
        saClear(&self->folded);
        // the newest of a run in progress is at the end, and one that is over starts at the top
        self->follow = runinfoIsRecording(run);
        cxuiDScrollBarSetPos(self->scroll, 0);
    }
    if (summary && data) {
        withReadLock (&summary->lock) {
            addRows(self, data, run, summary);
        }
    }
    objRelease(&summary);
    objRelease(&data);
    objRelease(&run);

    updateScroll(self);
    setHover(self, self->hover);
}

// -------- Drawing

static int32 drawImageAt(CxUiDraw* d, CxUiImage* img, float32 scale, int32 x, int32 y, int32 h,
                         int32 maxw, int32 maxh)
{
    if (!img)
        return 0;

    CxUiSize sz = cxuiImageSize(img);
    float32 fit = min(scale, min((float32)maxw / sz.w, (float32)maxh / sz.h));
    int32 iw    = max((int32)(sz.w * fit + 0.5f), 1);
    int32 ih    = max((int32)(sz.h * fit + 0.5f), 1);
    cxuiDrawImage(d, img, NULL, (CxUiRect){ x, y + (h - ih) / 2, iw, ih });
    return iw;
}

typedef struct BarCell {
    strref game;    // picture of the game's
    strref image;   // or ours
    string text;
    CxUiColor color;
    int32 weight;   // how much of the width it gets
} BarCell;

static CxUiImage* cellImage(RunSummaryPanel* self, BarCell* cell, float32 scale)
{
    return cell->game ? ssuiGameImage(self->ui, _S"Resource", cell->game) :
                        ssuiImage(self->ui, cell->image, scale);
}

static void drawCell(RunSummaryPanel* self, CxUiDraw* d, BarCell* cell, CxUiRect box)
{
    float32 scale = cxuiDrawScale(d);
    int32 icon    = cxuiPx(self->canvas, BAR_ICON);

    // our own are already made for the scale
    int32 w = drawImageAt(d,
                          cellImage(self, cell, scale),
                          cell->game ? scale : 1,
                          box.x,
                          box.y,
                          box.h,
                          icon * 2,
                          icon);
    w += cxuiPx(self->canvas, 3);
    cxuiDrawTextBox(d,
                    cxuiWidgetFont(self->canvas),
                    (CxUiRect){ box.x + w, box.y, box.w - w, box.h },
                    cell->text,
                    CXUI_TEXT_Left | CXUI_TEXT_Middle,
                    cell->color);
}

static int32 cellWidth(RunSummaryPanel* self, BarCell* cell, float32 scale)
{
    int32 ret      = cxuiFontAdvance(cxuiWidgetFont(self->canvas), cell->text);
    int32 icon     = cxuiPx(self->canvas, BAR_ICON);
    CxUiImage* img = cellImage(self, cell, scale);
    if (img) {
        CxUiSize sz = cxuiImageSize(img);
        float32 fit = min(cell->game ? scale : 1, min((float32)icon * 2 / sz.w, (float32)icon / sz.h));
        ret += (int32)(sz.w * fit + 0.5f) + cxuiPx(self->canvas, 3);
    }
    return ret;
}

static void drawCells(RunSummaryPanel* self, CxUiDraw* d, SummaryTotals* tot, bool narrow,
                      CxUiRect box)
{
    BarCell cells[5] = { 0 };
    int32 n = 0, weights = 0;

    if (tot->haveresources) {
        cells[n]   = (BarCell){ .game = _S"fuel", .color = colorText, .weight = 22 };
        formatChange(&cells[n++].text, tot->fuel.end - tot->fuel.start);
        cells[n]   = (BarCell){ .game = _S"missiles", .color = colorText, .weight = 26 };
        formatChange(&cells[n++].text, tot->missiles.end - tot->missiles.start);
        cells[n]   = (BarCell){ .game = _S"drones", .color = colorText, .weight = 21 };
        formatChange(&cells[n++].text, tot->drones.end - tot->drones.start);
    }
    if (!narrow || !tot->haveresources) {
        if (tot->havestores) {
            cells[n] = (BarCell){ .image = _S"store", .color = colorText, .weight = 15 };
            strFromInt32(&cells[n++].text, tot->stores, 10);
        }
        if (tot->havehull) {
            cells[n] = (BarCell){ .image = _S"hull", .weight = 15 };
            cells[n].color = tot->hull > 20 ? colorHullGood :
                tot->hull > 10              ? colorHullWorn :
                                              colorHullBad;
            strFromInt32(&cells[n++].text, tot->hull, 10);
        }
    }

    // leave out the last ones when there isn't enough room for all
    bool fits = false;
    while (n > 0 && !fits) {
        fits    = true;
        weights = 0;
        for (int32 i = 0; i < n; i++) weights += cells[i].weight;
        for (int32 i = 0; i < n; i++)
            fits = fits && cellWidth(self, &cells[i], cxuiDrawScale(d)) <=
                    box.w * cells[i].weight / weights;
        if (!fits)
            strDestroy(&cells[--n].text);
    }

    int32 x = 0;
    for (int32 i = 0; i < n; i++) {
        int32 left = box.w * x / weights, right = box.w * (x + cells[i].weight) / weights;
        drawCell(self, d, &cells[i], (CxUiRect){ box.x + left, box.y, right - left, box.h });
        x += cells[i].weight;
        strDestroy(&cells[i].text);
    }
}

static void drawBar(RunSummaryPanel* self, CxUiDraw* d, SummaryRow* row, SummaryWidth width,
                    CxUiRect box)
{
    CxUiCanvas* cv = self->canvas;
    CxUiFont* font = uiFontFor(&self->barfont, CxUiWidget(cv), UI_FONT_SANS, 9, CXUI_FONT_Bold);
    int32 pad = cxuiPx(cv, 5), gap = cxuiPx(cv, 4), h = cxuiPx(cv, BAR_LINE);
    int32 x = box.x + pad, y = box.y + cxuiPx(cv, BAR_PAD), right = box.x + box.w - pad;
    strref name = width == WIDTH_Narrow ? row->shortname : row->name;
    flags_t how = CXUI_TEXT_Left | CXUI_TEXT_Middle;

    cxuiDrawFill(d,
                 box.x,
                 box.y,
                 box.w,
                 box.h - cxuiPx(cv, 1),
                 row->sectorpoint ? colorBar : colorBarStart);

    if (row->sectorpoint == 0) {
        uiTextDrawFit(d, font, (CxUiRect){ x, y, right - x, h }, name, how, colorText);
        return;
    }

    // the scrap is always at the right
    BarCell scrap = { .game = _S"scrap", .color = colorText };
    formatChange(&scrap.text,
                 row->totals.scrapcollected + row->totals.scrapsold - row->totals.scrapspent);
    CxUiImage* img = cellImage(self, &scrap, cxuiDrawScale(d));
    int32 scrapw   = cxuiFontAdvance(cxuiWidgetFont(cv), scrap.text) + cxuiPx(cv, 4) +
        (img ? cxuiPx(cv, BAR_ICON) : 0);
    if (width == WIDTH_Wide)
        scrapw = max(scrapw, cxuiPx(cv, SCRAP_COLUMN));
    drawCell(self, d, &scrap, (CxUiRect){ right - scrapw, y, scrapw, h });
    strDestroy(&scrap.text);
    right -= scrapw + gap;

    int32 numw = max(cxuiFontAdvance(font, row->number), cxuiPx(cv, 14)) + gap;
    cxuiDrawTextBox(d, font, (CxUiRect){ x, y, numw, h }, row->number, how, colorBarNumber);
    int32 namex = x + numw;

    if (width == WIDTH_Wide) {
        int32 namew = (right - namex) * 2 / 5;
        uiTextDrawFit(d, font, (CxUiRect){ namex, y, namew, h }, name, how, colorText);
        int32 cellsx = namex + namew + gap;
        drawCells(self, d, &row->totals, false, (CxUiRect){ cellsx, y, right - cellsx, h });
    } else {
        uiTextDrawFit(d, font, (CxUiRect){ namex, y, right - namex, h }, name, how, colorText);
        drawCells(self,
                  d,
                  &row->totals,
                  width == WIDTH_Narrow,
                  (CxUiRect){ x, y + h, box.w - pad * 2, h });
    }
}

static void drawLine(RunSummaryPanel* self, CxUiDraw* d, SummaryRow* row, SummaryWidth width,
                     CxUiRect box, bool hover)
{
    CxUiCanvas* cv = self->canvas;
    CxUiFont* font = cxuiWidgetFont(cv);
    float32 scale  = cxuiDrawScale(d);
    int32 edge = max(cxuiPx(cv, 1), 1), h = box.h - edge;
    flags_t middle = CXUI_TEXT_Middle;

    if (hover)
        cxuiDrawFill(d, box.x, box.y, box.w, h, colorLineHover);
    cxuiDrawFill(d, box.x, box.y + h, box.w, edge, colorLineEdge);

    // the picture goes in the middle of its column
    CxUiImage* img = row->icon ? row->icon : ssuiImage(self->ui, row->image, scale);
    if (img) {
        float32 iscale = row->icon ? scale : 1;
        int32 maxw = cxuiPx(cv, ICON_WIDTH), maxh = cxuiPx(cv, ICON_HEIGHT);
        CxUiSize sz = cxuiImageSize(img);
        float32 fit = min(iscale, min((float32)maxw / sz.w, (float32)maxh / sz.h));
        int32 x     = box.x + cxuiPx(cv, 2) + (cxuiPx(cv, ICON_COLUMN) - (int32)(sz.w * fit)) / 2;
        drawImageAt(d, img, iscale, x, box.y, h, maxw, maxh);
    }

    int32 x = box.x + cxuiPx(cv, ICON_COLUMN + 5), right = box.x + box.w - cxuiPx(cv, 2);

    // a name may have that column in a narrow panel if nothing is there
    if (row->fateimage || width != WIDTH_Narrow)
        right -= cxuiPx(cv, FATE_COLUMN);
    if (row->fateimage) {
        int32 w = drawImageAt(d,
                              ssuiImage(self->ui, row->fateimage, scale),
                              1,
                              right,
                              box.y,
                              h,
                              h,
                              h) +
            cxuiPx(cv, 4);
        cxuiDrawTextBox(d,
                        font,
                        (CxUiRect){ right + w, box.y, cxuiPx(cv, FATE_COLUMN) - w, h },
                        row->fatesector,
                        CXUI_TEXT_Left | middle,
                        row->fatecolor);
    }

    if (width != WIDTH_Narrow && !strEmpty(row->price)) {
        int32 w = cxuiFontAdvance(font, row->price), gap = cxuiPx(cv, 6);
        cxuiDrawTextBox(d,
                        font,
                        (CxUiRect){ right - gap - w, box.y, w, h },
                        row->price,
                        CXUI_TEXT_Right | middle,
                        colorPrice);
        right -= w + gap * 2;
    }

    uiTextDrawFit(d,
                  font,
                  (CxUiRect){ x, box.y, right - x, h },
                  row->name,
                  CXUI_TEXT_Left | middle,
                  row->color);
}

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    RunSummaryPanel* self = stvlNextPtr(cvars);
    CxUiSize sz           = cxuiDrawSize(ev->draw);
    SummaryWidth width    = panelWidth(self);

    cxuiDrawFill(ev->draw, 0, 0, sz.w, sz.h, colorPanel);

    int32 y = -(int32)cxuiDScrollBarPos(self->scroll);
    foreach (sarray, idx, SummaryRow*, row, self->rows) {
        CxUiRect box = { 0, y, sz.w, rowHeight(self, row, width) };
        y += box.h;
        if (y <= 0)
            continue;
        if (box.y >= sz.h)
            break;
        if (row->bar)
            drawBar(self, ev->draw, row, width, box);
        else
            drawLine(self, ev->draw, row, width, box, idx == self->hover);
    }

    return CXUI_Handled;
}

// -------- Events

static bool postedScroll(stvlist* cvars, stvlist* args)
{
    RunSummaryPanel* self = stvlAtObj(cvars, 0, RunSummaryPanel);
    updateScroll(self);
    cxuiCanvasInvalidateAll(self->canvas);
    return true;
}

static CxUiResult onResize(stvlist* cvars, CxUiResizeEvent* ev)
{
    RunSummaryPanel* self = stvlNextPtr(cvars);
    // the scroll bar can't be shown while the window is being laid out
    cxuiPost(closureCreate(postedScroll, stvar(object, self)));
    cxuiCanvasInvalidateAll(self->canvas);
    return CXUI_Default;
}

static CxUiResult onScroll(stvlist* cvars, CxUiScrollEvent* ev)
{
    scrolled(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static CxUiResult onWheel(stvlist* cvars, CxUiWheelEvent* ev)
{
    RunSummaryPanel* self = stvlNextPtr(cvars);
    cxuiDScrollBarSetPos(self->scroll,
                         cxuiDScrollBarPos(self->scroll) +
                             (int32)(ev->dy * SCROLL_LINES * cxuiPx(self->canvas, LINE_HEIGHT)));
    scrolled(self);
    setHover(self, rowAt(self, ev->y));
    return CXUI_Handled;
}

static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    RunSummaryPanel* self = stvlNextPtr(cvars);
    int32 row             = ev->action == CXUI_MOUSE_Leave ? -1 : rowAt(self, ev->y);

    if (row != self->hover)
        setHover(self, row);

    // a bar folds away the lines of its sector
    if (ev->button == CXUI_BTN_Left &&
        (ev->action == CXUI_MOUSE_Down || ev->action == CXUI_MOUSE_DoubleClick) && row >= 0 &&
        self->rows.a[row]->bar) {
        int64 sectorpoint = self->rows.a[row]->sectorpoint;
        if (!saFindRemove(&self->folded, int64, sectorpoint))
            saPush(&self->folded, int64, sectorpoint);
        self->follow = false;
        rebuild(self);
    }
    return CXUI_Handled;
}

void RunSummaryPanel_onUpdate(_In_ RunSummaryPanel* self, _In_opt_ strref event, stvlist* params)
{
    rebuild(self);
}

extern bool Panel_update(_In_ Panel* self);   // parent
#define parent_update() Panel_update((Panel*)(self))
bool RunSummaryPanel_update(_In_ RunSummaryPanel* self)
{
    rebuild(self);
    return true;
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool RunSummaryPanel_make(_In_ RunSummaryPanel* self)
{
    self->canvas = cxuiCanvasCreate(NULL);
    cxuiWidgetSetExpand(self->canvas, CXUI_EXPAND_Both);
    cxuiOnPaint(self->canvas, onPaint, stvar(ptr, self));
    cxuiOnResize(self->canvas, onResize, stvar(ptr, self));
    cxuiOnWheel(self->canvas, onWheel, stvar(ptr, self));
    cxuiOnMouse(self->canvas, onMouse, stvar(ptr, self));

    self->scroll = cxuiDScrollBarCreate(
        &(CxUiDScrollBarDesc){ .orient = CXUI_ORIENT_V, .autoHide = true });
    CxUiPalette* dark = cxuiPaletteDark();
    CxUiPalette* pal  = cxuiPaletteClone(dark);
    cxuiPaletteSetColor(pal, CXUI_PAL_ScrollTrack, colorPanel);
    cxuiWidgetSetPalette(self->scroll, pal);
    objRelease(&pal);
    objRelease(&dark);
    cxuiOnScroll(self->scroll, onScroll, stvar(ptr, self));

    self->box = cxuiBoxCreate(NULL);
    cxuiWidgetSetExpand(self->box, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->box, self->canvas);
    cxuiContainerAppend(self->box, self->scroll);
    self->h = objAcquire(CxUiWidget(self->box));

    ssuiListen(self->ui, self, RunSummaryPanel_onUpdate, _S"Summary_Update");

    rebuild(self);
    return parent_make();
}

void RunSummaryPanel_destroy(_In_ RunSummaryPanel* self)
{
    // Autogen begins -----
    objRelease(&self->box);
    objRelease(&self->canvas);
    objRelease(&self->scroll);
    objRelease(&self->barfont);
    saDestroy(&self->rows);
    saDestroy(&self->folded);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/runsummary/runsummarypanel.auto.inc"
// clang-format on
// Autogen ends -------
