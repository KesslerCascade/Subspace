// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/widget/card.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/subspaceui.h"
#include "ui/widget/uitext.h"

#include <math.h>

#define MARGIN    8
#define TITLE_GAP 6

const CardColors cardLight = {
    .bg      = CXUI_HEX(0xffffff),
    .bgOn    = CXUI_HEX(0xf0fff0),
    .bgOff   = CXUI_HEX(0xc8c8c8),
    .text    = CXUI_HEX(0x000000),
    .textDim = CXUI_HEX(0x606060),
    .edge    = CXUI_HEX(0x000000),
    .hover   = CXUI_HEX(0x6060c0),
};

const CardColors cardDark = {
    .bg      = CXUI_HEX(0x383838),
    .bgOn    = CXUI_HEX(0x24482c),
    .bgOff   = CXUI_HEX(0x282828),
    .text    = CXUI_HEX(0xf0f0f0),
    .textDim = CXUI_HEX(0xa8a8a8),
    .edge    = CXUI_HEX(0x585858),
    .hover   = CXUI_HEX(0x7c7ce0),
};

_objinit_guaranteed bool Card_init(_In_ Card* self)
{
    // Autogen begins -----
    return true;
    // Autogen ends -------
}

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    Card* self     = stvlNextPtr(cvars);
    CxUiDraw* d    = ev->draw;
    CxUiSize sz    = cxuiDrawSize(d);
    bool highlight = self->clickable && (self->focus || self->hover);
    int32 margin   = cxuiPx(self->canvas, MARGIN);

    cxuiDrawFill(d, 0, 0, sz.w, sz.h, self->bg);
    cxuiDrawFrame(d,
                  0,
                  0,
                  sz.w,
                  sz.h,
                  cxuiPx(self->canvas, highlight ? 4 : 1),
                  highlight ? self->colors->hover : self->colors->edge);

    CxUiRect inside = { margin, margin, sz.w - margin * 2, sz.h - margin * 2 };
    cardDraw(self, d, inside);
    return CXUI_Handled;
}

static CxUiResult onResize(stvlist* cvars, CxUiResizeEvent* ev)
{
    Card* self   = stvlNextPtr(cvars);
    int32 margin = cxuiPx(self->canvas, MARGIN);
    int32 height = cardHeightFor(self, ev->size.w - margin * 2);

    if (height > 0) {
        float32 scale = cxuiWidgetScale(self->canvas);
        height        = (int32)ceilf((height + margin * 2) / scale);
        cxuiWidgetSetNaturalSize(self->canvas, cxuiLen(100), cxuiLen(height));
    }
    return CXUI_Default;
}

static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    Card* self   = stvlNextPtr(cvars);
    CxUiSize sz  = { 0 };
    bool clicked = false;

    cxuiCanvasSize(self->canvas, &sz);
    self->hover = ev->action != CXUI_MOUSE_Leave && ev->x >= 0 && ev->y >= 0 && ev->x < sz.w &&
        ev->y < sz.h;

    if (ev->button == CXUI_BTN_Left) {
        if (ev->action == CXUI_MOUSE_Up) {
            clicked       = self->pressed && self->hover;
            self->pressed = false;
        } else {
            self->pressed = true;
            self->focus   = false;
        }
    }
    cxuiCanvasInvalidateAll(self->canvas);

    if (clicked)
        cardClicked(self);
    return CXUI_Handled;
}

static CxUiResult onKey(stvlist* cvars, CxUiKeyEvent* ev)
{
    Card* self = stvlNextPtr(cvars);

    if (!ev->down || ev->repeat || ev->key != CXUI_KEY_Space)
        return CXUI_Default;

    cardClicked(self);
    return CXUI_Handled;
}

static CxUiResult onFocus(stvlist* cvars, CxUiFocusEvent* ev)
{
    Card* self = stvlNextPtr(cvars);
    // the border shouldn't stick around just because clicking gave it focus
    self->focus = ev->gained && !self->pressed;
    cxuiCanvasInvalidateAll(self->canvas);
    return CXUI_Handled;
}

void Card_make(_In_ Card* self, SubspaceUI* ui, int32 height, const CardColors* colors)
{
    self->ui     = ui;
    self->ss     = ui->ss;
    self->colors = colors;
    self->bg     = colors->bg;
    self->canvas = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(self->canvas, cxuiLen(100), cxuiLen(height));
    cxuiWidgetSetExpand(self->canvas, CXUI_EXPAND_H);
    cxuiOnPaint(self->canvas, onPaint, stvar(ptr, self));
    cxuiOnResize(self->canvas, onResize, stvar(ptr, self));
    cxuiOnMouse(self->canvas, onMouse, stvar(ptr, self));
    cxuiOnKey(self->canvas, onKey, stvar(ptr, self));
    cxuiOnFocus(self->canvas, onFocus, stvar(ptr, self));
}

static CxUiFont* titleFont(Card* self)
{
    return uiFontFor(&self->titlefont,
                     CxUiWidget(self->canvas),
                     UI_FONT_SANS,
                     9,
                     CXUI_FONT_Bold);
}

int32 Card_titleHeight(_In_ Card* self)
{
    CxUiFontMetrics fm;
    cxuiFontMetrics(titleFont(self), &fm);
    return fm.height + cxuiPx(self->canvas, TITLE_GAP);
}

int32 Card_drawTitle(_In_ Card* self, CxUiDraw* d, CxUiRect box, _In_opt_ strref text, CxUiColor fg)
{
    int32 used = cardTitleHeight(self);
    box.h      = used - cxuiPx(self->canvas, TITLE_GAP);
    uiTextDrawFit(d, titleFont(self), box, text, CXUI_TEXT_Left | CXUI_TEXT_Middle, fg);
    return used;
}

void Card_draw(_In_ Card* self, CxUiDraw* d, CxUiRect box)
{
}

int32 Card_heightFor(_In_ Card* self, int32 width)
{
    return 0;
}

void Card_clicked(_In_ Card* self)
{
}

void Card_update(_In_ Card* self)
{
}

void Card_destroy(_In_ Card* self)
{
    cxuiDestroy(self->canvas);
    // Autogen begins -----
    objRelease(&self->canvas);
    objRelease(&self->titlefont);
    objRelease(&self->textfont);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/widget/card.auto.inc"
// clang-format on
// Autogen ends -------
