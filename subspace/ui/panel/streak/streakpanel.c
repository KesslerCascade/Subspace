// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/streak/streakpanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/panel/streak/streakpanel.h"
#include <cx/format.h>
#include "feature/featureregistry.h"
#include "feature/features.h"
#include "feature/publish/publish.h"
#include "run/streak.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/util/msgbox.h"
#include "ui/util/runtext.h"
#include "ui/widget/colors.h"
#include "ui/widget/uitext.h"
#include "ui/win/mainwin.h"

#define MARGIN      8
#define CELL_GAP    3
#define CELL_MAX    84   // height
#define PICTURE_W   110
#define PICTURE_H   64
#define KINDS       10
#define LAYOUTS     3

static const CxUiColor colorCell    = CXUI_HEX(0x383838);
static const CxUiColor colorWon     = CXUI_HEX(0x24482c);
static const CxUiColor colorDim     = CXUI_HEX(0xa8a8a8);
static const CxUiColor colorPicked  = CXUI_HEX(0xffb020);
static const CxUiColor colorPlaying = CXUI_HEX(0x60c0ff);

_objfactory_guaranteed StreakPanel* StreakPanel_create(SubspaceUI* ui)
{
    StreakPanel* self;
    self = objInstCreate(StreakPanel);

    self->ss = ui->ss;
    self->ui = ui;
    strDup(&self->title, langGet(self->ss, _S"panel_streak"));
    self->name    = _S"streak";
    self->playing = self->ondeck = self->picked = self->passed = self->hover = -1;

    objInstInit(self);
    return self;
}

static strref label(int32 ship)
{
    return ship >= 0 ? (strref)streakShips[ship].label : _S"";
}

/* ---------- Where things are ---------- */

// The ships are in the order of the hangar: three layouts of each kind, and two of the last ones
static void shipPlace(int32 ship, int32* kind, int32* layout)
{
    const int32 full = (KINDS - 2) * LAYOUTS;
    *kind            = ship < full ? ship / LAYOUTS : KINDS - 2 + (ship - full) / 2;
    *layout          = ship < full ? ship % LAYOUTS : (ship - full) % 2;
}

static int32 lineHeight(CxUiFont* font)
{
    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);
    return fm.height;
}

static void getFonts(StreakPanel* self)
{
    uiFontFor(&self->bigfont, CxUiWidget(self->canvas), UI_FONT_SANS, 18, CXUI_FONT_Bold);
    uiFontFor(&self->midfont, CxUiWidget(self->canvas), UI_FONT_SANS, 11, CXUI_FONT_Bold);
    uiFontFor(&self->smallfont, CxUiWidget(self->canvas), UI_FONT_SANS, 9, 0);
}

static int32 headHeight(StreakPanel* self)
{
    return lineHeight(self->bigfont) + lineHeight(self->midfont) + lineHeight(self->smallfont) * 3 +
        cxuiPx(self->canvas, MARGIN);
}

static CxUiRect cellRect(StreakPanel* self, CxUiSize sz, int32 ship)
{
    int32 kind, layout;
    int32 margin = cxuiPx(self->canvas, MARGIN), gap = cxuiPx(self->canvas, CELL_GAP);
    int32 top = margin + headHeight(self), w = sz.w - margin * 2, h = sz.h - top - margin;
    bool wide  = w > h;
    int32 cols = wide ? KINDS : LAYOUTS, rows = wide ? LAYOUTS : KINDS;
    int32 cellw = (w + gap) / cols, cellh = min((h + gap) / rows, cxuiPx(self->canvas, CELL_MAX));
    shipPlace(ship, &kind, &layout);
    return (CxUiRect){ margin + cellw * (wide ? kind : layout),
                       top + cellh * (wide ? layout : kind),
                       max(cellw - gap, 1),
                       max(cellh - gap, 1) };
}

static int32 shipAt(StreakPanel* self, int32 x, int32 y)
{
    CxUiSize sz = { 0 };
    cxuiCanvasSize(self->canvas, &sz);
    getFonts(self);
    for (int32 i = 0; i < STREAK_SHIPS; i++) {
        CxUiRect r = cellRect(self, sz, i);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h)
            return i;
    }
    return -1;
}

/* ---------- Drawing ---------- */

static void drawShip(StreakPanel* self, CxUiDraw* d, int32 ship, CxUiRect box)
{
    int32 w        = (int32)(box.w / cxuiDrawScale(d)), h = (int32)(box.h / cxuiDrawScale(d));
    CxUiImage* img = NULL;
    if (w > 8 && h > 8)
        img = ssuiGameImage(self->ui, _S"Ship", (strref)streakShips[ship].id, cxuiDrawScale(d), box.w, box.h);
    if (img) {
        CxUiSize sz = cxuiImageSize(img);
        cxuiDrawImage(d, img, NULL, (CxUiRect){ box.x + (box.w - sz.w) / 2, box.y + (box.h - sz.h) / 2, sz.w, sz.h });
    }
}

