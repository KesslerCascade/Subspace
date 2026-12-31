// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/widget/flowtext.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"
#include "ui/widget/uitext.h"

#define MARGIN_X 14
#define MARGIN_Y 18
#define LINE_GAP 3
#define BAR_HEIGHT 13

_objfactory_guaranteed FlowPara* FlowPara_create(_In_opt_ strref text, float32 size, bool bold,
                                                 int32 gap)
{
    FlowPara* self;
    self = objInstCreate(FlowPara);

    strDup(&self->text, text);
    self->size = size;
    self->bold = bold;
    self->gap  = gap;

    objInstInit(self);
    return self;
}

void FlowPara_destroy(_In_ FlowPara* self)
{
    // Autogen begins -----
    strDestroy(&self->text);
    strDestroy(&self->after);
    objRelease(&self->font);
    // Autogen ends -------
}

// A word or the button, with its place in the line
typedef struct FlowWord {
    strref text;   // NULL for the button
    int32 x, w;
} FlowWord;

static CxUiSize buttonSize(FlowText* self, float32 scale)
{
    CxUiFont* font  = uiFontFor(&self->btnfont, CxUiWidget(self->canvas), UI_FONT_SANS, 10, 0);
    CxUiSize sz     = cxuiFontMeasure(font, self->btntitle);
    CxUiImage* icon = ssuiImage(self->ui, self->btnimage, scale);
    CxUiSize isz    = icon ? cxuiImageSize(icon) : (CxUiSize){ 0 };

    return (CxUiSize){ sz.w + isz.w + (int32)(18 * scale), max(sz.h, isz.h) + (int32)(4 * scale) };
}

static void drawButton(FlowText* self, CxUiDraw* d, CxUiRect r)
{
    float32 scale   = cxuiDrawScale(d);
    int32 line      = max((int32)scale, 1);
    CxUiColor bg    = self->pressed ? colorButtonPressed : colorButton;
    CxUiColor edge  = self->pressed ? colorButton : colorButtonHover;
    CxUiColor text  = self->btnenabled ? colorText : colorTextDisabled;
    CxUiImage* icon = ssuiImage(self->ui, self->btnimage, scale);
    CxUiSize isz    = icon ? cxuiImageSize(icon) : (CxUiSize){ 0 };

    if (self->hover && self->btnenabled && !self->pressed) {
        bg   = colorButtonHover;
        edge = colorButtonBorderHover;
    }

    cxuiDrawFill(d, r.x, r.y, r.w, r.h, bg);
    cxuiDrawFrame(d, r.x, r.y, r.w, r.h, line, edge);

    int32 x = r.x + (int32)(7 * scale);
    if (icon)
        cxuiDrawImage(d, icon, NULL, (CxUiRect){ x, r.y + (r.h - isz.h) / 2, isz.w, isz.h });
    x += isz.w + (int32)((icon ? 4 : 2) * scale);
    cxuiDrawTextBox(d,
                    self->btnfont,
                    (CxUiRect){ x, r.y, r.x + r.w - x, r.h },
                    self->btntitle,
                    CXUI_TEXT_Left | CXUI_TEXT_Middle,
                    text);
}

static void drawLine(FlowText* self, CxUiDraw* d, CxUiFont* font, FlowWord* words, int32 n, int32 y,
                     int32 left, int32 width, int32 height)
{
    if (n == 0)
        return;

    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);
    if (self->center)
        left += (width - words[n - 1].x - words[n - 1].w) / 2;

    for (int32 i = 0; i < n; i++) {
        if (words[i].text) {
            cxuiDrawText(d, font, left + words[i].x, y + (height - fm.height) / 2, words[i].text, colorText);
        } else {
            self->btnrect.x = left + words[i].x;
            self->btnrect.y = y + (height - self->btnrect.h) / 2;
            drawButton(self, d, self->btnrect);
        }
    }
}

// Draws a paragraph and returns the place below it
static int32 drawPara(FlowText* self, CxUiDraw* d, FlowPara* para, int32 y, int32 left, int32 width)
{
    float32 scale  = cxuiDrawScale(d);
    CxUiFont* font = uiFontFor(&para->font,
                               CxUiWidget(self->canvas),
                               UI_FONT_SANS,
                               para->size,
                               para->bold ? CXUI_FONT_Bold : 0);
    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);
    int32 space  = cxuiFontAdvance(font, _S" ");
    int32 height = fm.height;

    sa_string before, after;
    saInit(&before, string, 16);
    saInit(&after, string, 16);
    strSplit(&before, para->text, _S" ", false);
    strSplit(&after, para->after, _S" ", false);

    if (para->button) {
        CxUiSize bsz    = buttonSize(self, scale);
        self->btnrect.w = bsz.w;
        self->btnrect.h = bsz.h;
        height          = max(height, bsz.h);
    }

    int32 nbefore = saSize(before);
    int32 nwords  = nbefore + saSize(after) + (para->button ? 1 : 0);
    FlowWord* line = xaAlloc(sizeof(FlowWord) * max(nwords, 1));
    int32 n = 0, x = 0;

    for (int32 i = 0; i < nwords; i++) {
        FlowWord word = { 0 };
        if (i < nbefore)
            word.text = before.a[i];
        else if (!para->button || i > nbefore)
            word.text = after.a[i - nbefore - (para->button ? 1 : 0)];
        word.w = word.text ? cxuiFontAdvance(font, word.text) : self->btnrect.w;

        if (n > 0 && x + word.w > width) {
            drawLine(self, d, font, line, n, y, left, width, height);
            y += height + (int32)(LINE_GAP * scale);
            n = x = 0;
        }
        word.x    = x;
        line[n++] = word;
        x += word.w + space;
    }
    drawLine(self, d, font, line, n, y, left, width, height);

    xaFree(line);
    saDestroy(&before);
    saDestroy(&after);
    return y + height + (int32)(para->gap * scale);
}

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    FlowText* self = stvlNextPtr(cvars);
    CxUiSize sz    = cxuiDrawSize(ev->draw);
    float32 scale  = cxuiDrawScale(ev->draw);
    int32 x        = (int32)(MARGIN_X * scale);
    int32 y        = (int32)(MARGIN_Y * scale);

    cxuiDrawFill(ev->draw, 0, 0, sz.w, sz.h, colorPanel);
    foreach (sarray, idx, FlowPara*, para, self->paras) {
        if (!para->hidden)
            y = drawPara(self, ev->draw, para, y, x, sz.w - x * 2);
    }

    if (self->progress >= 0) {
        int32 line = max((int32)scale, 1);
        CxUiRect r = { x, y, sz.w - x * 2, (int32)(BAR_HEIGHT * scale) };
        cxuiDrawFrame(ev->draw, r.x, r.y, r.w, r.h, line, colorText);
        cxuiDrawFill(ev->draw,
                     r.x + line * 2,
                     r.y + line * 2,
                     (int32)((r.w - line * 4) * min(self->progress, 1.0f)),
                     r.h - line * 4,
                     colorProgress);
    }

    return CXUI_Handled;
}

