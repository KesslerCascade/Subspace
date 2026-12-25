// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/widget/imagebutton.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/subspaceui.h"
#include "ui/widget/uitext.h"

#define BUTTON_SIZE 52

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    ImageButton* self = stvlNextPtr(cvars);
    CxUiCanvas* cv    = self->canvas;
    CxUiSize sz       = cxuiDrawSize(ev->draw);
    CxUiPalette* pal  = cxuiWidgetPalette(cv);

    cxuiDrawFill(ev->draw, 0, 0, sz.w, sz.h, cxuiPaletteColor(pal, CXUI_PAL_Panel));

    strref name = self->image;
    if (!cxuiWidgetEffectiveEnabled(cv))
        name = self->disabledimage;
    else if (self->hover)
        name = self->hoverimage;

    CxUiImage* img = ssuiImage(self->ui, name, cxuiDrawScale(ev->draw));
    if (img) {
        CxUiSize isz = cxuiImageSize(img);
        cxuiDrawImage(ev->draw,
                      img,
                      NULL,
                      (CxUiRect){ (sz.w - isz.w) / 2, (sz.h - isz.h) / 2, isz.w, isz.h });
    }

    if (self->focus)
        cxuiDrawFrame(ev->draw, 0, 0, sz.w, sz.h, 1, cxuiPaletteColor(pal, CXUI_PAL_Focus));

    return CXUI_Handled;
}

static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    ImageButton* self = stvlNextPtr(cvars);
    CxUiSize sz       = { 0 };
    bool clicked      = false;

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

    if (clicked) {
        self->at = (CxUiPoint){ ev->x, ev->y };
        self->action(self->ui);
    }

    return CXUI_Handled;
}

static CxUiResult onKey(stvlist* cvars, CxUiKeyEvent* ev)
{
    ImageButton* self = stvlNextPtr(cvars);

    if (!ev->down || ev->repeat || (ev->key != CXUI_KEY_Space &&
         ev->key != CXUI_KEY_Enter &&
         ev->key != CXUI_KEY_PadEnter))
        return CXUI_Default;

    CxUiSize sz = { 0 };
    cxuiCanvasSize(self->canvas, &sz);
    self->at = (CxUiPoint){ sz.w / 2, sz.h / 2 };
    self->action(self->ui);
    return CXUI_Handled;
}

static CxUiResult onFocus(stvlist* cvars, CxUiFocusEvent* ev)
{
    ImageButton* self = stvlNextPtr(cvars);
    self->focus       = ev->gained && !self->pressed;
    cxuiCanvasInvalidateAll(self->canvas);
    return CXUI_Handled;
}

_objfactory_guaranteed ImageButton* ImageButton_create(SubspaceUI* ui, _In_opt_ strref tip,
                                                       uiActionFn action)
{
    ImageButton* self;
    self = objInstCreate(ImageButton);

    self->ui     = ui;
    self->action = action;
    self->canvas = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(self->canvas, cxuiLen(BUTTON_SIZE), cxuiLen(BUTTON_SIZE));
    cxuiWidgetSetExpand(self->canvas, CXUI_EXPAND_None);
    cxuiWidgetSetTip(self->canvas, tip);
    cxuiOnPaint(self->canvas, onPaint, stvar(ptr, self));
    cxuiOnMouse(self->canvas, onMouse, stvar(ptr, self));
    cxuiOnKey(self->canvas, onKey, stvar(ptr, self));
    cxuiOnFocus(self->canvas, onFocus, stvar(ptr, self));

    objInstInit(self);
    return self;
}

void ImageButton_setImages(_In_ ImageButton* self, _In_opt_ strref image, _In_opt_ strref hover,
                           _In_opt_ strref disabled)
{
    strDup(&self->image, image);
    strDup(&self->hoverimage, hover);
    strDup(&self->disabledimage, disabled);
    cxuiCanvasInvalidateAll(self->canvas);
}

void ImageButton_setEnabled(_In_ ImageButton* self, bool enabled)
{
    if (cxuiWidgetEnabled(self->canvas) == enabled)
        return;

    self->hover = self->pressed = false;
    cxuiWidgetSetEnabled(self->canvas, enabled);
    cxuiCanvasInvalidateAll(self->canvas);
}

void ImageButton_destroy(_In_ ImageButton* self)
{
    cxuiDestroy(self->canvas);
    // Autogen begins -----
    objRelease(&self->canvas);
    strDestroy(&self->image);
    strDestroy(&self->hoverimage);
    strDestroy(&self->disabledimage);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/widget/imagebutton.auto.inc"
// clang-format on
// Autogen ends -------
