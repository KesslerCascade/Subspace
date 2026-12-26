// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/gameinfo/gameinfopanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "feature/featureregistry.h"
#include "feature/seededruns/seededruns.h"
#include "gamedata/gamedata.h"
#include "gamemgr/gamemgr.h"
#include "ui/panel/gameinfo/statlayoutinfo.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"
#include "ui/widget/uitext.h"
#include "ui/win/mainwin.h"
#include "ui/win/seeddialog.h"

#define HEADER_HEIGHT 42
#define FOOTER_HEIGHT 22
#define ROW_HEIGHT 23

static const CxUiColor colorHeader     = CXUI_HEX(0x000080);
static const CxUiColor colorStatsLabel = CXUI_HEX(0x383838);
static const CxUiColor colorStatsLine  = CXUI_HEX(0x303030);

_objfactory_guaranteed GameInfoPanel* GameInfoPanel_create(SubspaceUI* ui)
{
    GameInfoPanel* self;
    self     = objInstCreate(GameInfoPanel);
    self->ss = ui->ss;
    self->ui = ui;
    strDup(&self->title, langGet(self->ss, _S"panel_gameinfo"));
    self->name = _S"gameinfo";
    objInstInit(self);
    return self;
}

static void onChangeSeed(SubspaceUI* ui)
{
    changeSeed(ui->ss, ui->mainw->win);
}

// Says which seed the next run will have, unless it is like without Subspace
static void updateNextSeed(GameInfoPanel* self)
{
    Subspace* ss        = self->ss;
    SeededRuns* feature = fregGet(SeededRuns, ss->freg);
    int32 seed          = 0;
    bool stable         = false;
    string name = 0, text = 0;

    if (feature && featureIsEnabled(feature))
        seededrunsGetNext(feature, &seed, &stable);

    if (seed != 0)
        seedFormat(&name, seed, stable);
    else if (stable)
        strConcat(&name, langGet(ss, _S"seededruns_random"), _S" (S)");
    if (!strEmpty(name))
        strNConcat(&text, langGet(ss, _S"seededruns_next"), _S" ", name);

    flowtextSetButtonText(self->atmenu, text);
    strDestroy(&name);
    strDestroy(&text);
}

static void playGame(SubspaceUI* ui)
{
    gmgrPlay(ui->ss->gmgr, NULL);
}

static FlowText* makeMessage(GameInfoPanel* self, strref title, int32 gap)
{
    FlowText* ret = flowtextCreate(self->ui, true);
    flowtextAdd(ret, langGet(self->ss, title), 14, true, gap);
    return ret;
}

static void drawPair(CxUiDraw* d, CxUiFont* font, int32 y, int32 h, strref left, CxUiColor leftcolor,
                     strref right)
{
    int32 pad  = (int32)(5 * cxuiDrawScale(d));
    int32 w    = cxuiDrawSize(d).w - pad * 2;
    int32 rw   = min(cxuiFontAdvance(font, right), w);
    int32 lw   = max(w - rw - pad, 0);
    flags_t how = CXUI_TEXT_Middle;

    uiTextDrawFit(d, font, (CxUiRect){ pad, y, lw, h }, left, CXUI_TEXT_Left | how, leftcolor);
    uiTextDrawFit(d,
                  font,
                  (CxUiRect){ pad + w - rw, y, rw, h },
                  right,
                  CXUI_TEXT_Right | how,
                  colorText);
}

static CxUiResult headerPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    CxUiSize sz         = cxuiDrawSize(ev->draw);
    CxUiFont* font      = uiFontFor(&self->headerfont,
                                    CxUiWidget(self->header),
                                    UI_FONT_SANS,
                                    9,
                                    CXUI_FONT_Bold);
    int32 y = (int32)(2 * cxuiDrawScale(ev->draw)), h = sz.h / 2 - y;

    cxuiDrawFill(ev->draw, 0, 0, sz.w, sz.h, colorHeader);
    drawPair(ev->draw, font, y, h, self->shipname, colorText, self->shiptype);
    drawPair(ev->draw, font, y + h, h, self->sector, colorText, self->difficulty);
    return CXUI_Handled;
}

static CxUiResult footerPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    CxUiSize sz         = cxuiDrawSize(ev->draw);
    CxUiFont* font      = uiFontFor(&self->footerfont,
                                    CxUiWidget(self->footer),
                                    UI_FONT_SANS,
                                    8,
                                    CXUI_FONT_Bold);

    cxuiDrawFill(ev->draw, 0, 0, sz.w, sz.h, colorHeader);
    drawPair(ev->draw, font, 0, sz.h, self->result, self->resultcolor, self->seed);
    return CXUI_Handled;
}