static void drawCell(StreakPanel* self, CxUiDraw* d, int32 ship, CxUiRect r)
{
    bool won      = self->count.won[ship];
    int32 pad     = cxuiPx(self->canvas, 3);
    int32 text    = lineHeight(self->smallfont);
    CxUiRect name = { r.x + pad, r.y + r.h - text - pad / 2, r.w - pad * 2, text };

    cxuiDrawFill(d, r.x, r.y, r.w, r.h, won ? colorWon : colorCell);
    drawShip(self, d, ship, (CxUiRect){ r.x + pad, r.y + pad, r.w - pad * 2, r.h - text - pad * 2 });
    uiTextDrawFit(d, self->smallfont, name, label(ship), CXUI_TEXT_Center | CXUI_TEXT_Middle, won ? colorDim : colorText);
    if (won) {
        CxUiImage* check = ssuiImage(self->ui, _S"fate-installed", cxuiDrawScale(d));
        if (check) {
            CxUiSize sz = cxuiImageSize(check);
            cxuiDrawImage(d, check, NULL, (CxUiRect){ r.x + r.w - sz.w - pad, r.y + pad, sz.w, sz.h });
        }
    }
    if (ship == self->playing || ship == self->ondeck)
        cxuiDrawFrame(d, r.x, r.y, r.w, r.h, cxuiPx(self->canvas, 2), ship == self->playing ? colorPlaying : colorPicked);
}

static void nextText(StreakPanel* self, string* title, string* more)
{
    Subspace* ss = self->ss;
    bool other   = self->playing >= 0 && self->ondeck >= 0 && self->playing != self->ondeck;
    strClear(more);
    if (self->playing >= 0) {
        strFormat(title, langGet(ss, _S"streak_playing"), stvar(strref, label(self->playing)));
        if (other)
            strFormat(more, langGet(ss, _S"streak_other"), stvar(strref, label(self->ondeck)));
    } else if (self->ondeck >= 0) {
        strFormat(title, langGet(ss, _S"streak_next"), stvar(strref, label(self->ondeck)));
        if (self->passed >= 0 && self->picked == self->ondeck)
            strFormat(more, langGet(ss, _S"streak_passed"), stvar(strref, label(self->passed)));
    } else {
        strDup(title, langGet(ss, _S"streak_next_none"));
    }
}

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    StreakPanel* self = stvlNextPtr(cvars);
    Subspace* ss      = self->ss;
    StreakCount* c    = &self->count;
    CxUiDraw* d       = ev->draw;
    CxUiSize sz       = cxuiDrawSize(d);
    string text = 0, more = 0;
    getFonts(self);

    cxuiDrawFill(d, 0, 0, sz.w, sz.h, colorPanel);
    int32 margin = cxuiPx(self->canvas, MARGIN);
    CxUiRect box = { margin, margin, sz.w - margin * 2, lineHeight(self->bigfont) };
    if (!self->enabled) {
        box.h = sz.h - margin * 2;
        uiTextDrawWrapped(d, self->smallfont, box, langGet(ss, _S"streak_disabled"), CXUI_TEXT_Center, colorTextDisabled);
        return CXUI_Handled;
    }

    // the next ship at the right, if there is room for both
    int32 picw = cxuiPx(self->canvas, PICTURE_W), pich = cxuiPx(self->canvas, PICTURE_H);
    int32 ship = self->playing >= 0 ? self->playing : self->ondeck;
    if (ship >= 0 && box.w > picw * 3) {
        drawShip(self, d, ship, (CxUiRect){ margin + box.w - picw, margin, picw, pich });
        box.w -= picw + margin;
    }

    strFormat(&text, langGet(ss, _S"streak_title"), stvar(int32, c->current));
    uiTextDrawFit(d, self->bigfont, box, text, CXUI_TEXT_Left | CXUI_TEXT_Middle, colorText);
    box.y += box.h;
    box.h = lineHeight(self->smallfont);

    strFormat(&text, langGet(ss, _S"streak_longest"), stvar(int32, c->longest));
    if (c->previous > 0) {
        strFormat(&more, langGet(ss, c->wasreset ? _S"streak_previous_reset" : _S"streak_previous"), stvar(int32, c->previous));
        strNConcat(&text, text, _S" \xC2\xB7 ", more);
    }
    uiTextDrawFit(d, self->smallfont, box, text, CXUI_TEXT_Left | CXUI_TEXT_Middle, colorDim);
    box.y += box.h;
    strFormat(&text,
              langGet(ss, _S"streak_cycle"),
              stvar(int32, c->cycle),
              stvar(int32, c->done),
              stvar(int32, STREAK_SHIPS));
    uiTextDrawFit(d, self->smallfont, box, text, CXUI_TEXT_Left | CXUI_TEXT_Middle, colorDim);
    box.y += box.h;

    nextText(self, &text, &more);
    box.h = lineHeight(self->midfont);
    uiTextDrawFit(d,
                  self->midfont,
                  box,
                  text,
                  CXUI_TEXT_Left | CXUI_TEXT_Middle,
                  self->playing >= 0 ? colorPlaying : self->ondeck >= 0 ? colorPicked : colorDim);
    box.y += box.h;
    box.h = lineHeight(self->smallfont);
    box.w = sz.w - margin * 2;
    uiTextDrawFit(d, self->smallfont, box, more, CXUI_TEXT_Left | CXUI_TEXT_Middle, colorDim);

    for (int32 i = 0; i < STREAK_SHIPS; i++) drawCell(self, d, i, cellRect(self, sz, i));

    strDestroy(&text);
    strDestroy(&more);
    return CXUI_Handled;
}

