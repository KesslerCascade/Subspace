// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/welcome/gamecard.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "gamemgr/gamemgr.h"
#include "ui/panel/welcome/welcomepanel.h"
#include "ui/subspaceui.h"
#include "ui/widget/uitext.h"

#define CARD_HEIGHT 75
#define ICON_SIZE   16

static void refresh(GameCard* self)
{
    const CardColors* colors = self->colors;
    self->bg = strEq(self->compat, _S"incompat") ? colors->bgOff :
                                                   (self->chosen ? colors->bgOn : colors->bg);
    cxuiCanvasInvalidateAll(self->canvas);
}

_objfactory_guaranteed GameCard* GameCard_create(WelcomePanel* panel, _In_opt_ strref exe,
                                                 _In_opt_ strref store)
{
    GameCard* self;
    self = objInstCreate(GameCard);

    self->panel     = panel;
    self->clickable = true;
    strDup(&self->exe, exe);
    strDup(&self->store, store);
    cardMake(self, panel->ui, CARD_HEIGHT, &cardDark);

    objInstInit(self);
    refresh(self);
    return self;
}

void GameCard_check(_In_ GameCard* self)
{
    GameInstState state = self->inst ? ginstGetState(self->inst) : GI_Failed;

    if (state == GI_Validated) {
        withReadLock (&self->inst->lock) {
            ginstGetVersion(self->inst, &self->version);
            ginstGetCompat(self->inst, &self->compat);
        }
    } else if (state == GI_Failed || state == GI_Exited) {
        strClear(&self->version);
        strDup(&self->compat, _S"incompat");
    }
    refresh(self);
}

void GameCard_setChosen(_In_ GameCard* self, bool chosen)
{
    self->chosen = chosen;
    refresh(self);
}

bool GameCard_usable(_In_ GameCard* self)
{
    return strEq(self->compat, _S"full") || strEq(self->compat, _S"partial");
}

extern void Card_draw(_In_ Card* self, CxUiDraw* d, CxUiRect box);   // parent
#define parent_draw(d, box) Card_draw((Card*)(self), d, box)
void GameCard_draw(_In_ GameCard* self, CxUiDraw* d, CxUiRect box)
{
    CxUiFont* font = uiFontFor(&self->textfont, CxUiWidget(self->canvas), UI_FONT_SANS, 9, 0);
    CxUiRect title = box;
    string text    = 0;

    if (!strEmpty(self->version)) {
        strNConcat(&text, langGet(self->ss, _S"settings_ftl_ver"), _S" ", self->version);
        cxuiDrawTextBox(d, font, title, text, CXUI_TEXT_Right | CXUI_TEXT_Top, self->colors->text);
        title.w -= cxuiFontAdvance(font, text) + cxuiPx(self->canvas, 6);
    }

    int32 used = cardDrawTitle(self,
                               d,
                               title,
                               strEmpty(self->store) ? langGet(self->ss, _S"ftl") : self->store,
                               self->colors->text);

    CxUiFontMetrics fm;
    cxuiFontMetrics(font, &fm);
    pathParent(&text, self->exe);
    pathToPlatform(&text, text);
    uiTextDrawFit(d,
                  font,
                  (CxUiRect){ box.x, box.y + used, box.w, fm.height },
                  text,
                  CXUI_TEXT_Left | CXUI_TEXT_Middle,
                  self->colors->textDim);

    // the result along the bottom
    int32 icon    = cxuiPx(self->canvas, ICON_SIZE);
    int32 height  = max(icon, fm.height);
    CxUiRect line = { box.x, box.y + box.h - height, box.w, height };
    if (self->chosen) {
        CxUiImage* check = ssuiImage(self->ui, _S"fate-installed", cxuiDrawScale(d));
        if (check) {
            CxUiSize sz = cxuiImageSize(check);
            cxuiDrawImage(d,
                          check,
                          NULL,
                          (CxUiRect){ line.x + line.w - sz.w, line.y + (line.h - sz.h) / 2, sz.w, sz.h });
            line.w -= sz.w + cxuiPx(self->canvas, 6);
        }
    }
    if (!strEmpty(self->compat)) {
        strConcat(&text, _S"compat-", self->compat);
        CxUiImage* img = ssuiImage(self->ui, text, cxuiDrawScale(d));
        if (img)
            cxuiDrawImage(d, img, NULL, (CxUiRect){ line.x, line.y, icon, icon });
        line.x += icon + cxuiPx(self->canvas, 4);
        line.w -= icon + cxuiPx(self->canvas, 4);
        strConcat(&text, _S"welcome_compat_", self->compat);
    } else {
        strDup(&text, _S"welcome_checking");
    }
    uiTextDrawFit(d,
                  font,
                  line,
                  langGet(self->ss, text),
                  CXUI_TEXT_Left | CXUI_TEXT_Middle,
                  self->colors->text);
    strDestroy(&text);
}

extern void Card_clicked(_In_ Card* self);   // parent
#define parent_clicked() Card_clicked((Card*)(self))
void GameCard_clicked(_In_ GameCard* self)
{
    welcomepanelPick(self->panel, self);
}

void GameCard_destroy(_In_ GameCard* self)
{
    // Autogen begins -----
    strDestroy(&self->exe);
    strDestroy(&self->store);
    objRelease(&self->inst);
    strDestroy(&self->compat);
    strDestroy(&self->version);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/welcome/gamecard.auto.inc"
// clang-format on
// Autogen ends -------