// How the statistics are arranged. Those that don't take a whole row go in one or two columns.
typedef struct StatsLayout {
    int32 cols;
    int32 rows;         // of the columns
    int32 allrows;      // with those that take a whole row
    int32 labelw[2];
    int32 rowh;
} StatsLayout;

static void statsLayout(GameInfoPanel* self, StatsLayout* out, int32 width)
{
    CxUiFont* font = cxuiWidgetFont(self->stats);
    int32 pad = cxuiPx(self->stats, 14), single = 0, widest = 0, i = 0;

    foreach (sarray, idx, StatLayoutInfo*, li, self->items) {
        widest = max(widest, cxuiFontAdvance(font, li->title));
        single += li->span ? 0 : 1;
    }
    widest += pad;

    *out         = (StatsLayout){ .rowh = cxuiPx(self->stats, ROW_HEIGHT) };
    out->cols    = width - widest > widest * 2 ? 2 : 1;
    out->rows    = (single + out->cols - 1) / out->cols;
    out->allrows = out->rows + saSize(self->items) - single;

    foreach (sarray, idx, StatLayoutInfo*, li, self->items) {
        int32 col        = li->span ? 0 : i++ / max(out->rows, 1);
        out->labelw[col] = max(out->labelw[col], cxuiFontAdvance(font, li->title) + pad);
    }
}

static void drawStat(CxUiDraw* d, CxUiFont* font, StatLayoutInfo* li, CxUiRect cell, int32 labelw)
{
    float32 scale = cxuiDrawScale(d);
    int32 line = max((int32)scale, 1), pad = (int32)(4 * scale);

    cxuiDrawFill(d, cell.x, cell.y, labelw, cell.h, colorStatsLabel);
    cxuiDrawFill(d, cell.x, cell.y + cell.h - line, cell.w, line, colorStatsLine);
    cxuiDrawTextBox(d,
                    font,
                    (CxUiRect){ cell.x, cell.y, labelw - pad, cell.h },
                    li->title,
                    CXUI_TEXT_Right | CXUI_TEXT_Middle,
                    colorText);
    uiTextDrawFit(d,
                  font,
                  (CxUiRect){ cell.x + labelw + pad, cell.y, cell.w - labelw - pad, cell.h },
                  li->value,
                  CXUI_TEXT_Left | CXUI_TEXT_Middle,
                  colorText);
}

static CxUiResult statsPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    CxUiSize sz         = cxuiDrawSize(ev->draw);
    CxUiFont* font      = cxuiWidgetFont(self->stats);
    StatsLayout lay;
    statsLayout(self, &lay, sz.w);

    cxuiDrawFill(ev->draw, 0, 0, sz.w, sz.h, colorPanel);

    int32 top = -cxuiDScrollBarPos(self->scroll);
    int32 i = 0, spanned = 0;
    int32 valuew = (sz.w - lay.labelw[0] - lay.labelw[1]) / lay.cols;
    foreach (sarray, idx, StatLayoutInfo*, li, self->items) {
        if (li->span) {
            CxUiRect cell = { 0, top + (lay.rows + spanned++) * lay.rowh, sz.w, lay.rowh };
            drawStat(ev->draw, font, li, cell, lay.labelw[0]);
        } else {
            int32 col = i / lay.rows, x = col ? lay.labelw[0] + valuew : 0;
            CxUiRect cell = { x, top + i % lay.rows * lay.rowh, lay.labelw[col] + valuew, lay.rowh };
            drawStat(ev->draw, font, li, cell, lay.labelw[col]);
            i++;
        }
    }

    return CXUI_Handled;
}

static void updateScroll(GameInfoPanel* self)
{
    CxUiSize sz = { 0 };
    StatsLayout lay;
    if (!cxuiCanvasSize(self->stats, &sz) || sz.h <= 0)
        return;

    statsLayout(self, &lay, sz.w);
    cxuiDScrollBarSetRange(self->scroll, lay.allrows * lay.rowh, sz.h);
}

static bool postedScroll(stvlist* cvars, stvlist* args)
{
    updateScroll(stvlAtObj(cvars, 0, GameInfoPanel));
    return true;
}

static CxUiResult statsResize(stvlist* cvars, CxUiResizeEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    // the scroll bar can't be shown while the window is being laid out
    cxuiPost(closureCreate(postedScroll, stvar(object, self)));
    cxuiCanvasInvalidateAll(self->stats);
    return CXUI_Default;
}

