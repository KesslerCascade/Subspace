// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/page/keybinds/keybindspage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "kbmgr/kbmgr.h"
#include "kbmgr/keymap.h"
#include "ui/subspaceui.h"
#include "ui/widget/uitext.h"

// In device-independent pixels
#define LIST_WIDTH  390
// whole pixels at every quarter scale without the border, so that a list that fits has no scroll bar
#define LIST_HEIGHT 426
#define ROW_HEIGHT  23
#define KEY_WIDTH   84

static const CxUiColor listbg     = CXUI_HEX(0xffffff);
static const CxUiColor listtext   = CXUI_HEX(0x000000);
static const CxUiColor hovercolor = CXUI_HEX(0xadd8e6);
static const CxUiColor bindcolor  = CXUI_HEX(0xffb81c);

_objfactory_guaranteed KeybindsPage* KeybindsPage_create(SubspaceUI* ui)
{
    KeybindsPage* self;
    self = objInstCreate(KeybindsPage);

    self->ui      = ui;
    self->ss      = ui->ss;
    self->hover   = -1;
    self->binding = -1;

    self->name = _S"keybinds";
    strDup(&self->title, langGet(self->ss, _S"settings_keybinds"));
    strDup(&self->imgname, _S"keycap-small");

    objInstInit(self);

    return self;
}

_objinit_guaranteed bool KeybindsPage_init(_In_ KeybindsPage* self)
{
    // Autogen begins -----
    saInit(&self->binds, object, 1);
    return true;
    // Autogen ends -------
}

static CxUiResult onPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    KeybindsPage* self = stvlNextPtr(cvars);
    CxUiWidget* list   = CxUiWidget(self->list);
    CxUiDraw* d        = ev->draw;
    CxUiSize sz        = cxuiDrawSize(d);
    float32 scale      = cxuiDrawScale(d);
    int32 rowh         = cxuiPx(self->list, ROW_HEIGHT);
    int32 keyw         = cxuiPx(self->list, KEY_WIDTH);
    int32 pad          = cxuiPx(self->list, 5);
    CxUiFont* namefont = uiFontFor(&self->namefont, list, _S"ui", 9, 0);
    CxUiFont* keyfont  = uiFontFor(&self->keyfont, list, _S"Courier New;monospace", 11, CXUI_FONT_Bold);
    string key         = 0;

    cxuiDrawFill(d, 0, 0, sz.w, sz.h, listbg);

    foreach (sarray, idx, KeyBind*, bind, self->binds) {
        CxUiRect row = { 0, idx * rowh, sz.w, rowh };
        if (idx == self->binding)
            cxuiDrawFill(d, row.x, row.y, row.w, row.h, bindcolor);
        else if (idx == self->hover)
            cxuiDrawFill(d, row.x, row.y, row.w, row.h, hovercolor);

        uiTextDrawFit(d,
                      namefont,
                      (CxUiRect){ pad, row.y, sz.w - keyw - pad * 2, rowh },
                      langGet(self->ss, bind->name),
                      CXUI_TEXT_Left | CXUI_TEXT_Middle,
                      listtext);

        strClear(&key);
        if (idx == self->binding)
            strDup(&key, _S"...");
        else
            keymapDisplay(&key, bind->key);
        cxuiDrawTextBox(d,
                        keyfont,
                        (CxUiRect){ sz.w - keyw, row.y, keyw - pad, rowh },
                        key,
                        CXUI_TEXT_Left | CXUI_TEXT_Middle,
                        listtext);
    }

    strDestroy(&key);
    return CXUI_Handled;
}

static CxUiResult onMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    KeybindsPage* self = stvlNextPtr(cvars);
    int32 rowh         = cxuiPx(self->list, ROW_HEIGHT);
    int32 row          = ev->y >= 0 ? ev->y / rowh : -1;
    if (row >= saSize(self->binds) || ev->action == CXUI_MOUSE_Leave)
        row = -1;

    if (ev->button == CXUI_BTN_Left && ev->action == CXUI_MOUSE_Up) {
        if (row >= 0)
            keybindspageStartBind(self, row);
    } else if (ev->button != 0 && ev->action != CXUI_MOUSE_Up) {
        // a click anywhere cancels; one on a row starts over there when it's released
        keybindspageCancelBind(self);
    } else {
        keybindspageSetHover(self, row);
    }

    return CXUI_Handled;
}

static CxUiResult onKey(stvlist* cvars, CxUiKeyEvent* ev)
{
    KeybindsPage* self = stvlNextPtr(cvars);

    if (!ev->down)
        return self->binding >= 0 ? CXUI_Handled : CXUI_Default;

    if (self->binding >= 0) {
        if (!ev->repeat) {
            // Escape unbinds; a key that can't be bound changes nothing
            int32 key = ev->key == CXUI_KEY_Escape ? 0 : keymapFromEvent(ev);
            if (key != 0 || ev->key == CXUI_KEY_Escape)
                kbmgrBind(self->ss->kbmgr, self->binds.a[self->binding]->name, key);
            keybindspageCancelBind(self);
        }
        return CXUI_Handled;
    }

    if (ev->repeat && (ev->key == CXUI_KEY_Space || ev->key == CXUI_KEY_Enter ||
                       ev->key == CXUI_KEY_PadEnter))
        return CXUI_Handled;

    switch (ev->key) {
    case CXUI_KEY_Up:
        keybindspageSetHover(self, clamplow(self->hover - 1, 0));
        return CXUI_Handled;
    case CXUI_KEY_Down:
        keybindspageSetHover(self, clamphigh(self->hover + 1, saSize(self->binds) - 1));
        return CXUI_Handled;
    case CXUI_KEY_Space:
    case CXUI_KEY_Enter:
    case CXUI_KEY_PadEnter:
        if (self->hover < 0)
            return CXUI_Default;
        keybindspageStartBind(self, self->hover);
        return CXUI_Handled;
    }

    return CXUI_Default;
}

