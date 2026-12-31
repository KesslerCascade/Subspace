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
#include "backup/backup.h"
#include "feature/featureregistry.h"
#include "feature/seededruns/seededruns.h"
#include "gamedata/gamedata.h"
#include "gamemgr/gamemgr.h"
#include "run/categories.h"
#include "run/runedit.h"
#include "run/runinfo.h"
#include "run/scraptracker.h"
#include "ui/panel/gameinfo/statlayoutinfo.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/util/runtext.h"
#include "ui/widget/colors.h"
#include "ui/widget/uimenu.h"
#include "ui/widget/uitext.h"
#include "ui/win/categorydialog.h"
#include "ui/win/mainwin.h"
#include "ui/win/seeddialog.h"
#include "ui/win/syncbar.h"

#define HEADER_HEIGHT 42
#define FOOTER_HEIGHT 22
#define ROW_HEIGHT 23

static const CxUiColor colorHeader     = CXUI_HEX(0x000080);
static const CxUiColor colorStatsLabel = CXUI_HEX(0x383838);
static const CxUiColor colorStatsLine  = CXUI_HEX(0x303030);
static const CxUiColor colorStatsHover = CXUI_HEX(0x505050);

// what the category menu returns; those after are the categories
enum { MENU_None = 1, MENU_New, MENU_Manage, MENU_First };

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

// Says which seed the next run will have, if the feature is on
static void updateNextSeed(GameInfoPanel* self)
{
    Subspace* ss        = self->ss;
    SeededRuns* feature = fregGet(SeededRuns, ss->freg);
    string name = 0, text = 0;

    if (feature && featureIsEnabled(feature)) {
        int32 seed;
        bool stable;
        seededrunsGetNext(feature, &seed, &stable);

        if (seed != 0)
            seedFormat(&name, seed, stable);
        else
            strConcat(&name, langGet(ss, _S"seededruns_random"), stable ? _S" (S)" : NULL);
        strNConcat(&text, langGet(ss, _S"seededruns_next"), _S" ", name);
    }

    flowtextSetButtonText(self->atmenu, text);
    strDestroy(&name);
    strDestroy(&text);
}

// When another computer last had anything to do with the backup folder
static void updateSynced(GameInfoPanel* self)
{
    Subspace* ss       = self->ss;
    SyncComputer* last = NULL;
    string text = 0, time = 0;
    sa_SyncComputer computers;
    backupGetComputers(ss->backup, &computers);
    foreach (sarray, idx, SyncComputer*, other, computers) {
        if (!other->self && (!last || other->time > last->time))
            last = other;
    }
    if (last && backupSyncEnabled(ss->backup)) {
        runTextTime(&time, ss, last->time);
        strFormat(&text, langGet(ss, _S"sync_last"), stvar(string, last->name), stvar(string, time));
    }
    flowtextSetText(self->notrunning, 3, text);
    saDestroy(&computers);
    strDestroy(&text);
    strDestroy(&time);
}

static void playGame(SubspaceUI* ui)
{
    syncbarPlay(ui->mainw->syncbar);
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

// An arrow down, as on a drop-down
// @param x Its right edge
// @return How much room it takes
static int32 drawArrow(CxUiDraw* d, int32 x, CxUiRect cell)
{
    int32 h = max((int32)(4 * cxuiDrawScale(d)), 1);
    int32 y = cell.y + (cell.h - h) / 2;
    for (int32 i = 0; i < h; i++) cxuiDrawFill(d, x - h * 2 + i + 1, y + i, (h - i) * 2 - 1, 1, colorText);
    return h * 2;
}

static void drawStat(CxUiDraw* d, CxUiFont* font, StatLayoutInfo* li, CxUiRect cell, int32 labelw,
                     bool hover)
{
    float32 scale = cxuiDrawScale(d);
    int32 line = max((int32)scale, 1), pad = (int32)(4 * scale);

    if (hover)
        cxuiDrawFill(d, cell.x + labelw, cell.y, cell.w - labelw, cell.h, colorStatsHover);
    cxuiDrawFill(d, cell.x, cell.y, labelw, cell.h, colorStatsLabel);
    cxuiDrawFill(d, cell.x, cell.y + cell.h - line, cell.w, line, colorStatsLine);
    if (li->menu)
        cell.w -= drawArrow(d, cell.x + cell.w - pad, cell) + pad * 2;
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
            drawStat(ev->draw, font, li, cell, lay.labelw[0], li->menu && self->hover);
        } else {
            int32 col = i / lay.rows, x = col ? lay.labelw[0] + valuew : 0;
            CxUiRect cell = { x, top + i % lay.rows * lay.rowh, lay.labelw[col] + valuew, lay.rowh };
            drawStat(ev->draw, font, li, cell, lay.labelw[col], false);
            i++;
        }
    }

    return CXUI_Handled;
}

