// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/settingswin.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "backup/backup.h"
#include "feature/featureregistry.h"
#include "ui/page/backup/backuppage.h"
#include "ui/page/features/featurespage.h"
#include "ui/page/keybinds/keybindspage.h"
#include "ui/page/setup/setuppage.h"
#include "ui/page/summaryimage/summaryimagepage.h"
#include "ui/subspaceui.h"
#include "ui/win/mainwin.h"

#ifdef _PLATFORM_WIN
#define LIST_WIDTH 165
#else
#define LIST_WIDTH 205   // the system's font is wider
#endif

static void SettingsWin_registerPages(SettingsWin* self, SubspaceUI* ui)
{
    SettingsPage* p;

    p = SettingsPage(setuppageCreate(ui));
    saPushC(&self->pages, object, &p);
    p = SettingsPage(featurespageCreate(ui));
    saPushC(&self->pages, object, &p);
    p = SettingsPage(keybindspageCreate(ui));
    saPushC(&self->pages, object, &p);
    p = SettingsPage(backuppageCreate(ui));
    saPushC(&self->pages, object, &p);
    p = SettingsPage(summaryimagepageCreate(ui));
    saPushC(&self->pages, object, &p);

    // register pages that belong to features
    foreach (hashtable, hti, self->ss->freg->features) {
        SubspaceFeature* feat = (SubspaceFeature*)htiVal(object, hti);
        SettingsPage* page    = featureCreateSettingsPage(feat, ui);
        if (page)
            saPushC(&self->pages, object, &page);
    }
}

_objfactory_guaranteed SettingsWin* SettingsWin_create(SubspaceUI* ui)
{
    SettingsWin* self;
    self = objInstCreate(SettingsWin);

    self->ss = ui->ss;
    self->ui = ui;

    objInstInit(self);
    SettingsWin_registerPages(self, ui);
    return self;
}

_objinit_guaranteed bool SettingsWin_init(_In_ SettingsWin* self)
{
    // Autogen begins -----
    saInit(&self->pages, object, 1);
    saInit(&self->listed, int32, 1);
    return true;
    // Autogen ends -------
}

static CxUiResult onCloseButton(stvlist* cvars, CxUiActivateEvent* ev)
{
    SettingsWin* self = stvlNextPtr(cvars);
    cxuiWindowClose(self->win);
    return CXUI_Handled;
}

static CxUiResult onClose(stvlist* cvars, CxUiCloseEvent* ev)
{
    SettingsWin* self = stvlNextPtr(cvars);
    // some text fields save what was typed when they lose the focus
    cxuiFocus(self->pagelist);
    return CXUI_Default;
}

static CxUiResult onListChange(stvlist* cvars, CxUiChangeEvent* ev)
{
    SettingsWin* self = stvlNextPtr(cvars);
    int64 row         = cxuiGridSelected(self->pagelist);
    if (row >= 0 && row < saSize(self->listed))
        settingswinShowPage(self, self->listed.a[row]);
    return CXUI_Handled;
}

int64 SettingsWin_rowCount(_In_ SettingsWin* self)
{
    return saSize(self->listed);
}

bool SettingsWin_cell(_In_ SettingsWin* self, _Out_ CxUiCell* out, int64 row, int32 col)
{
    if (row < 0 || row >= saSize(self->listed))
        return false;

    SettingsPage* page = self->pages.a[self->listed.a[row]];
    strDup(&out->text, page->title);
    out->image = ssuiImage(self->ui, page->imgname, cxuiWidgetScale(self->pagelist));
    return true;
}

