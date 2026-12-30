// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/infoblock/infoblockpage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "feature/infoblock/infoblock.h"
#include "ui/subspaceui.h"

static strref infoitems[]     = { _S"ssver", _S"ftlver", _S"fps", _S"sector", _S"seed" };
static const int numinfoitems = 5;

#define LIST_HEIGHT 188

_objfactory_guaranteed InfoBlockPage* InfoBlockPage_create(InfoBlock* feature, SubspaceUI* ui)
{
    InfoBlockPage* self;
    self = objInstCreate(InfoBlockPage);

    self->feature = feature;
    self->owner   = objGetWeak(SubspaceFeature, feature);
    self->ui      = ui;
    self->ss      = ui->ss;

    self->name = _S"infoblock";
    strDup(&self->title, langGet(self->ss, _S"feature_infoblock"));
    strDup(&self->imgname, _S"infoblock");

    objInstInit(self);

    return self;
}

static void updateButtons(InfoBlockPage* self)
{
    int32 val   = cxuiListValue(self->enabledlist);
    int32 count = cxuiListCount(self->enabledlist);

    cxuiWidgetSetEnabled(self->upbtn, val > 0);
    cxuiWidgetSetEnabled(self->downbtn, val >= 0 && val < count - 1);
    cxuiWidgetSetEnabled(self->removebtn, val >= 0);
    cxuiWidgetSetEnabled(self->addbtn, cxuiListValue(self->disabledlist) >= 0);
}

static CxUiResult onSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    updateButtons(stvlNextPtr(cvars));
    return CXUI_Handled;
}

// Moves a line from one place to another and selects it there
static void moveLine(InfoBlockPage* self, sa_string* from, int32 fromidx, sa_string* to,
                     int32 toidx)
{
    if (fromidx < 0 || fromidx >= saSize(*from))
        return;

    string line = 0;
    saExtract(from, fromidx, string, &line);
    toidx = clamp(toidx, 0, saSize(*to));
    saInsert(to, toidx, string, line);
    strDestroy(&line);

    infoblockpageSave(self);
    infoblockpageUpdate(self);
    cxuiListSetValue(self->enabledlist, to == &self->order ? toidx : -1);
    cxuiListSetValue(self->disabledlist, to == &self->order ? -1 : toidx);
    updateButtons(self);
}

static CxUiResult onUp(stvlist* cvars, CxUiActivateEvent* ev)
{
    InfoBlockPage* self = stvlNextPtr(cvars);
    int32 val           = cxuiListValue(self->enabledlist);
    if (val > 0)
        moveLine(self, &self->order, val, &self->order, val - 1);
    return CXUI_Handled;
}

static CxUiResult onDown(stvlist* cvars, CxUiActivateEvent* ev)
{
    InfoBlockPage* self = stvlNextPtr(cvars);
    int32 val           = cxuiListValue(self->enabledlist);
    if (val < saSize(self->order) - 1)
        moveLine(self, &self->order, val, &self->order, val + 1);
    return CXUI_Handled;
}

static CxUiResult onRemove(stvlist* cvars, CxUiActivateEvent* ev)
{
    InfoBlockPage* self = stvlNextPtr(cvars);
    moveLine(self,
             &self->order,
             cxuiListValue(self->enabledlist),
             &self->orderdisabled,
             saSize(self->orderdisabled));
    return CXUI_Handled;
}

static CxUiResult onAdd(stvlist* cvars, CxUiActivateEvent* ev)
{
    InfoBlockPage* self = stvlNextPtr(cvars);
    moveLine(self,
             &self->orderdisabled,
             cxuiListValue(self->disabledlist),
             &self->order,
             saSize(self->order));
    return CXUI_Handled;
}

// Adds a row with a list, and a column for its buttons
static CxUiList* addList(InfoBlockPage* self, CxUiBox* box, CxUiBox** buttons)
{
    CxUiBox* row = pageRow(box, 4);

    CxUiList* list = cxuiListCreate(NULL);
    cxuiWidgetSetNaturalSize(list, cxuiLen(100), cxuiLen(LIST_HEIGHT));
    cxuiWidgetSetExpand(list, CXUI_EXPAND_H);
    cxuiOnChange(list, onSelect, stvar(ptr, self));
    cxuiContainerAppend(row, list);

    *buttons = pageStack(row, 4);
    cxuiWidgetSetNaturalSize(*buttons, cxuiLen(30), cxuiLen(LIST_HEIGHT));
    cxuiWidgetSetExpand(*buttons, CXUI_EXPAND_Stop);

    CxUiList* ret = list;
    objRelease(&list);
    return ret;
}