// Finds the item with the menu
// @param out Receives where its value is
static bool menuRect(GameInfoPanel* self, CxUiRect* out)
{
    CxUiSize sz = { 0 };
    StatsLayout lay;
    int32 spanned = 0;
    if (!cxuiCanvasSize(self->stats, &sz))
        return false;

    statsLayout(self, &lay, sz.w);
    foreach (sarray, idx, StatLayoutInfo*, li, self->items) {
        if (li->menu) {
            int32 y = (lay.rows + spanned) * lay.rowh - cxuiDScrollBarPos(self->scroll);
            *out    = (CxUiRect){ lay.labelw[0], y, sz.w - lay.labelw[0], lay.rowh };
            return true;
        }
        spanned += li->span ? 1 : 0;
    }
    return false;
}

static void addCategory(UiMenu* menu, int32 id, strref name, strref current)
{
    string title = 0;
    strDup(&title, name);
    pageLiteral(&title);
    uiMenuAddCheck(menu, id, title, strEqi(name, current));
    strDestroy(&title);
}

static void categoryMenu(GameInfoPanel* self, CxUiRect at)
{
    Subspace* ss = self->ss;
    RunInfo* run = subspaceRun(ss);
    string name  = 0;
    sa_string names;
    if (!run)
        return;

    bool recording = runinfoIsRecording(run);
    int64 runid    = run->runid;
    withReadLock (&run->lock) {
        strDup(&name, run->category);
    }
    objRelease(&run);

    UiMenu* menu = uiMenuCreate();
    uiMenuAddCheck(menu, MENU_None, langGet(ss, _S"category_none"), strEmpty(name));
    categoriesList(&names, ss);
    foreach (sarray, idx, string, category, names) {
        addCategory(menu, MENU_First + idx, category, name);
    }
    uiMenuAddSeparator(menu);
    uiMenuAdd(menu, MENU_New, langGet(ss, _S"category_new"), true);
    uiMenuAdd(menu, MENU_Manage, langGet(ss, _S"category_manage"), true);
    if (recording) {
        uiMenuAddSeparator(menu);
        uiMenuAdd(menu, 0, langGet(ss, _S"category_menu_default"), false);
    }

    int32 id    = uiMenuPopup(menu, CxUiWidget(self->stats), at.x, at.y + at.h);
    bool chosen = id == MENU_None || (id >= MENU_First && id - MENU_First < saSize(names));
    if (id == MENU_Manage)
        categoryManage(ss, self->ui->mainw->win);
    else if (id == MENU_New)
        chosen = categoryNew(ss, self->ui->mainw->win, &name);
    else if (chosen)
        strDup(&name, id == MENU_None ? NULL : names.a[id - MENU_First]);

    if (chosen) {
        sa_int64 runids;
        saInit(&runids, int64, 1);
        saPush(&runids, int64, runid);
        // the next run is likely to be of the same kind
        if (runeditSetCategory(ss, runids, name) && recording)
            categoriesSetDefault(ss, name);
        saDestroy(&runids);
    }
    saDestroy(&names);
    strDestroy(&name);
}

static bool openMenu(stvlist* cvars, stvlist* args)
{
    GameInfoPanel* self = stvlNextObj(cvars, GameInfoPanel);
    CxUiRect at;
    if (self->ui->mainw && self->ui->mainw->win && menuRect(self, &at))
        categoryMenu(self, at);
    return true;
}

static CxUiResult statsMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    CxUiRect at;
    bool hover = ev->action != CXUI_MOUSE_Leave && menuRect(self, &at) && ev->x >= at.x &&
        ev->x < at.x + at.w && ev->y >= at.y && ev->y < at.y + at.h;

    if (hover != self->hover) {
        self->hover = hover;
        cxuiCanvasSetCursor(self->stats, hover ? CXUI_CURSOR_Hand : CXUI_CURSOR_Arrow);
        cxuiCanvasInvalidateAll(self->stats);
    }
    // not from in here, as the menu waits until something is chosen
    if (hover && ev->action == CXUI_MOUSE_Down && ev->button == CXUI_BTN_Left)
        cxuiPost(closureCreate(openMenu, stvar(object, self)));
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