bool SettingsWin_make(_In_ SettingsWin* self)
{
    if (self->win)
        return true;

    self->win = cxuiWindowCreate(
        &(CxUiWindowDesc){ .title  = langGet(self->ss, _S"settings_title"),
                           .size   = { SETTINGSWIN_WIDTH + LIST_WIDTH, SETTINGSWIN_HEIGHT },
                           .sizing = CXUI_SIZE_Fixed,
                           .theme  = CXUI_Theme_Light });
    cxuiOnClose(self->win, onClose, stvar(ptr, self));

    CxUiBox* outer = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 10, 12, 10, 13 }, .gap = 18 });
    cxuiWidgetSetExpand(outer, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->win, outer);

    CxUiBox* body = cxuiBoxCreate(&(CxUiBoxDesc){ .gap = 3 });
    cxuiWidgetSetExpand(body, CXUI_EXPAND_Both);
    cxuiContainerAppend(outer, body);

    CxUiGridColumn column = { .flags = CXUI_COL_Stretch };
    self->pagelist        = cxuiGridCreate(&(CxUiGridDesc){ .columns   = &column,
                                                            .ncolumns  = 1,
                                                            .flags     = CXUI_GRID_NoHeader,
                                                            .rowHeight = cxuiLen(24) });
    cxuiWidgetSetNaturalSize(self->pagelist, cxuiLen(LIST_WIDTH), cxuiLen(100));
    cxuiWidgetSetExpand(self->pagelist, CXUI_EXPAND_V);
    cxuiGridSetSource(self->pagelist, ObjInst(self));
    cxuiOnChange(self->pagelist, onListChange, stvar(ptr, self));
    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .border = 1 });
    cxuiContainerAppend(frame, self->pagelist);
    cxuiContainerAppend(body, frame);
    objRelease(&frame);

    frame = cxuiPanelCreate(&(CxUiPanelDesc){ .orient = CXUI_ORIENT_V, .border = 1 });
    cxuiWidgetSetExpand(frame, CXUI_EXPAND_Both);
    cxuiContainerAppend(body, frame);

    self->pagezbox = cxuiZBoxCreate(NULL);
    cxuiWidgetSetExpand(self->pagezbox, CXUI_EXPAND_Both);
    cxuiContainerAppend(frame, self->pagezbox);
    foreach (sarray, idx, SettingsPage*, page, self->pages) {
        settingspageMake(page);
        cxuiContainerAppend(self->pagezbox, page->h);
    }

    CxUiBox* buttons = pageRow(outer, 0);
    pageFill(buttons);
    pageWinButton(buttons, langGet(self->ss, _S"settings_close"), onCloseButton, self);

    objRelease(&outer);
    objRelease(&body);
    objRelease(&frame);
    return true;
}

void SettingsWin_show(_In_ SettingsWin* self)
{
    settingswinMake(self);
    settingswinUpdateAll(self);
    settingswinShowPage(self, 0);
    backupMeasure(self->ui->ss->backup);
    backupLook(self->ui->ss->backup);
    cxuiWindowShowModal(self->win, self->ui->mainw->win, NULL);
}

bool SettingsWin_updatePage(_In_ SettingsWin* self, _In_opt_ strref name)
{
    if (!self->win)
        return false;

    foreach (sarray, idx, SettingsPage*, page, self->pages) {
        if (strEq(name, page->name))
            return settingspageUpdate(page);
    }

    return false;
}

void SettingsWin_updateAll(_In_ SettingsWin* self)
{
    if (!self->win)
        return;

    settingswinUpdateList(self);
    foreach (sarray, idx, SettingsPage*, page, self->pages) {
        settingspageUpdate(page);
    }
}

void SettingsWin_finish(_In_ SettingsWin* self)
{
    if (!self->win)
        return;

    cxuiGridSetSource(self->pagelist, (ObjInst*)NULL);
    cxuiDestroy(self->win);
    objRelease(&self->win);
}

static void selectListed(SettingsWin* self)
{
    int32 row = saFind(self->listed, int32, self->curpage);
    if (row >= 0)
        cxuiGridSetSelected(self->pagelist, row, 1, true);
    else
        cxuiGridClearSelection(self->pagelist);
}

void SettingsWin_showPage(_In_ SettingsWin* self, int num)
{
    if (num < 0 || num >= saSize(self->pages))
        return;

    self->curpage = num;
    settingspageShow(self->pages.a[num]);
    cxuiZBoxSetActive(self->pagezbox, num);
    selectListed(self);
}

void SettingsWin_updateList(_In_ SettingsWin* self)
{
    if (!self->win)
        return;

    saClear(&self->listed);
    foreach (sarray, idx, SettingsPage*, page, self->pages) {
        // a page linked to a feature is only there while it's enabled
        SubspaceFeature* feat = objAcquireFromWeak(SubspaceFeature, page->owner);
        if (!feat || featureIsEnabled(feat))
            saPush(&self->listed, int32, idx);
        objRelease(&feat);
    }

    cxuiGridReset(self->pagelist);
    selectListed(self);
}

void SettingsWin_destroy(_In_ SettingsWin* self)
{
    SettingsWin_finish(self);
    // Autogen begins -----
    objRelease(&self->win);
    objRelease(&self->pagelist);
    objRelease(&self->pagezbox);
    saDestroy(&self->pages);
    saDestroy(&self->listed);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/win/settingswin.auto.inc"
// clang-format on
// Autogen ends -------