static CxUiButton* addListButton(InfoBlockPage* self, CxUiBox* buttons, strref title,
                                 CxUiActivateFn clicked)
{
    CxUiButton* button = pageButton(buttons, title, clicked, self);
    cxuiWidgetSetNaturalSize(button, cxuiLen(30), cxuiLen(28));
    cxuiWidgetSetEnabled(button, false);
    return button;
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool InfoBlockPage_make(_In_ InfoBlockPage* self)
{
    CxUiBox* box = pageColumn();
    CxUiBox* buttons;

    pageText(box, langGet(self->ss, _S"infoblock_instructions"), 34);

    pageLabel(box, langGet(self->ss, _S"infoblock_enabled"));
    self->enabledlist = addList(self, box, &buttons);
    self->upbtn       = addListButton(self, buttons, _S"^", onUp);
    self->downbtn     = addListButton(self, buttons, _S"v", onDown);
    pageFill(buttons);
    self->removebtn = addListButton(self, buttons, _S"-", onRemove);

    pageSpace(box, 1, 8);
    pageLabel(box, langGet(self->ss, _S"infoblock_disabled"));
    self->disabledlist = addList(self, box, &buttons);
    self->addbtn       = addListButton(self, buttons, _S"+", onAdd);

    self->h = CxUiWidget(box);
    return true;
}

static void fillList(InfoBlockPage* self, CxUiList* list, sa_string lines)
{
    sa_string titles = saInitNone;
    string key       = 0;

    saInit(&titles, string, saSize(lines));
    foreach (sarray, idx, string, line, lines) {
        strConcat(&key, _S"infoblock_", line);
        saPush(&titles, strref, langGet(self->ss, key));
    }
    cxuiListSetItems(list, titles);

    strDestroy(&key);
    saDestroy(&titles);
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool InfoBlockPage_update(_In_ InfoBlockPage* self)
{
    // first time; update the order from saved settings
    // This is O(n^2) so only do it once
    if (saSize(self->order) == 0 && saSize(self->orderdisabled) == 0) {
        ssdLockedTransaction(self->feature->settings)
        {
            for (int j = 0; j < numinfoitems; j++) {
                for (int i = 0; i < numinfoitems; i++) {
                    if (ssdVal(int32, self->feature->settings, infoitems[i], 0) == j) {
                        saPush(&self->order, strref, infoitems[i]);
                    }
                }
            }

            for (int i = 0; i < numinfoitems; i++) {
                if (ssdVal(int32, self->feature->settings, infoitems[i], 0) == -1) {
                    saPush(&self->orderdisabled, strref, infoitems[i]);
                }
            }
        }
    }

    fillList(self, self->enabledlist, self->order);
    fillList(self, self->disabledlist, self->orderdisabled);
    updateButtons(self);
    return true;
}

void InfoBlockPage_save(_In_ InfoBlockPage* self)
{
    if (saSize(self->order) == 0 && saSize(self->orderdisabled) == 0)
        return;

    ssdLockedTransaction(self->feature->settings)
    {
        foreach (sarray, idx, string, iname, self->order) {
            ssdSet(self->feature->settings, iname, true, stvar(int32, idx));
        }

        foreach (sarray, idx, string, iname, self->orderdisabled) {
            ssdSet(self->feature->settings, iname, true, stvar(int32, -1));
        }
    }

    foreach (sarray, idx, string, iname, self->order) {
        featureSendSettingCur(self->feature, iname);
    }
    foreach (sarray, idx, string, iname, self->orderdisabled) {
        featureSendSettingCur(self->feature, iname);
    }
}

_objinit_guaranteed bool InfoBlockPage_init(_In_ InfoBlockPage* self)
{
    // Autogen begins -----
    saInit(&self->order, string, 1);
    saInit(&self->orderdisabled, string, 1);
    return true;
    // Autogen ends -------
}

void InfoBlockPage_destroy(_In_ InfoBlockPage* self)
{
    // Autogen begins -----
    saDestroy(&self->order);
    saDestroy(&self->orderdisabled);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "feature/infoblock/infoblockpage.auto.inc"
// clang-format on
// Autogen ends -------
