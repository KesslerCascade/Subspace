// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/summaryimage/summaryimage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/utils/compare.h>
#include "gamedata/gamedata.h"
#include "run/hulltracker.h"
#include "run/runinfo.h"
#include "run/scraptracker.h"
#include "ui/panel/hullgraph/hullseries.h"
#include "ui/panel/runsummary/summarytext.h"
#include "ui/panel/runsummary/upgradestrip.h"
#include "ui/subspaceui.h"
#include "ui/summaryimage/share.h"
#include "ui/util/runtext.h"
#include "ui/widget/bars.h"
#include "ui/widget/colors.h"
#include "ui/widget/uitext.h"

// Sizes are in pixels: the picture is the same whatever screen it is made on
#define MIN_WIDTH 760
#define ASPECT_W 16          // the widest shape, unless it is no wider than MIN_WIDTH
#define ASPECT_H 9
#define PAD 10
#define HEADER_HEIGHT 68
#define SHIP_WIDTH 110
#define SHIP_HEIGHT 56
#define STATS_HEIGHT 48

#define AXIS_WIDTH 44        // left of the columns, for the numbers of the graphs
#define COLUMN_MIN 152
#define COLUMN_MAX 252
#define COLUMNS_FEW 5        // what fits in about MIN_WIDTH
#define EDGE 4               // right of the columns, or on both sides without graphs

#define TITLE_HEIGHT 26
#define LEGEND_ROW 18
#define LEGEND_SAMPLE 10
#define SCRAP_HEIGHT 154     // at least
#define HULL_HEIGHT 114
#define GRAPH_TOP 10
#define GRAPH_BOTTOM 6

#define BAR_LINE 18
#define BAR_PAD 2
#define BAR_ICON 16
#define LINE_HEIGHT 20
#define LINE_ICON 30
#define LINE_ICON_HEIGHT 18
#define FATE_WIDTH 28
#define START_ICON 26
#define START_GAP 16
#define FOOTER_HEIGHT 24

#define SUBSPACE_URL _S"https://kesslercascade.github.io/Subspace/"

static const CxUiColor colorHeader    = CXUI_HEX(0x000080);
static const CxUiColor colorDim       = CXUI_HEX(0xc8d0ff);
static const CxUiColor colorNumber    = CXUI_HEX(0xa8b4ff);
static const CxUiColor colorStat      = CXUI_HEX(0x2a2a2a);
static const CxUiColor colorStatName  = CXUI_HEX(0xb8b8b8);
static const CxUiColor colorLine      = CXUI_HEX(0x383838);
static const CxUiColor colorRowEdge   = CXUI_HEX(0x2c2c2c);
static const CxUiColor colorDivider   = CXUI_HEX(0x101010);
static const CxUiColor colorLabel     = CXUI_HEX(0xd8d8d8);
static const CxUiColor colorStart     = CXUI_HEX(0x2a2a3c);
static const CxUiColor colorVictory   = CXUI_HEX(0x80ff80);
static const CxUiColor colorDefeat    = CXUI_HEX(0xff6060);
static const CxUiColor colorAbandoned = CXUI_HEX(0xffff80);
static const CxUiColor colorBlack     = CXUI_HEX(0x000000);

static const BarStyle styleRewards = { CXUI_HEX(0xc82828), 70, true, true };
static const BarStyle styleItems   = { CXUI_HEX(0x28a828), 70, true, true };

const SummaryImagePartInfo summaryImageParts[SIP_Count] = {
    [SIP_Ship]           = { "ship", "summaryimage_part_ship", SIP_Count },
    [SIP_Seed]           = { "seed", "summaryimage_part_seed", SIP_Count },
    [SIP_Stats]          = { "stats", "summaryimage_part_stats", SIP_Count },
    [SIP_Score]          = { "score", "summaryimage_stat_score", SIP_Stats },
    [SIP_Duration]       = { "duration", "summaryimage_stat_duration", SIP_Stats },
    [SIP_ScrapCollected] = { "scrapcollected", "summaryimage_stat_scrap", SIP_Stats },
    [SIP_Beacons]        = { "beacons", "summaryimage_stat_beacons", SIP_Stats },
    [SIP_Ships]          = { "ships", "summaryimage_stat_ships", SIP_Stats },
    [SIP_Crew]           = { "crew", "summaryimage_stat_crew", SIP_Stats },
    [SIP_Damage]         = { "damage", "summaryimage_stat_damage", SIP_Stats },
    [SIP_Scrap]          = { "scrap", "summaryimage_part_scrap", SIP_Count },
    [SIP_Hull]           = { "hull", "summaryimage_part_hull", SIP_Count },
    [SIP_Resources]      = { "resources", "summaryimage_part_resources", SIP_Count },
    [SIP_Upgrades]       = { "upgrades", "summaryimage_part_upgrades", SIP_Count },
    [SIP_Events]         = { "events", "summaryimage_part_events", SIP_Count },
    [SIP_Start]          = { "start", "summaryimage_part_start", SIP_Count },
    [SIP_Footer]         = { "footer", "summaryimage_part_footer", SIP_Count },
    [SIP_FtlVersion]     = { "ftlversion", "summaryimage_part_ftlversion", SIP_Footer },
};

