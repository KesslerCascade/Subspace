// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/page/features/featurespage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "feature/featureregistry.h"
#include "ui/subspaceui.h"
#include "ui/widget/uitext.h"

#define CARD_HEIGHT 75

static const CxUiColor cardbg          = CXUI_HEX(0xffffff);
static const CxUiColor cardbgenabled   = CXUI_HEX(0xf0fff0);
static const CxUiColor cardbgunavail   = CXUI_HEX(0xc8c8c8);
static const CxUiColor cardtext        = CXUI_HEX(0x000000);
static const CxUiColor cardtextunavail = CXUI_HEX(0x606060);
static const CxUiColor cardhover       = CXUI_HEX(0x6060c0);

_objinit_guaranteed bool FeaturesPage_init(_In_ FeaturesPage* self)
{
    // Autogen begins -----
    saInit(&self->cards, object, 1);
    return true;
    // Autogen ends -------
}

_objfactory_guaranteed FeaturesPage* FeaturesPage_create(SubspaceUI* ui)
{
    FeaturesPage* self;
    self = objInstCreate(FeaturesPage);

    self->ui = ui;
    self->ss = ui->ss;

    self->name = _S"features";
    strDup(&self->title, langGet(self->ss, _S"settings_features"));
    strDup(&self->imgname, _S"puzzle-piece-small");

    objInstInit(self);
    return self;
}

static void toggle(FeatureCard* self)
{
    bool allowed = false, enabled = false;
    withReadLock (&self->feat->lock) {
        allowed = self->feat->available && !self->feat->locked;
        enabled = self->feat->enabled;
    }

    if (allowed)
        featureEnable(self->feat, !enabled);
}

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    FeatureCard* self = stvlNextPtr(cvars);
    CxUiDraw* d       = ev->draw;
    CxUiSize sz       = cxuiDrawSize(d);
    float32 scale     = cxuiDrawScale(d);
    bool highlight    = self->available && !self->locked && (self->focus || self->hover);
    CxUiColor fg      = self->available ? cardtext : cardtextunavail;
    CxUiFont* title   = uiFontFor(&self->titlefont, CxUiWidget(self->canvas), UI_FONT_SANS, 9, CXUI_FONT_Bold);
    CxUiFont* desc    = uiFontFor(&self->descfont, CxUiWidget(self->canvas), UI_FONT_SANS, 9, 0);

    cxuiDrawFill(d,
                 0,
                 0,
                 sz.w,
                 sz.h,
                 !self->available ? cardbgunavail : (self->enabled ? cardbgenabled : cardbg));
    cxuiDrawFrame(d,
                  0,
                  0,
                  sz.w,
                  sz.h,
                  cxuiPx(self->canvas, highlight ? 4 : 1),
                  highlight ? cardhover : cardtext);

    CxUiFontMetrics fm;
    cxuiFontMetrics(title, &fm);
    int32 margin = cxuiPx(self->canvas, 8);
    CxUiRect box = { margin, margin, sz.w - margin * 2, fm.height };

    if (self->locked) {
        CxUiImage* img = ssuiImage(self->ui, _S"lock", scale);
        if (img) {
            CxUiSize isz = cxuiImageSize(img);
            cxuiDrawImage(d,
                          img,
                          NULL,
                          (CxUiRect){ box.x + box.w - isz.w, box.y, isz.w, isz.h });
            box.w -= isz.w + cxuiPx(self->canvas, 6);
        }
    }

    if (self->enabled && self->available) {
        CxUiFont* small = uiFontFor(&self->enabledfont,
                                    CxUiWidget(self->canvas),
                                    UI_FONT_SANS,
                                    8,
                                    CXUI_FONT_Italic);
        strref text = langGet(self->ss, _S"feature_enabled");
        cxuiDrawTextBox(d, small, box, text, CXUI_TEXT_Right | CXUI_TEXT_Middle, fg);
        box.w -= cxuiFontAdvance(small, text) + cxuiPx(self->canvas, 6);
    }

    uiTextDrawFit(d, title, box, self->title, CXUI_TEXT_Left | CXUI_TEXT_Middle, fg);

    int32 top = box.y + box.h + cxuiPx(self->canvas, 6);
    uiTextDrawWrapped(d,
                      desc,
                      (CxUiRect){ margin, top, sz.w - margin * 2, sz.h - top - cxuiPx(self->canvas, 2) },
                      self->desc,
                      CXUI_TEXT_Left,
                      fg);
    return CXUI_Handled;
}