static CxUiResult statsResize(stvlist* cvars, CxUiResizeEvent* ev)
{
    GameInfoPanel* self = stvlNextPtr(cvars);
    updateScroll(self);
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
    cxuiOnMouse(self->stats, statsMouse, stvar(ptr, self));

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
    flowtextAdd(self->notrunning, langGet(ss, _S"ftl_howtoplay3"), 12, false, 20);
    flowtextAdd(self->notrunning, _S" ", 12, false, 0);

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

    // the value of an item can change when nothing else about the run does
    ssuiListen(self->ui, self, (uiNotifyCallback)GameInfoPanel_onScrapUpdate, _S"Scrap_Update");
    ssuiListen(self->ui, self, (uiNotifyCallback)GameInfoPanel_onScrapUpdate, _S"Scrap_Refresh");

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

static void formatBoth(string* out, int32 ours, int32 ftl)
{
    if (ours != ftl)
        strFormat(out, _S"${int} (${int})", stvar(int32, ours), stvar(int32, ftl));
    else
        strFromInt32(out, ours, 10);
}

// What the items found in a run are worth, the sum of their bars in the scrap graph
static int32 runItemValue(RunInfo* run)
{
    ScrapTotals total     = { 0 };
    ScrapTracker* tracker = runinfoGetScrap(run);
    if (tracker)
        scraptrackerGetTotal(tracker, &total);
    objRelease(&tracker);
    return total.dropvalue;
}

void GameInfoPanel_onScrapUpdate(_In_ GameInfoPanel* self, _In_opt_ strref event, stvlist* params)
{
    int64 savepoint = 0, sectorpoint = 0;
    bool replay = false;
    stvlNext(params, int64, &savepoint);
    stvlNext(params, int64, &sectorpoint);
    stvlNext(params, bool, &replay);
    if (replay)
        return;   // Scrap_Refresh comes at the end

    RunInfo* run = subspaceRun(self->ss);
    if (run)
        GameInfoPanel_updateRun(self, run);
    objRelease(&run);
}

void GameInfoPanel_updateRun(_In_ GameInfoPanel* self, RunInfo* run)
{
    gotoSubPanel(self, self->info);

    int32 itemvalue = runItemValue(run);
    if (run->modified == self->runupdate && itemvalue == self->itemvalue)
        return;   // no changes

    GameData* data = subspaceData(self->ss);
    if (!data)
        return;

    self->runupdate = run->modified;
    self->itemvalue = itemvalue;

    withReadLock (&run->lock) {
        string temp = 0, temp2 = 0;

        strDup(&self->shipname, run->shipName);
        runTextShip(&self->shiptype, self->ss, run);
        runTextSector(&self->sector, self->ss, data, run);
        strDup(&self->difficulty, runTextDifficulty(self->ss, run));
        runTextSeed(&self->seed, self->ss, run);
        strDup(&self->result, runTextResult(self->ss, run));
        self->resultcolor = run->result == RUN_Victory ? cxuiRGB(128, 255, 128) :
            run->result == RUN_Defeat                  ? cxuiRGB(255, 0, 0) :
                                                         cxuiRGB(255, 255, 128);

        // update stats
        StatLayoutInfo* li;
        saClear(&self->items);

        // our own numbers, and those of FTL if they differ
        formatBoth(&temp, runinfoScrapTotal(run), run->scrapCollected);
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_scrap"), temp, false);
        saPushC(&self->items, object, &li);

        strFromInt32(&temp, itemvalue, 10);
        li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_items"), temp, false);
        saPushC(&self->items, object, &li);

        formatBoth(&temp, runinfoBeaconTotal(run), run->beaconsExplored);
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
        if (run->runid > 0) {
            li = statlayoutinfoCreate(langGet(self->ss, _S"runinfo_category"),
                                      strEmpty(run->category) ? langGet(self->ss, _S"category_none") :
                                                                (strref)run->category,
                                      true);
            li->menu = true;
            saPushC(&self->items, object, &li);
        }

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
        updateSynced(self);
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