// -------- What is in it

_objfactory_guaranteed SummaryImageSector* SummaryImageSector_create(int64 sectorpoint)
{
    SummaryImageSector* self;
    self = objInstCreate(SummaryImageSector);

    self->sectorpoint = sectorpoint;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool SummaryImageSector_init(_In_ SummaryImageSector* self)
{
    // Autogen begins -----
    saInit(&self->lines, object, 1);
    return true;
    // Autogen ends -------
}

intptr SummaryImageSector_cmp(_In_ SummaryImageSector* self, SummaryImageSector* other,
                              uint32 flags)
{
    devAssert(objClsInfo(self) == objClsInfo(other));

    return stCmp(int64, self->sectorpoint, other->sectorpoint);
}

static void addStatText(SummaryImage* self, SummaryImagePart part, strref text)
{
    strref title       = langGet(self->ss, (strref)summaryImageParts[part].text);
    StatLayoutInfo* li = statlayoutinfoCreate(title, text, false);
    saPushC(&self->stats, object, &li);
}

static void addStat(SummaryImage* self, SummaryImagePart part, int32 value)
{
    if (!self->parts[part])
        return;

    string text = 0;
    strFromInt32(&text, value, 10);
    addStatText(self, part, text);
    strDestroy(&text);
}

static void addDuration(SummaryImage* self, int64 time)
{
    string text   = 0;
    int32 minutes = (int32)(time / timeS(60));
    if (minutes >= 60) {
        strFormat(&text,
                  langGet(self->ss, _S"summaryimage_hours"),
                  stvar(int32, minutes / 60),
                  stvar(int32, minutes % 60));
    } else {
        strFormat(&text, langGet(self->ss, _S"summaryimage_minutes"), stvar(int32, minutes));
    }
    addStatText(self, SIP_Duration, text);
    strDestroy(&text);
}

// Finds a sector's column, or adds one
static SummaryImageSector* addSector(SummaryImage* self, int64 sectorpoint)
{
    foreach (sarray, idx, SummaryImageSector*, sec, self->sectors) {
        if (sec->sectorpoint == sectorpoint)
            return sec;
    }

    SummaryImageSector* ret = summaryimagesectorCreate(sectorpoint);
    int32 at                = saPushC(&self->sectors, object, &ret);
    return self->sectors.a[at];
}

static void addSeries(SummaryImage* self, sa_BarSeries* list, strref name, BarStyle style)
{
    BarSeries* s = barseriesCreate(langGet(self->ss, name), style, saSize(self->sectors));
    saPushC(list, object, &s);
}

// Takes out the series that have no values, so that the legend doesn't have them
static void trimSeries(sa_BarSeries* list)
{
    for (int32 i = saSize(*list) - 1; i >= 0; i--) {
        bool used = false;
        foreach (sarray, idx, int32, value, list->a[i]->values) {
            used = used || value > 0;
        }
        if (!used)
            saRemove(list, i);
    }
}

static void loadScrap(SummaryImage* self, RunInfo* run)
{
    ScrapTracker* tracker = runinfoGetScrap(run);
    if (!tracker)
        return;

    addSeries(self, &self->scrap, _S"scrapsource_rewards", styleRewards);
    addSeries(self, &self->scrap, _S"scrapsource_items", styleItems);
    foreach (sarray, idx, SummaryImageSector*, sec, self->sectors) {
        ScrapTotals total = { 0 };
        scraptrackerGetSector(tracker, sec->sectorpoint, &total);
        self->scrap.a[0]->values.a[idx] = total.rewards;
        self->scrap.a[1]->values.a[idx] = total.dropvalue;
    }
    trimSeries(&self->scrap);
    objRelease(&tracker);
}

static void loadHull(SummaryImage* self, RunInfo* run)
{
    HullTracker* tracker = runinfoGetHull(run);
    if (!tracker)
        return;

    for (int i = 0; i < HGS_Count; i++)
        addSeries(self, &self->hull, (strref)hullSeries[i].name, hullSeries[i].style);
    foreach (sarray, idx, SummaryImageSector*, sec, self->sectors) {
        HullTotals total = { 0 };
        hulltrackerGetSector(tracker, sec->sectorpoint, &total);
        for (int i = 0; i < HGS_Count; i++)
            self->hull.a[i]->values.a[idx] = hullSeriesValue(&total, i);
    }
    trimSeries(&self->hull);
    objRelease(&tracker);
}

// The texts in the header and the statistics
static void loadInfo(SummaryImage* self, GameData* data, RunInfo* run)
{
    int64 played = self->parts[SIP_Duration] ? runinfoPlayTime(run) : -1;

    withReadLock (&run->lock) {
        strDup(&self->shipid, run->shipType);
        strDup(&self->shipname, run->shipName);
        runTextShip(&self->shiptype, self->ss, run);
        strDup(&self->difficulty, runTextDifficulty(self->ss, run));
        if (run->result != RUN_Victory)
            runTextSector(&self->sector, self->ss, data, run);
        if (self->parts[SIP_Seed])
            runTextSeed(&self->seed, self->ss, run);
        strDup(&self->result, runTextResult(self->ss, run));
        self->resultcolor = run->result == RUN_Victory ? colorVictory :
            run->result == RUN_Defeat                  ? colorDefeat :
                                                         colorAbandoned;

        if (self->parts[SIP_FtlVersion])
            strDup(&self->ftlversion, run->ftlVersion);

        addStat(self, SIP_Score, runinfoScore(run));
        if (played >= 0)
            addDuration(self, played);
        addStat(self, SIP_ScrapCollected, runinfoScrapTotal(run));
        addStat(self, SIP_Beacons, runinfoBeaconTotal(run));
        addStat(self, SIP_Ships, run->shipsDefeated);
        addStat(self, SIP_Crew, run->crewHired);
        if (run->damageTaken >= 0)
            addStat(self, SIP_Damage, run->damageTaken);
    }
}

static void addLines(SummaryImage* self, GameData* data, sa_SummaryRow* out, sa_SummaryLine lines,
                     SummaryFate from)
{
    foreach (sarray, idx, SummaryLine*, line, lines) {
        if (line->fate >= from) {
            SummaryRow* row = summaryrowCreateLine(self->ss, data, line);
            saPushC(out, object, &row);
        }
    }
}

static void loadSectors(SummaryImage* self, GameData* data, RunInfo* run)
{
    sa_int64 list;
    saInit(&list, int64, 8);
    runinfoListSectors(run, &list);
    foreach (sarray, idx, int64, sectorpoint, list) {
        addSector(self, sectorpoint);
    }
    saDestroy(&list);

    SummaryTracker* summary = runinfoGetSummary(run);
    if (summary) {
        withReadLock (&summary->lock) {
            foreach (sarray, idx, SummarySector*, sec, summary->sectors) {
                SummaryImageSector* s = addSector(self, sec->sectorpoint);
                s->bar                = summaryrowCreateSector(self->ss, data, run, sec);
                self->resources       = self->resources || sec->totals.haveresources;
                if (self->parts[SIP_Upgrades])
                    s->upgrades = summaryrowCreateUpgrades(self->ss, data, sec);
                if (self->parts[SIP_Events])
                    addLines(self, data, &s->lines, sec->lines, SUMFATE_None);
            }
            // only what didn't last, as in the panel
            if (self->parts[SIP_Start])
                addLines(self, data, &self->start, summary->start, SUMFATE_Sold);
        }
        objRelease(&summary);
    }

    // sectors that the log has nothing about
    foreach (sarray, idx, SummaryImageSector*, s, self->sectors) {
        if (!s->bar) {
            SummarySector* sec = summarysectorCreate(s->sectorpoint);
            s->bar             = summaryrowCreateSector(self->ss, data, run, sec);
            objRelease(&sec);
        }
    }
}

static CxUiFont* makeFont(float32 px, uint32 flags)
{
    return cxuiFontCreate(&(CxUiFontDesc){ .size = -px, .flags = flags }, 1.0f);
}

static int32 drawAll(SummaryImage* self, CxUiDraw* d);

// How much taller the picture has to be so that it isn't too wide for its height
static int32 missingHeight(SummaryImage* self)
{
    return max((self->width * ASPECT_H + ASPECT_W - 1) / ASPECT_W - drawAll(self, NULL), 0);
}

// Services shrink a picture to fit its width, so a wide and flat one is hard to read there. The
// graphs grow to prevent that. Without graphs above them, the sectors go in several rows.
static void layout(SummaryImage* self)
{
    bool graphs       = saSize(self->scrap) > 0 || saSize(self->hull) > 0;
    int32 n           = max(saSize(self->sectors), 1);
    self->left        = graphs ? AXIS_WIDTH : EDGE;
    self->scrapheight = SCRAP_HEIGHT;
    self->hullheight  = HULL_HEIGHT;

    for (int32 rows = 1;; rows++) {
        self->perrow = (n + rows - 1) / rows;
        self->column = clamp((MIN_WIDTH - self->left - EDGE) / self->perrow, COLUMN_MIN, COLUMN_MAX);
        self->width  = max(self->left + self->column * self->perrow + EDGE, MIN_WIDTH);
        if (graphs || self->perrow <= COLUMNS_FEW || missingHeight(self) == 0)
            break;
    }

    if (graphs) {
        int32 add   = missingHeight(self);
        int32 scrap = saSize(self->hull) == 0 ? add :
            saSize(self->scrap) == 0          ? 0 :
                                                add * SCRAP_HEIGHT / (SCRAP_HEIGHT + HULL_HEIGHT);
        self->scrapheight += scrap;
        self->hullheight += add - scrap;
    }
}

_objfactory_guaranteed SummaryImage* SummaryImage_create(SubspaceUI* ui, RunInfo* run)
{
    SummaryImage* self;
    self = objInstCreate(SummaryImage);

    self->ss = ui->ss;
    self->ui = ui;
    for (int i = 0; i < SIP_Count; i++) {
        SummaryImagePart parent = summaryImageParts[i].parent;
        self->parts[i]          = summaryImageHasPart(self->ss, i) &&
            (parent == SIP_Count || self->parts[parent]);
    }

    objInstInit(self);

    self->font    = makeFont(12, 0);
    self->bold    = makeFont(12, CXUI_FONT_Bold);
    self->small   = makeFont(11, 0);
    self->heading = makeFont(14, CXUI_FONT_Bold);
    self->value   = makeFont(17, CXUI_FONT_Bold);
    self->title   = makeFont(20, CXUI_FONT_Bold);

    // without the game's files the names in the log have to do
    GameData* data = subspaceData(self->ss);
    if (!data)
        data = gamedataCreate();
    loadInfo(self, data, run);
    loadSectors(self, data, run);
    if (self->parts[SIP_Scrap])
        loadScrap(self, run);
    if (self->parts[SIP_Hull])
        loadHull(self, run);
    objRelease(&data);

    layout(self);
    return self;
}

_objinit_guaranteed bool SummaryImage_init(_In_ SummaryImage* self)
{
    // Autogen begins -----
    saInit(&self->stats, object, 1);
    saInit(&self->sectors, object, 1, SA_Sorted);
    saInit(&self->start, object, 1);
    saInit(&self->scrap, object, 1);
    saInit(&self->hull, object, 1);
    return true;
    // Autogen ends -------
}

// -------- Drawing. Functions that return a height only measure if there is nothing to draw on.

// Draws a picture that has the right size already in the middle of a box
static void drawImageIn(CxUiDraw* d, CxUiImage* img, CxUiRect box)
{
    if (!img)
        return;
    CxUiSize sz = cxuiImageSize(img);
    cxuiDrawImage(d,
                  img,
                  NULL,
                  (CxUiRect){ box.x + (box.w - sz.w) / 2, box.y + (box.h - sz.h) / 2, sz.w, sz.h });
}

static int32 imageWidth(CxUiImage* img)
{
    return img ? cxuiImageSize(img).w : 0;
}

// Draws text at the right end of a box, and returns the width it takes with a gap
static int32 drawRight(CxUiDraw* d, CxUiFont* font, CxUiRect box, strref text, CxUiColor color)
{
    if (strEmpty(text))
        return 0;
    int32 w = min(cxuiFontAdvance(font, text), box.w);
    uiTextDrawFit(d,
                  font,
                  (CxUiRect){ box.x + box.w - w, box.y, w, box.h },
                  text,
                  CXUI_TEXT_Right | CXUI_TEXT_Middle,
                  color);
    return w + 14;
}

static void drawHeader(SummaryImage* self, CxUiDraw* d)
{
    flags_t left = CXUI_TEXT_Left | CXUI_TEXT_Middle;
    int32 x      = PAD;
    cxuiDrawFill(d, 0, 0, self->width, HEADER_HEIGHT, colorHeader);

    CxUiImage* ship = self->parts[SIP_Ship] ?
        ssuiGameImage(self->ui, _S"Ship", self->shipid, 1.0f, SHIP_WIDTH, SHIP_HEIGHT) :
        NULL;
    if (ship) {
        int32 w = imageWidth(ship);
        drawImageIn(d, ship, (CxUiRect){ x, 0, w, HEADER_HEIGHT });
        x += w + 14;
    }

    CxUiRect upper = { x, 9, self->width - x - PAD, 26 };
    CxUiRect lower = { x, 35, self->width - x - PAD, 24 };

    CxUiRect right = upper;
    right.w -= drawRight(d, self->title, right, self->result, self->resultcolor);
    right.w -= drawRight(d,
                         self->heading,
                         (CxUiRect){ right.x + right.w / 3, right.y + 2, right.w * 2 / 3, right.h },
                         self->sector,
                         colorDim);
    uiTextDrawFit(d, self->title, right, self->shipname, left, colorText);

    lower.w -= drawRight(d, self->heading, lower, self->seed, colorDim);
    uiTextDrawFit(d, self->heading, lower, self->shiptype, left, colorText);
    int32 typew = cxuiFontAdvance(self->heading, self->shiptype) + 12;
    uiTextDrawFit(d,
                  self->heading,
                  (CxUiRect){ lower.x + typew, lower.y, lower.w - typew, lower.h },
                  self->difficulty,
                  left,
                  colorDim);
}

static void drawStats(SummaryImage* self, CxUiDraw* d, int32 y)
{
    int32 n = saSize(self->stats);
    cxuiDrawFill(d, 0, y, self->width, STATS_HEIGHT, colorLine);
    foreach (sarray, idx, StatLayoutInfo*, li, self->stats) {
        int32 x1 = self->width * idx / n, x2 = self->width * (idx + 1) / n;
        int32 w = x2 - x1 - (idx < n - 1 ? 1 : 0);
        cxuiDrawFill(d, x1, y, w, STATS_HEIGHT - 1, colorStat);
        uiTextDrawFit(d,
                      self->value,
                      (CxUiRect){ x1, y + 5, w, 21 },
                      li->value,
                      CXUI_TEXT_Center | CXUI_TEXT_Middle,
                      colorText);
        uiTextDrawFit(d,
                      self->small,
                      (CxUiRect){ x1, y + 26, w, 16 },
                      li->title,
                      CXUI_TEXT_Center | CXUI_TEXT_Middle,
                      colorStatName);
    }
}

static int32 legendWidth(SummaryImage* self, BarSeries* s)
{
    return LEGEND_SAMPLE + 4 + cxuiFontAdvance(self->small, s->name) + 11;
}

static void drawLegendRow(SummaryImage* self, CxUiDraw* d, int32 y, sa_BarSeries list, int32 from,
                          int32 to, int32 w)
{
    int32 x = self->width - PAD + 11 - w;
    for (int32 i = from; i < to; i++) {
        BarSeries* s = list.a[i];
        cxuiDrawFill(d,
                     x,
                     y + (LEGEND_ROW - LEGEND_SAMPLE) / 2,
                     LEGEND_SAMPLE,
                     LEGEND_SAMPLE,
                     s->style.color);
        cxuiDrawTextBox(d,
                        self->small,
                        (CxUiRect){ x + LEGEND_SAMPLE + 4, y, self->width, LEGEND_ROW },
                        s->name,
                        CXUI_TEXT_Left | CXUI_TEXT_Middle,
                        colorLabel);
        x += legendWidth(self, s);
    }
}

// The title and beside it the legend, in as many rows as that needs. Just one series needs none.
static int32 drawGraphTitle(SummaryImage* self, CxUiDraw* d, int32 y, strref title,
                            sa_BarSeries list)
{
    int32 room = self->width - PAD * 2 - cxuiFontAdvance(self->heading, title) - 20;
    int32 rows = 0, from = 0, w = 0, n = saSize(list) > 1 ? saSize(list) : 0;

    if (d)
        cxuiDrawTextBox(d,
                        self->heading,
                        (CxUiRect){ PAD, y + 4, self->width, TITLE_HEIGHT - 6 },
                        title,
                        CXUI_TEXT_Left | CXUI_TEXT_Middle,
                        colorText);

    for (int32 i = 0; i <= n; i++) {
        int32 add = i < n ? legendWidth(self, list.a[i]) : 0;
        if (i == n || (i > from && w + add > room)) {
            if (d && n > 0)
                drawLegendRow(self, d, y + 5 + rows * LEGEND_ROW, list, from, i, w);
            rows++;
            from = i;
            w    = 0;
        }
        w += add;
    }
    return TITLE_HEIGHT + (rows - 1) * LEGEND_ROW;
}

// Black or white, whichever is easier to read on a color
static CxUiColor inkOn(CxUiColor c)
{
    return c.r * 299 + c.g * 587 + c.b * 114 > 130000 ? colorBlack : colorText;
}

static void drawBars(SummaryImage* self, CxUiDraw* d, CxUiRect plot, sa_BarSeries list, int32 top)
{
    CxUiFontMetrics fm;
    cxuiFontMetrics(self->small, &fm);
    string temp = 0;

    foreach (sarray, sidx, BarSeries*, s, list) {
        foreach (sarray, i, int32, value, s->values) {
            int32 from, to;
            if (value <= 0)
                continue;
            barSpan(list, sidx, i, &from, &to);
            int32 w  = self->column * s->style.width / 100;
            int32 x  = plot.x + self->column * i + (self->column - w) / 2;
            int32 y1 = plot.y + plot.h - (int32)((int64)plot.h * to / top);
            int32 y2 = plot.y + plot.h - (int32)((int64)plot.h * from / top);
            cxuiDrawFill(d, x, y1, w, y2 - y1, s->style.color);

            if (s->style.labels && y2 - y1 >= fm.height - 3) {
                strFromInt32(&temp, value, 10);
                cxuiDrawTextBox(d,
                                self->small,
                                (CxUiRect){ x, y1 + (y2 - y1 - fm.height) / 2, w, fm.height },
                                temp,
                                CXUI_TEXT_Center,
                                inkOn(s->style.color));
            }
        }
    }
    strDestroy(&temp);
}

static int32 drawGraph(SummaryImage* self, CxUiDraw* d, int32 y, strref title, sa_BarSeries list,
                       int32 height)
{
    if (saSize(list) == 0)
        return 0;

    int32 ret = drawGraphTitle(self, d, y, title, list);
    if (!d)
        return ret + GRAPH_TOP + height + GRAPH_BOTTOM;

    int32 ncat    = saSize(self->sectors);
    CxUiRect plot = { self->left, y + ret + GRAPH_TOP, self->column * ncat, height };
    int32 top     = barTop(list, ncat);
    int32 step    = barTickStep(top, height, 22);
    string temp   = 0;
    for (int32 v = 0; v <= top; v += step) {
        int32 at = plot.y + height - (int32)((int64)height * v / top);
        if (v > 0)
            cxuiDrawFill(d, plot.x, at, plot.w, 1, colorLine);
        strFromInt32(&temp, v, 10);
        cxuiDrawTextBox(d,
                        self->small,
                        (CxUiRect){ 0, at - 10, plot.x - 7, 20 },
                        temp,
                        CXUI_TEXT_Right | CXUI_TEXT_Middle,
                        colorLabel);
    }
    strDestroy(&temp);

    drawBars(self, d, plot, list, top);
    cxuiDrawFill(d, plot.x, plot.y - 4, 1, height + 5, colorText);
    cxuiDrawFill(d, plot.x, plot.y + height, plot.w, 1, colorText);
    return ret + GRAPH_TOP + height + GRAPH_BOTTOM;
}

static void drawCell(SummaryImage* self, CxUiDraw* d, CxUiImage* img, strref text, CxUiColor color,
                     CxUiRect box)
{
    int32 w = imageWidth(img);
    drawImageIn(d, img, (CxUiRect){ box.x, box.y, w, box.h });
    cxuiDrawTextBox(d,
                    self->font,
                    (CxUiRect){ box.x + w + 3, box.y, box.w, box.h },
                    text,
                    CXUI_TEXT_Left | CXUI_TEXT_Middle,
                    color);
}

static CxUiImage* resourceImage(SummaryImage* self, strref name)
{
    return ssuiGameImage(self->ui, _S"Resource", name, 1.0f, BAR_ICON * 2, BAR_ICON);
}

static int32 barHeight(SummaryImage* self)
{
    int32 lines = !self->parts[SIP_Resources] ? 1 : self->resources ? 3 : 2;
    return BAR_LINE * lines + BAR_PAD * 2;
}

static void drawNumbers(SummaryImage* self, CxUiDraw* d, SummaryRow* bar, CxUiRect box)
{
    SummaryTotals* tot = &bar->totals;
    string temp        = 0;
    // the pictures of the game have different widths
    CxUiRect cell[3];
    static const int32 at[4] = { 0, 32, 71, 100 };
    for (int i = 0; i < 3; i++) {
        int32 x1 = box.w * at[i] / 100, x2 = box.w * at[i + 1] / 100;
        cell[i] = (CxUiRect){ box.x + x1, box.y, x2 - x1, BAR_LINE };
    }

    if (bar->beacons > 0) {
        strFromInt32(&temp, bar->beacons, 10);
        drawCell(self, d, ssuiImage(self->ui, _S"beacon", 1.0f), temp, colorText, cell[0]);
    }
    if (tot->havestores) {
        strFromInt32(&temp, tot->stores, 10);
        drawCell(self, d, ssuiImage(self->ui, _S"store", 1.0f), temp, colorText, cell[1]);
    }
    if (tot->havehull) {
        strFromInt32(&temp, tot->hull, 10);
        drawCell(self,
                 d,
                 ssuiImage(self->ui, _S"hull", 1.0f),
                 temp,
                 summaryHullColor(tot->hull),
                 cell[2]);
    }

    if (tot->haveresources) {
        for (int i = 0; i < 3; i++) cell[i].y += BAR_LINE;
        summaryFormatChange(&temp, tot->fuel.end - tot->fuel.start);
        drawCell(self, d, resourceImage(self, _S"fuel"), temp, colorText, cell[0]);
        summaryFormatChange(&temp, tot->missiles.end - tot->missiles.start);
        drawCell(self, d, resourceImage(self, _S"missiles"), temp, colorText, cell[1]);
        summaryFormatChange(&temp, tot->drones.end - tot->drones.start);
        drawCell(self, d, resourceImage(self, _S"drones"), temp, colorText, cell[2]);
    }
    strDestroy(&temp);
}

static CxUiImage* rowImage(SummaryImage* self, SummaryRow* row, int32 maxw)
{
    return row->icontype ?
        ssuiGameImage(self->ui, row->icontype, row->iconname, 1.0f, maxw, LINE_ICON_HEIGHT) :
        ssuiImage(self->ui, row->image, 1.0f);
}

static void drawLine(SummaryImage* self, CxUiDraw* d, SummaryRow* row, CxUiRect box)
{
    int32 h = box.h - 1, x = box.x + LINE_ICON + 5, right = box.x + box.w;
    cxuiDrawFill(d, box.x, box.y + h, box.w, 1, colorRowEdge);
    drawImageIn(d, rowImage(self, row, LINE_ICON), (CxUiRect){ box.x + 1, box.y, LINE_ICON, h });

    if (row->fateimage) {
        right -= FATE_WIDTH;
        drawCell(self,
                 d,
                 ssuiImage(self->ui, row->fateimage, 1.0f),
                 row->fatesector,
                 row->fatecolor,
                 (CxUiRect){ right, box.y, FATE_WIDTH, h });
    }
    CxUiImage* bought = ssuiImage(self->ui, row->boughtimage, 1.0f);
    if (bought) {
        int32 w = imageWidth(bought);
        right -= w + 2;
        drawImageIn(d, bought, (CxUiRect){ right, box.y, w, h });
    }
    uiTextDrawFit(d,
                  self->font,
                  (CxUiRect){ x, box.y, right - x - 2, h },
                  row->name,
                  CXUI_TEXT_Left | CXUI_TEXT_Middle,
                  row->color);
}

static void drawSector(SummaryImage* self, CxUiDraw* d, SummaryImageSector* sec, int32 striph,
                       CxUiRect box)
{
    SummaryRow* bar = sec->bar;
    int32 barh = barHeight(self), x = box.x + 6, y = box.y + BAR_PAD, right = box.x + box.w - 3;

    cxuiDrawFill(d, box.x + 1, box.y, box.w - 1, barh, colorHeader);
    int32 numw = max(cxuiFontAdvance(self->bold, bar->number) + 5, 17);
    cxuiDrawTextBox(d,
                    self->bold,
                    (CxUiRect){ x, y, numw, BAR_LINE },
                    bar->number,
                    CXUI_TEXT_Left | CXUI_TEXT_Middle,
                    colorNumber);
    uiTextDrawFit(d,
                  self->bold,
                  (CxUiRect){ x + numw, y, right - x - numw, BAR_LINE },
                  bar->mediumname,
                  CXUI_TEXT_Left | CXUI_TEXT_Middle,
                  colorText);
    if (self->parts[SIP_Resources])
        drawNumbers(self, d, bar, (CxUiRect){ x, y + BAR_LINE, right - x, BAR_LINE });

    y = box.y + barh;
    if (striph > 0)
        upgradeStripDraw(self->ui,
                         d,
                         self->font,
                         sec->upgrades,
                         (CxUiRect){ box.x + 1, y, box.w - 1, striph },
                         box.w - 1,
                         1.0f);
    y += striph;
    foreach (sarray, idx, SummaryRow*, row, sec->lines) {
        drawLine(self, d, row, (CxUiRect){ box.x + 1, y, box.w - 1, LINE_HEIGHT });
        y += LINE_HEIGHT;
    }
    cxuiDrawFill(d, box.x, box.y, 1, box.h, colorDivider);
}

// Each row is as tall as its sector with the most lines, and has as much room for upgrades in all
static int32 drawSectors(SummaryImage* self, CxUiDraw* d, int32 y)
{
    int32 n = saSize(self->sectors), ret = 0;
    for (int32 from = 0; from < n; from += self->perrow) {
        int32 to = min(from + self->perrow, n), lines = 0, strip = 0;
        for (int32 i = from; i < to; i++) {
            SummaryImageSector* sec = self->sectors.a[i];
            lines                   = max(lines, saSize(sec->lines));
            if (sec->upgrades)
                strip = max(strip, upgradeStripHeight(sec->upgrades, self->column - 1, 1.0f));
        }

        int32 h = barHeight(self) + strip + lines * LINE_HEIGHT;
        for (int32 i = from; d && i < to; i++) {
            drawSector(self,
                       d,
                       self->sectors.a[i],
                       strip,
                       (CxUiRect){ self->left + self->column * (i - from),
                                   y + ret + 4,
                                   self->column,
                                   h });
        }
        ret += h + 4;
    }
    return ret;
}

// In as many rows as it needs
static int32 drawStart(SummaryImage* self, CxUiDraw* d, int32 y)
{
    if (saSize(self->start) == 0)
        return 0;

    strref title = langGet(self->ss, _S"summary_start");
    int32 x = PAD, top = y + 9;
    if (d) {
        cxuiDrawFill(d, 0, y + 6, self->width, drawStart(self, NULL, y) - 6, colorStart);
        cxuiDrawTextBox(d,
                        self->bold,
                        (CxUiRect){ x, top, self->width, LINE_HEIGHT },
                        title,
                        CXUI_TEXT_Left | CXUI_TEXT_Middle,
                        colorText);
    }
    x += cxuiFontAdvance(self->bold, title) + START_GAP;

    foreach (sarray, idx, SummaryRow*, row, self->start) {
        CxUiImage* fate = ssuiImage(self->ui, row->fateimage, 1.0f);
        int32 namew     = cxuiFontAdvance(self->font, row->name) + 5;
        int32 w         = START_ICON + 4 + namew + imageWidth(fate) + 3 +
            cxuiFontAdvance(self->font, row->fatesector);
        if (x + w > self->width - PAD && x > PAD) {
            x = PAD;
            top += LINE_HEIGHT;
        }
        if (d) {
            CxUiRect box = { x, top, START_ICON, LINE_HEIGHT };
            drawImageIn(d, rowImage(self, row, START_ICON), box);
            box.x += START_ICON + 4;
            box.w = namew;
            cxuiDrawTextBox(d,
                            self->font,
                            box,
                            row->name,
                            CXUI_TEXT_Left | CXUI_TEXT_Middle,
                            row->color);
            box.x += namew;
            box.w = FATE_WIDTH;
            drawCell(self, d, fate, row->fatesector, row->fatecolor, box);
        }
        x += w + START_GAP;
    }
    return top + LINE_HEIGHT + 3 - y;
}

static void drawFooter(SummaryImage* self, CxUiDraw* d, int32 y)
{
    CxUiRect box = { PAD, y, self->width - PAD * 2, FOOTER_HEIGHT };
    box.w -= drawRight(d, self->small, box, SUBSPACE_URL, colorDim);
    string text = 0;
    if (strEmpty(self->ftlversion))
        strDup(&text, langGet(self->ss, _S"summaryimage_footer"));
    else
        strFormat(&text,
                  langGet(self->ss, _S"summaryimage_footer_version"),
                  stvar(string, self->ftlversion));
    uiTextDrawFit(d,
                  self->small,
                  box,
                  text,
                  CXUI_TEXT_Left | CXUI_TEXT_Middle,
                  colorStatName);
    strDestroy(&text);
}

static int32 drawAll(SummaryImage* self, CxUiDraw* d)
{
    int32 y = HEADER_HEIGHT;
    if (d) {
        cxuiDrawFill(d, 0, 0, cxuiDrawSize(d).w, cxuiDrawSize(d).h, colorPanel);
        drawHeader(self, d);
    }
    if (saSize(self->stats) > 0) {
        if (d)
            drawStats(self, d, y);
        y += STATS_HEIGHT;
    }
    y += drawGraph(self,
                   d,
                   y,
                   langGet(self->ss, _S"panel_scrapgraph"),
                   self->scrap,
                   self->scrapheight);
    y += drawGraph(self,
                   d,
                   y,
                   langGet(self->ss, _S"summaryimage_hull"),
                   self->hull,
                   self->hullheight);
    y += drawSectors(self, d, y);
    y += drawStart(self, d, y);
    if (self->parts[SIP_Footer]) {
        if (d)
            drawFooter(self, d, y);
        y += FOOTER_HEIGHT;
    }
    return y;
}

static void drawImage(CxUiDraw* d, void* ctx)
{
    drawAll(ctx, d);
}

_Ret_opt_valid_ CxUiImage* SummaryImage_render(_In_ SummaryImage* self)
{
    return cxuiDrawToImage(self->width, drawAll(self, NULL), 1.0f, drawImage, self);
}

// --------

static void partKey(string* out, SummaryImagePart part)
{
    strConcat(out, _S"ui/summaryimage/", (strref)summaryImageParts[part].name);
}

bool summaryImageHasPart(Subspace* ss, SummaryImagePart part)
{
    string key = 0;
    partKey(&key, part);
    bool ret = ssdVal(bool, ss->settings, key, true);
    strDestroy(&key);
    return ret;
}

void summaryImageSetPart(Subspace* ss, SummaryImagePart part, bool on)
{
    string key = 0;
    partKey(&key, part);
    ssdSet(ss->settings, key, true, stvar(bool, on));
    strDestroy(&key);
}

bool summaryImageCopy(SubspaceUI* ui)
{
    RunInfo* run = subspaceRun(ui->ss);
    if (!run)
        return false;

    SummaryImage* pic = summaryimageCreate(ui, run);
    CxUiImage* img    = summaryimageRender(pic);
    bool ret          = img && cxuiClipboardSetImage(img);
    if (!ret)
        logStr(Error, _S"Could not copy the summary image");

    objRelease(&img);
    objRelease(&pic);
    objRelease(&run);
    return ret;
}

void SummaryImageSector_destroy(_In_ SummaryImageSector* self)
{
    // Autogen begins -----
    objRelease(&self->bar);
    objRelease(&self->upgrades);
    saDestroy(&self->lines);
    // Autogen ends -------
}

void SummaryImage_destroy(_In_ SummaryImage* self)
{
    // Autogen begins -----
    strDestroy(&self->shipid);
    strDestroy(&self->shipname);
    strDestroy(&self->shiptype);
    strDestroy(&self->difficulty);
    strDestroy(&self->sector);
    strDestroy(&self->seed);
    strDestroy(&self->result);
    strDestroy(&self->ftlversion);
    saDestroy(&self->stats);
    saDestroy(&self->sectors);
    saDestroy(&self->start);
    saDestroy(&self->scrap);
    saDestroy(&self->hull);
    objRelease(&self->font);
    objRelease(&self->bold);
    objRelease(&self->small);
    objRelease(&self->heading);
    objRelease(&self->value);
    objRelease(&self->title);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/summaryimage/summaryimage.auto.inc"
// clang-format on
// Autogen ends -------