static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    FeatureCard* self = stvlNextPtr(cvars);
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

    if (clicked)
        toggle(self);
    return CXUI_Handled;
}

static CxUiResult onKey(stvlist* cvars, CxUiKeyEvent* ev)
{
    FeatureCard* self = stvlNextPtr(cvars);

    if (!ev->down || ev->repeat || ev->key != CXUI_KEY_Space)
        return CXUI_Default;

    toggle(self);
    return CXUI_Handled;
}

static CxUiResult onFocus(stvlist* cvars, CxUiFocusEvent* ev)
{
    FeatureCard* self = stvlNextPtr(cvars);
    // the border shouldn't stick around just because clicking gave it focus
    self->focus = ev->gained && !self->pressed;
    cxuiCanvasInvalidateAll(self->canvas);
    return CXUI_Handled;
}

_objfactory_guaranteed FeatureCard* FeatureCard_create(SubspaceUI* ui, SubspaceFeature* feat)
{
    FeatureCard* self;
    self = objInstCreate(FeatureCard);

    self->ss   = ui->ss;
    self->ui   = ui;
    self->feat = feat;

    string key = 0;
    strConcat(&key, _S"feature_", feat->name);
    strLower(&key);
    strDup(&self->title, langGet(self->ss, key));
    strAppend(&key, _S"_desc");
    strDup(&self->desc, langGet(self->ss, key));
    strDestroy(&key);

    self->canvas = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(self->canvas, cxuiLen(100), cxuiLen(CARD_HEIGHT));
    cxuiWidgetSetExpand(self->canvas, CXUI_EXPAND_H);
    cxuiOnPaint(self->canvas, onPaint, stvar(ptr, self));
    cxuiOnMouse(self->canvas, onMouse, stvar(ptr, self));
    cxuiOnKey(self->canvas, onKey, stvar(ptr, self));
    cxuiOnFocus(self->canvas, onFocus, stvar(ptr, self));

    objInstInit(self);
    return self;
}

void FeatureCard_update(_In_ FeatureCard* self)
{
    bool hidden = false;

    withReadLock (&self->feat->lock) {
        self->available = self->feat->available;
        self->enabled   = self->feat->enabled;
        self->locked    = self->feat->locked;
        hidden          = self->feat->hidden || (!self->feat->available && self->feat->optional);
    }

    cxuiWidgetSetVisible(self->canvas, !hidden);
    cxuiCanvasInvalidateAll(self->canvas);
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool FeaturesPage_make(_In_ FeaturesPage* self)
{
    CxUiScrollBox* box = cxuiScrollBoxCreate(&(CxUiScrollBoxDesc){ .orient = CXUI_ORIENT_V,
                                                                   .scroll = CXUI_EXPAND_V,
                                                                   .margin = { 10, 12, 10, 10 },
                                                                   .gap    = 7 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);

    pageText(box, langGet(self->ss, _S"settings_features_instruction"), 40);

    foreach (hashtable, hti, self->ss->freg->features) {
        FeatureCard* card = featurecardCreate(self->ui, (SubspaceFeature*)htiVal(object, hti));
        cxuiContainerAppend(box, card->canvas);
        saPushC(&self->cards, object, &card);
    }

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool FeaturesPage_update(_In_ FeaturesPage* self)
{
    foreach (sarray, idx, FeatureCard*, card, self->cards) {
        featurecardUpdate(card);
    }
    return true;
}

void FeaturesPage_destroy(_In_ FeaturesPage* self)
{
    // Autogen begins -----
    saDestroy(&self->cards);
    // Autogen ends -------
}

void FeatureCard_destroy(_In_ FeatureCard* self)
{
    // Autogen begins -----
    objRelease(&self->canvas);
    strDestroy(&self->title);
    strDestroy(&self->desc);
    objRelease(&self->titlefont);
    objRelease(&self->descfont);
    objRelease(&self->enabledfont);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/page/features/featurespage.auto.inc"
// clang-format on
// Autogen ends -------