static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    FlowText* self = stvlNextPtr(cvars);
    CxUiRect r     = self->btnrect;
    bool hover     = self->hover;
    bool clicked   = false;

    self->hover = ev->action != CXUI_MOUSE_Leave && ev->x >= r.x && ev->y >= r.y &&
        ev->x < r.x + r.w && ev->y < r.y + r.h;

    if (ev->button == CXUI_BTN_Left) {
        if (ev->action == CXUI_MOUSE_Up) {
            clicked       = self->pressed && self->hover;
            self->pressed = false;
        } else {
            self->pressed = self->hover && self->btnenabled;
        }
    }
    if (ev->button || hover != self->hover)
        cxuiCanvasInvalidateAll(self->canvas);

    if (clicked && self->action)
        self->action(self->ui);

    return CXUI_Handled;
}

static CxUiResult onKey(stvlist* cvars, CxUiKeyEvent* ev)
{
    FlowText* self = stvlNextPtr(cvars);

    if (!self->action || !self->btnenabled || !ev->down || ev->repeat ||
        (ev->key != CXUI_KEY_Space &&
         ev->key != CXUI_KEY_Enter &&
         ev->key != CXUI_KEY_PadEnter))
        return CXUI_Default;

    self->action(self->ui);
    return CXUI_Handled;
}

_objfactory_guaranteed FlowText* FlowText_create(SubspaceUI* ui, bool center)
{
    FlowText* self;
    self = objInstCreate(FlowText);

    self->ui         = ui;
    self->center     = center;
    self->btnenabled = true;
    self->progress   = -1;
    self->canvas     = cxuiCanvasCreate(NULL);
    cxuiWidgetSetExpand(self->canvas, CXUI_EXPAND_Both);
    cxuiOnPaint(self->canvas, onPaint, stvar(ptr, self));
    cxuiOnMouse(self->canvas, onMouse, stvar(ptr, self));
    cxuiOnKey(self->canvas, onKey, stvar(ptr, self));

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool FlowText_init(_In_ FlowText* self)
{
    // Autogen begins -----
    saInit(&self->paras, object, 1);
    return true;
    // Autogen ends -------
}

void FlowText_add(_In_ FlowText* self, _In_opt_ strref text, float32 size, bool bold, int32 gap)
{
    FlowPara* para = flowparaCreate(text, size, bold, gap);
    saPushC(&self->paras, object, &para);
}

void FlowText_addButton(_In_ FlowText* self, _In_opt_ strref before, _In_opt_ strref title,
                        _In_opt_ strref image, _In_opt_ strref after, float32 size, int32 gap,
                        uiActionFn action)
{
    FlowPara* para = flowparaCreate(before, size, false, gap);
    para->button   = true;
    strDup(&para->after, after);
    saPushC(&self->paras, object, &para);

    strDup(&self->btntitle, title);
    strDup(&self->btnimage, image);
    self->action = action;
}

void FlowText_setButtonEnabled(_In_ FlowText* self, bool enabled)
{
    if (self->btnenabled == enabled)
        return;

    self->btnenabled = enabled;
    cxuiCanvasInvalidateAll(self->canvas);
}

void FlowText_setButtonText(_In_ FlowText* self, _In_opt_ strref before)
{
    foreach (sarray, idx, FlowPara*, para, self->paras) {
        if (para->button) {
            strDup(&para->text, before);
            para->hidden = strEmpty(before);
            flowtextSetButtonEnabled(self, !para->hidden);
        }
    }
    cxuiCanvasInvalidateAll(self->canvas);
}

void FlowText_setText(_In_ FlowText* self, int32 para, _In_opt_ strref text)
{
    if (para < 0 || para >= saSize(self->paras))
        return;
    strDup(&self->paras.a[para]->text, text);
    self->paras.a[para]->hidden = strEmpty(text);
    cxuiCanvasInvalidateAll(self->canvas);
}

void FlowText_setProgress(_In_ FlowText* self, float32 value)
{
    self->progress = value;
    cxuiCanvasInvalidateAll(self->canvas);
}

void FlowText_destroy(_In_ FlowText* self)
{
    cxuiDestroy(self->canvas);
    // Autogen begins -----
    objRelease(&self->canvas);
    saDestroy(&self->paras);
    strDestroy(&self->btntitle);
    strDestroy(&self->btnimage);
    objRelease(&self->btnfont);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/widget/flowtext.auto.inc"
// clang-format on
// Autogen ends -------