static CxUiResult statsScroll(stvlist* cvars, CxUiScrollEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    cxuiCanvasInvalidateAll(self->stats);
    return CXUI_Handled;
}

static CxUiResult statsWheel(stvlist* cvars, CxUiWheelEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    cxuiDScrollBarSetPos(self->scroll,
                         cxuiDScrollBarPos(self->scroll) +
                             (int32)(ev->dy * 3 * cxuiPx(self->stats, ROW_HEIGHT)));
    cxuiCanvasInvalidateAll(self->stats);
    return CXUI_Handled;
}

static void makeInfo(GameInfoPanel* self)
{
    self->header = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(self->header, cxuiLen(0), cxuiLen(HEADER_HEIGHT));
    cxuiWidgetSetExpand(self->header, CXUI_EXPAND_H);
    cxuiOnPaint(self->header, headerPaint, stvar(ptr, self));

    self->footer = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(self->footer, cxuiLen(0), cxuiLen(FOOTER_HEIGHT));
    cxuiWidgetSetExpand(self->footer, CXUI_EXPAND_H);
    cxuiOnPaint(self->footer, footerPaint, stvar(ptr, self));

    self->stats = cxuiCanvasCreate(NULL);
    cxuiWidgetSetExpand(self->stats, CXUI_EXPAND_Both);
    cxuiOnPaint(self->stats, statsPaint, stvar(ptr, self));
    cxuiOnResize(self->stats, statsResize, stvar(ptr, self));
    cxuiOnWheel(self->stats, statsWheel, stvar(ptr, self));

    self->scroll = cxuiDScrollBarCreate(
        &(CxUiDScrollBarDesc){ .orient = CXUI_ORIENT_V, .autoHide = true });
    CxUiPalette* dark = cxuiPaletteDark();
    CxUiPalette* pal  = cxuiPaletteClone(dark);
    cxuiPaletteSetColor(pal, CXUI_PAL_ScrollTrack, colorPanel);
    cxuiWidgetSetPalette(self->scroll, pal);
    objRelease(&pal);
    objRelease(&dark);
    cxuiOnScroll(self->scroll, statsScroll, stvar(ptr, self));

    CxUiBox* middle = cxuiBoxCreate(NULL);
    cxuiWidgetSetExpand(middle, CXUI_EXPAND_Both);
    cxuiContainerAppend(middle, self->stats);
    cxuiContainerAppend(middle, self->scroll);

    self->info = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V });
    cxuiContainerAppend(self->info, self->header);
    cxuiContainerAppend(self->info, middle);
    cxuiContainerAppend(self->info, self->footer);
    objRelease(&middle);
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool GameInfoPanel_make(_In_ GameInfoPanel* self)
{
    Subspace* ss = self->ss;

    self->notrunning = makeMessage(self, _S"ftl_notrunning", 10);
    flowtextAddButton(self->notrunning,
                      langGet(ss, _S"ftl_howtoplay1"),
                      langGet(ss, _S"play"),
                      _S"play-small",
                      langGet(ss, _S"ftl_howtoplay2"),
                      12,
                      10,
                      playGame);
    flowtextAdd(self->notrunning, langGet(ss, _S"ftl_howtoplay3"), 12, false, 0);

    self->loading = makeMessage(self, _S"ftl_loading", 20);
    flowtextAdd(self->loading, langGet(ss, _S"ftl_progress"), 12, false, 4);
    flowtextSetProgress(self->loading, 0);

    self->atmenu = makeMessage(self, _S"ftl_waitingforrun", 20);
    flowtextAdd(self->atmenu, langGet(ss, _S"ftl_newgame"), 12, false, 20);
    flowtextAdd(self->atmenu, langGet(ss, _S"ftl_gopractice"), 12, false, 20);
    flowtextAddButton(self->atmenu,
                      NULL,
                      langGet(ss, _S"seededruns_change"),
                      NULL,
                      NULL,
                      12,
                      0,
                      onChangeSeed);
    updateNextSeed(self);

    self->tutorial = makeMessage(self, _S"ftl_tutorial_title", 10);
    flowtextAdd(self->tutorial, langGet(ss, _S"ftl_tutorial_text"), 12, false, 0);

    self->practice = makeMessage(self, _S"gameinfo_practice_title", 10);
    flowtextAdd(self->practice, langGet(ss, _S"gameinfo_practice_text"), 12, false, 0);

    makeInfo(self);

    self->zbox = cxuiZBoxCreate(NULL);
    cxuiWidgetSetExpand(self->zbox, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->zbox, self->notrunning->canvas);
    cxuiContainerAppend(self->zbox, self->loading->canvas);
    cxuiContainerAppend(self->zbox, self->atmenu->canvas);
    cxuiContainerAppend(self->zbox, self->tutorial->canvas);
    cxuiContainerAppend(self->zbox, self->practice->canvas);
    cxuiContainerAppend(self->zbox, self->info);
    self->h = objAcquire(CxUiWidget(self->zbox));

    return parent_make();
}