static CxUiResult onFocus(stvlist* cvars, CxUiFocusEvent* ev)
{
    KeybindsPage* self = stvlNextPtr(cvars);
    if (!ev->gained) {
        keybindspageCancelBind(self);
        keybindspageSetHover(self, -1);
    }
    return CXUI_Handled;
}


extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool KeybindsPage_make(_In_ KeybindsPage* self)
{
    CxUiBox* box = pageColumn();

    pageText(box, langGet(self->ss, _S"keybind_instructions"), 45);
    pageText(box, langGet(self->ss, _S"keybind_note"), 82);

    CxUiScrollBox* scroll = cxuiScrollBoxCreate(&(CxUiScrollBoxDesc){ .orient = CXUI_ORIENT_V,
                                                                      .scroll = CXUI_EXPAND_V,
                                                                      .bgRole = CXUI_PAL_Content });
    cxuiWidgetSetExpand(scroll, CXUI_EXPAND_Both);
    self->list = cxuiCanvasCreate(NULL);
    cxuiWidgetSetExpand(self->list, CXUI_EXPAND_Both);
    cxuiOnPaint(self->list, onPaint, stvar(ptr, self));
    cxuiOnMouse(self->list, onMouse, stvar(ptr, self));
    cxuiOnKey(self->list, onKey, stvar(ptr, self));
    cxuiOnFocus(self->list, onFocus, stvar(ptr, self));
    cxuiContainerAppend(scroll, self->list);

    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .orient = CXUI_ORIENT_V, .border = 1 });
    cxuiWidgetSetNaturalSize(frame, cxuiLen(LIST_WIDTH), cxuiLen(LIST_HEIGHT));
    cxuiWidgetSetExpand(frame, CXUI_EXPAND_Stop);
    cxuiWidgetSetAlign(frame, CXUI_ALIGN_Center, CXUI_ALIGN_Start);
    cxuiContainerAppend(frame, scroll);
    cxuiContainerAppend(box, frame);

    self->tip = pageText(box, _S"", 30);

    self->h = CxUiWidget(box);
    objRelease(&scroll);
    objRelease(&frame);
    return true;
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool KeybindsPage_update(_In_ KeybindsPage* self)
{
    keybindspageCancelBind(self);
    keybindspageFillList(self);
    return true;
}

void KeybindsPage_fillList(_In_ KeybindsPage* self)
{
    KBMgr* kbmgr = self->ss->kbmgr;

    saClear(&self->binds);
    withReadLock (&kbmgr->kbmgrlock) {
        foreach (hashtable, hti, kbmgr->binds) {
            KeyBind* bind         = (KeyBind*)htiVal(object, hti);
            SubspaceFeature* feat = objAcquireFromWeak(SubspaceFeature, bind->owner);
            if (!feat || featureIsEnabled(feat))
                saPush(&self->binds, object, bind);
            objRelease(&feat);
        }
    }

    if (self->hover >= saSize(self->binds))
        keybindspageSetHover(self, -1);
    cxuiWidgetSetNaturalSize(self->list,
                             cxuiLen(100),
                             cxuiLen(ROW_HEIGHT * clamplow(saSize(self->binds), 1)));
    cxuiCanvasInvalidateAll(self->list);
}

// Shows what the row that is lit does
static void updateTip(KeybindsPage* self)
{
    int32 row = self->binding >= 0 ? self->binding : self->hover;
    if (row >= 0 && row < saSize(self->binds)) {
        string key = 0;
        strConcat(&key, self->binds.a[row]->name, _S"_tip");
        cxuiLabelSetText(self->tip, langGet(self->ss, key));
        strDestroy(&key);
    } else {
        cxuiLabelSetText(self->tip, _S"");
    }
}

void KeybindsPage_setHover(_In_ KeybindsPage* self, int32 row)
{
    if (self->binding >= 0 || self->hover == row)
        return;

    self->hover = row;
    updateTip(self);
    cxuiCanvasInvalidateAll(self->list);
}

void KeybindsPage_startBind(_In_ KeybindsPage* self, int32 row)
{
    self->binding = row;
    self->hover   = -1;
    // every key goes to the list until there is one to bind
    cxuiCanvasSetKeyCapture(self->list, CXUI_KEYCAPTURE_On);
    updateTip(self);
    cxuiCanvasInvalidateAll(self->list);
}

void KeybindsPage_cancelBind(_In_ KeybindsPage* self)
{
    if (self->binding < 0)
        return;

    self->binding = -1;
    cxuiCanvasSetKeyCapture(self->list, 0);
    updateTip(self);
    cxuiCanvasInvalidateAll(self->list);
}

void KeybindsPage_destroy(_In_ KeybindsPage* self)
{
    // Autogen begins -----
    objRelease(&self->list);
    objRelease(&self->namefont);
    objRelease(&self->keyfont);
    saDestroy(&self->binds);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/page/keybinds/keybindspage.auto.inc"
// clang-format on
// Autogen ends -------