static void setTip(StreakPanel* self)
{
    string tip = 0;
    if (self->hover >= 0 && self->enabled) {
        int32 runs = self->count.shipruns[self->hover], wins = self->count.shipwins[self->hover];
        strFormat(&tip,
                  langGet(self->ss, runs > 0 ? _S"streak_tip" : _S"streak_tip_none"),
                  stvar(strref, label(self->hover)),
                  stvar(int32, runs),
                  stvar(int32, wins),
                  stvar(int32, runs > 0 ? (wins * 100 + runs / 2) / runs : 0));
    }
    cxuiWidgetSetTip(self->canvas, tip);
    strDestroy(&tip);
}

static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    StreakPanel* self = stvlNextPtr(cvars);
    int32 at          = ev->action == CXUI_MOUSE_Leave ? -1 : shipAt(self, ev->x, ev->y);
    if (at != self->hover) {
        self->hover = at;
        setTip(self);
    }
    return CXUI_Handled;
}

/* ---------- Buttons ---------- */

static bool ask(StreakPanel* self, strref text)
{
    return msgBox(self->ss,
                  &(CxUiMessageBoxDesc){ .parent  = self->ui->mainw->win,
                                         .title   = langGet(self->ss, _S"subspace_title"),
                                         .text    = text,
                                         .kind    = CXUI_MB_Question,
                                         .buttons = CXUI_MB_YesNo }) == 1;
}

static CxUiResult onPick(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreakPanel* self = stvlNextPtr(cvars);
    bool sure         = true;
    if (self->ondeck >= 0) {
        string text = 0;
        strFormat(&text, langGet(self->ss, _S"streak_pick_again"), stvar(strref, label(self->ondeck)));
        sure = ask(self, text);
        strDestroy(&text);
    }
    if (sure) {
        bool fair    = ssdVal(bool, self->ss->settings, _S"feature/Streaks/settings/fair", true);
        self->picked = streakPickNext(self->ss, fair, &self->passed);
    }
    return CXUI_Handled;
}

static CxUiResult onMode(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreakPanel* self = stvlNextPtr(cvars);
    streakSetMode(self->ss, !streakMode(self->ss));
    return CXUI_Handled;
}

static CxUiResult onReset(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreakPanel* self = stvlNextPtr(cvars);
    if (ask(self, langGet(self->ss, _S"streak_reset_sure")))
        streakReset(self->ss);
    return CXUI_Handled;
}

static CxUiResult onUndo(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreakPanel* self = stvlNextPtr(cvars);
    string text = 0, time = 0;
    runTextTime(&time, self->ss, streakLastReset(self->ss));
    strFormat(&text, langGet(self->ss, _S"streak_undo_sure"), stvar(string, time));
    if (ask(self, text))
        streakUndoReset(self->ss);
    strDestroy(&text);
    strDestroy(&time);
    return CXUI_Handled;
}

static CxUiResult onPublish(stvlist* cvars, CxUiActivateEvent* ev)
{
    StreakPanel* self = stvlNextPtr(cvars);
    Streaks* feature  = fregGet(Streaks, self->ss->freg);
    if (feature)
        publisherStart(feature->publisher, true);
    return CXUI_Handled;
}

