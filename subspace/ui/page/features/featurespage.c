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

// until its width is known
#define CARD_HEIGHT 75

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

extern void Card_clicked(_In_ Card* self);   // parent
#define parent_clicked() Card_clicked((Card*)(self))
void FeatureCard_clicked(_In_ FeatureCard* self)
{
    bool allowed = false, enabled = false;
    withReadLock (&self->feat->lock) {
        allowed = self->feat->available && !self->feat->locked;
        enabled = self->feat->enabled;
    }

    if (allowed)
        featureEnable(self->feat, !enabled);
}

static CxUiFont* descFont(FeatureCard* self)
{
    return uiFontFor(&self->textfont, CxUiWidget(self->canvas), UI_FONT_SANS, 9, 0);
}

extern void Card_draw(_In_ Card* self, CxUiDraw* d, CxUiRect box);   // parent
#define parent_draw(d, box) Card_draw((Card*)(self), d, box)
void FeatureCard_draw(_In_ FeatureCard* self, CxUiDraw* d, CxUiRect box)
{
    CxUiColor fg    = self->available ? self->colors->text : self->colors->textDim;
    CxUiFont* small = uiFontFor(&self->enabledfont,
                                CxUiWidget(self->canvas),
                                UI_FONT_SANS,
                                8,
                                CXUI_FONT_Italic);
    strref enabled  = self->enabled && self->available ? langGet(self->ss, _S"feature_enabled") : NULL;
    int32 gap       = cxuiPx(self->canvas, 6);
    CxUiRect title  = box;

    if (self->locked) {
        CxUiImage* img = ssuiImage(self->ui, _S"lock", cxuiDrawScale(d));
        if (img) {
            CxUiSize isz = cxuiImageSize(img);
            cxuiDrawImage(d,
                          img,
                          NULL,
                          (CxUiRect){ box.x + box.w - isz.w, box.y, isz.w, isz.h });
            title.w -= isz.w + gap;
        }
    }

    CxUiRect right = title;
    if (enabled)
        title.w -= cxuiFontAdvance(small, enabled) + gap;

    int32 used = cardDrawTitle(self, d, title, self->title, fg);
    right.h    = used - gap;
    if (enabled)
        cxuiDrawTextBox(d, small, right, enabled, CXUI_TEXT_Right | CXUI_TEXT_Middle, fg);

    box.y += used;
    box.h -= used;
    uiTextDrawWrapped(d, descFont(self), box, self->desc, CXUI_TEXT_Left, fg);
}

extern int32 Card_heightFor(_In_ Card* self, int32 width);   // parent
#define parent_heightFor(width) Card_heightFor((Card*)(self), width)
int32 FeatureCard_heightFor(_In_ FeatureCard* self, int32 width)
{
    return cardTitleHeight(self) + uiTextWrappedHeight(descFont(self), self->desc, width);
}

_objfactory_guaranteed FeatureCard* FeatureCard_create(SubspaceUI* ui, SubspaceFeature* feat,
                                                       const CardColors* colors)
{
    FeatureCard* self;
    self = objInstCreate(FeatureCard);

    self->feat = feat;

    string key = 0;
    strConcat(&key, _S"feature_", feat->name);
    strLower(&key);
    strDup(&self->title, langGet(ui->ss, key));
    strAppend(&key, _S"_desc");
    strDup(&self->desc, langGet(ui->ss, key));
    strDestroy(&key);

    cardMake(self, ui, CARD_HEIGHT, colors);
    objInstInit(self);
    return self;
}

extern void Card_update(_In_ Card* self);   // parent
#define parent_update() Card_update((Card*)(self))
void FeatureCard_update(_In_ FeatureCard* self)
{
    bool hidden = false;

    withReadLock (&self->feat->lock) {
        self->available = self->feat->available;
        self->enabled   = self->feat->enabled;
        self->locked    = self->feat->locked;
        hidden          = self->feat->hidden || (!self->feat->available && self->feat->optional);
    }

    self->clickable = self->available && !self->locked;
    self->bg        = !self->available ? self->colors->bgOff : (self->enabled ? self->colors->bgOn : self->colors->bg);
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
        FeatureCard* card = featurecardCreate(self->ui,
                                              (SubspaceFeature*)htiVal(object, hti),
                                              &cardLight);
        cxuiContainerAppend(box, card->canvas);
        saPushC(&self->cards, object, &card);
    }

    self->h = CxUiWidget(box);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#undef parent_update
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
    strDestroy(&self->title);
    strDestroy(&self->desc);
    objRelease(&self->enabledfont);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/page/features/featurespage.auto.inc"
// clang-format on
// Autogen ends -------