_objinit_guaranteed bool GameInfoPanel_init(_In_ GameInfoPanel* self)
{
    // Autogen begins -----
    saInit(&self->items, object, 1);
    return true;
    // Autogen ends -------
}

static void gotoSubPanel(GameInfoPanel* self, void* subpanel)
{
    for (int32 i = 0; i < cxuiContainerChildCount(self->zbox); i++) {
        if (cxuiContainerChild(self->zbox, i) == subpanel)
            cxuiZBoxSetActive(self->zbox, i);
    }
}

void GameInfoPanel_updateRun(_In_ GameInfoPanel* self, RunInfo* run)
{
    gotoSubPanel(self, self->info);

    if (run->modified == self->runupdate)
        return;   // no changes

    GameData* data = subspaceData(self->ss);
    if (!data)
        return;

    self->runupdate = run->modified;

    withReadLock (&run->lock) {
        string temp = 0, temp2 = 0, temp3 = 0;

        strDup(&self->shipname, run->shipName);
        strConcat(&temp, _S"ship_shortname_", run->shipType);
        strDup(&self->shiptype, langGetD(self->ss, temp, run->shipType));
        if (saSize(run->sectors) > 0) {
            SectorInfo* last = run->sectors.a[saSize(run->sectors) - 1];

            spointFormat(&temp2, last->sectorpoint);
            strConcat(&temp3, _S"sectorname_", last->type);
            strFormat(&self->sector,
                      langGet(self->ss, _S"runinfo_sector_format"),
                      stvar(strref, temp2),
                      stvar(strref, gamedataGetTextD(data, temp3, last->type)));
        } else {
            strDup(&self->sector, langGet(self->ss, _S"runinfo_sector_unknown"));
        }

        string diffstr = _S"difficulty_unknown";
        if (run->difficulty == 2)
            diffstr = _S"difficulty_hard";
        else if (run->difficulty == 1)
            diffstr = _S"difficulty_normal";
        else if (run->difficulty == 0)
            diffstr = _S"difficulty_easy";

        strDup(&self->difficulty, langGet(self->ss, diffstr));

        seedFormat(&temp, run->seed, run->stableid != 0);
        strFormat(&self->seed, langGet(self->ss, _S"runinfo_seed_format"), stvar(string, temp));
        if (run->stableid != 0 && run->ae >= 0) {
            strNConcat(&self->seed,
                       self->seed,
                       _S", ",
                       langGet(self->ss, run->ae ? _S"runinfo_ae" : _S"runinfo_no_ae"));
        }

        if (run->result == RUN_Victory) {
            strDup(&self->result, langGet(self->ss, _S"runinfo_victory"));
            self->resultcolor = cxuiRGB(128, 255, 128);
        } else if (run->result == RUN_Defeat) {
            strDup(&self->result, langGet(self->ss, _S"runinfo_defeat"));
            self->resultcolor = cxuiRGB(255, 0, 0);
        } else if (run->result == RUN_Abandoned) {
            strDup(&self->result, langGet(self->ss, _S"runinfo_abandoned"));
            self->resultcolor = cxuiRGB(255, 255, 128);
        } else {
            strClear(&self->result);
        }

        // update stats
        StatLayoutInfo* li;
        saClear(&self->items);

        if (run->scrapActual > 0 && run->scrapActual != run->scrapCollected) {
            strFormat(&temp,
                      _S"${int} (${int})",
                      stvar(int32, run->scrapActual),
                      stvar(int32, run->scrapCollected));
        } else {
            strFromInt32(&temp, run->scrapCollected, 10);
        }
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_scrap"), temp, false);
        saPushC(&self->items, object, &li);

        strFromInt32(&temp, run->beaconsExplored, 10);
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_beacons"), temp, false);
        saPushC(&self->items, object, &li);

        strFromInt32(&temp, run->shipsDefeated, 10);
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_ships"), temp, false);
        saPushC(&self->items, object, &li);

        strFromInt32(&temp, run->crewHired, 10);
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_crew"), temp, false);
        saPushC(&self->items, object, &li);

        strFromInt32(&temp, runinfoScore(run), 10);
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_score"), temp, false);
        saPushC(&self->items, object, &li);

        if (run->damageTaken >= 0) {
            strFromInt32(&temp, run->damageTaken, 10);
            li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_damage"), temp, false);
            saPushC(&self->items, object, &li);
        }

        // column-spanned items
        int64 ltime = toLocalTime(run->startTime);
        TimeParts p;
        timeDecompose(&p, ltime);

        strFormat(&temp2, _S"weekday_short${int}", stvar(int32, p.wday));
        strFormat(&temp,
                  _S"${string} ${int}-${0int(2)}-${0int(2)} ${0int(2)}:${0int(2)}:${0int(2)}",
                  stvar(strref, langGet(self->ss, temp2)),
                  stvar(int32, p.year),
                  stvar(int32, p.month),
                  stvar(int32, p.day),
                  stvar(int32, p.hour),
                  stvar(int32, p.minute),
                  stvar(int32, p.second));
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_started"), temp, true);
        saPushC(&self->items, object, &li);

        if (run->endTime > 0) {
            ltime = toLocalTime(run->endTime);
            timeDecompose(&p, ltime);

            strFormat(&temp2, _S"weekday_short${int}", stvar(int32, p.wday));
            strFormat(&temp,
                      _S"${string} ${int}-${0int(2)}-${0int(2)} ${0int(2)}:${0int(2)}:${0int(2)}",
                      stvar(strref, langGet(self->ss, temp2)),
                      stvar(int32, p.year),
                      stvar(int32, p.month),
                      stvar(int32, p.day),
                      stvar(int32, p.hour),
                      stvar(int32, p.minute),
                      stvar(int32, p.second));
            li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_ended"), temp, true);
            saPushC(&self->items, object, &li);
        }

        strDestroy(&temp);
        strDestroy(&temp2);
        strDestroy(&temp3);
    }

    updateScroll(self);
    cxuiCanvasInvalidateAll(self->header);
    cxuiCanvasInvalidateAll(self->stats);
    cxuiCanvasInvalidateAll(self->footer);
    objRelease(&data);
}