static void updatePublish(StreakPanel* self)
{
    string dir = 0, text = 0;
    Streaks* feature   = fregGet(Streaks, self->ss->freg);
    PublishState state = feature ? publisherGetState(feature->publisher, &text) : PUBLISH_Idle;
    ssdStringOut(self->ss->settings, _S"feature/Streaks/settings/publishdir", &dir);
    cxuiButtonSetTitle(self->publishbtn,
                       langGet(self->ss,
                               state == PUBLISH_Running    ? _S"streak_publish_running" :
                                   state == PUBLISH_Failed ? _S"streak_publish_failed" :
                                   state >= PUBLISH_Done   ? _S"streak_publish_done" :
                                                             _S"streak_publish"));
    cxuiWidgetSetTip(self->publishbtn, text);
    cxuiWidgetSetVisible(self->publishbtn, self->enabled && !strEmpty(dir));
    cxuiWidgetSetEnabled(self->publishbtn, state != PUBLISH_Running);
    strDestroy(&dir);
    strDestroy(&text);
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool StreakPanel_make(_In_ StreakPanel* self)
{
    Subspace* ss = self->ss;
    self->canvas = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(self->canvas, cxuiLen(100), cxuiLen(100));
    cxuiWidgetSetExpand(self->canvas, CXUI_EXPAND_Both);
    cxuiOnPaint(self->canvas, onPaint, stvar(ptr, self));
    cxuiOnMouse(self->canvas, onMouse, stvar(ptr, self));

    CxUiPanel* panel = cxuiPanelCreate(&(CxUiPanelDesc){ .orient = CXUI_ORIENT_V, .bg = colorPanel });
    cxuiWidgetSetExpand(panel, CXUI_EXPAND_Both);
    cxuiContainerAppend(panel, self->canvas);

    CxUiPanel* bar = cxuiPanelCreate(&(CxUiPanelDesc){ .margin = { MARGIN, 0, MARGIN, MARGIN },
                                                       .gap    = 6,
                                                       .align  = { CXUI_ALIGN_Start, CXUI_ALIGN_Center },
                                                       .bg     = colorPanel });
    cxuiWidgetSetExpand(bar, CXUI_EXPAND_H);
    self->pickbtn  = pageButton(bar, langGet(ss, _S"streak_pick"), onPick, self);
    self->modebtn  = pageButton(bar, langGet(ss, _S"streak_mode_on"), onMode, self);
    self->resetbtn = pageButton(bar, langGet(ss, _S"streak_reset"), onReset, self);
    self->undobtn  = pageButton(bar, langGet(ss, _S"streak_undo"), onUndo, self);
    self->publishbtn = pageButton(bar, langGet(ss, _S"streak_publish"), onPublish, self);
    cxuiContainerAppend(panel, bar);
    self->h = CxUiWidget(panel);

    objRelease(&bar);
    return parent_make();
}

extern bool Panel_update(_In_ Panel* self);   // parent
#define parent_update() Panel_update((Panel*)(self))
bool StreakPanel_update(_In_ StreakPanel* self)
{
    Subspace* ss  = self->ss;
    int64 runid   = -1;
    StreakRun run = { .ship = -1 };
    self->enabled = fregIsEnabled(ss->freg, _S"Streaks");
    if (self->enabled) {
        streakGet(&self->count, &run, &runid, ss);
        self->mode    = streakMode(ss);
        self->ondeck  = streakOnDeck(ss);
        self->playing = run.ship;
    }

    // none is left while the last one of the cycle is played
    bool left = self->count.done + (self->playing >= 0 && !self->count.won[self->playing] ? 1 : 0) < STREAK_SHIPS;
    cxuiButtonSetTitle(self->modebtn, langGet(ss, self->mode ? _S"streak_mode_off" : _S"streak_mode_on"));
    cxuiWidgetSetVisible(self->pickbtn, self->enabled);
    cxuiWidgetSetVisible(self->modebtn, self->enabled);
    cxuiWidgetSetVisible(self->resetbtn, self->enabled && !self->count.fresh);
    cxuiWidgetSetVisible(self->undobtn, self->enabled && self->count.fresh);
    cxuiWidgetSetEnabled(self->pickbtn, left);
    cxuiWidgetSetEnabled(self->resetbtn, self->count.current > 0);
    updatePublish(self);
    setTip(self);
    cxuiCanvasInvalidateAll(self->canvas);
    return parent_update();
}

void StreakPanel_destroy(_In_ StreakPanel* self)
{
    // Autogen begins -----
    objRelease(&self->canvas);
    objRelease(&self->bigfont);
    objRelease(&self->midfont);
    objRelease(&self->smallfont);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/streak/streakpanel.auto.inc"
// clang-format on
// Autogen ends -------