extern bool Panel_update(_In_ Panel* self);   // parent
#define parent_update() Panel_update((Panel*)(self))
bool GameInfoPanel_update(_In_ GameInfoPanel* self)
{
    GameInst* inst   = subspaceGame(self->ss);
    RunInfo* run     = subspaceRun(self->ss);
    GameInstState st = GI_Init;

    // If a run is currently focused (either live or loaded from the database), that takes priority
    if (run) {
        GameInfoPanel_updateRun(self, run);
        goto out;
    }

    // play button disabling

    bool pbenabled = false;
    // update play button status
    if (inst) {
        st = ginstGetState(inst);
        if (st == GI_Init || st == GI_Exited)
            pbenabled = true;
    } else {
        pbenabled = true;
    }

    flowtextSetButtonEnabled(self->notrunning, pbenabled);

    // sub-panel selection

    if (!inst) {
        gotoSubPanel(self, self->notrunning->canvas);
        goto out;
    }

    if (st == GI_Loading) {
        gotoSubPanel(self, self->loading->canvas);
        flowtextSetProgress(self->loading, inst->loadPct);
        goto out;
    }

    if (st == GI_Menu) {
        updateNextSeed(self);
        gotoSubPanel(self, self->atmenu->canvas);
        goto out;
    }

    if (st == GI_Tutorial) {
        gotoSubPanel(self, self->tutorial->canvas);
        goto out;
    }

    if (st == GI_Practice) {
        gotoSubPanel(self, self->practice->canvas);
        goto out;
    }

out:
    objRelease(&run);
    objRelease(&inst);
    return true;
}

void GameInfoPanel_destroy(_In_ GameInfoPanel* self)
{
    // Autogen begins -----
    objRelease(&self->notrunning);
    objRelease(&self->loading);
    objRelease(&self->atmenu);
    objRelease(&self->tutorial);
    objRelease(&self->practice);
    objRelease(&self->info);
    objRelease(&self->zbox);
    objRelease(&self->header);
    objRelease(&self->stats);
    objRelease(&self->scroll);
    objRelease(&self->footer);
    objRelease(&self->headerfont);
    objRelease(&self->footerfont);
    strDestroy(&self->shipname);
    strDestroy(&self->shiptype);
    strDestroy(&self->sector);
    strDestroy(&self->difficulty);
    strDestroy(&self->seed);
    strDestroy(&self->result);
    saDestroy(&self->items);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/gameinfo/gameinfopanel.auto.inc"
// clang-format on
// Autogen ends -------
