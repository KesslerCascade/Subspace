#include "syncwin.h"
#include <cx/format.h>
#include <cxui.h>
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/util/runtext.h"
#include "ui/win/mainwin.h"

// The inside of the window, in device-independent pixels
#define WIDTH  890
#define HEIGHT 250

enum Columns {
    COL_Computer,
    COL_Time,
    COL_Ship,
    COL_Name,
    COL_Sector,
    COL_Beacon,
    COL_Unlocked,
    COL_Achievements,
    COL_Count
};

static const struct {
    strref title;
    int32 width;
} columns[COL_Count] = {
    [COL_Computer]     = { _S"sync_col_computer", 130 },
    [COL_Time]         = { _S"sync_col_time", 140 },
    [COL_Ship]         = { _S"runhistory_col_shiptype", 95 },
    [COL_Name]         = { _S"runhistory_col_shipname", 120 },
    [COL_Sector]       = { _S"runhistory_col_sector", 55 },
    [COL_Beacon]       = { _S"restore_col_beacon", 80 },
    [COL_Unlocked]     = { _S"restore_col_unlocked", 125 },
    [COL_Achievements] = { _S"restore_col_achievements", 115 },
};

typedef struct Chooser {
    CxUiWindow* win;
    CxUiGrid* grid;
    CxUiButton* ok;
    int32 choice;
} Chooser;

static void addState(Subspace* ss, CxUiListStore* store, BackupState* state, bool current)
{
    string time = 0, sector = 0, beacon = 0, unlocked = 0, achievements = 0;
    runTextTime(&time, ss, state->hasrun && state->saved > 0 ? state->saved : state->time);
    if (state->hasrun) {
        strFromInt32(&sector, state->sector, 10);
        strFromInt32(&beacon, state->beacons, 10);
    }
    if (state->unlocked >= 0)
        strFromInt32(&unlocked, state->unlocked, 10);
    if (state->achievements >= 0)
        strFromInt32(&achievements, state->achievements, 10);
    cxuiListStoreAppend(store,
                        current ? langGet(ss, _S"sync_this") : (strref)state->computer,
                        time,
                        state->hasrun ? runTextShipOf(ss, state->shiptype) : langGet(ss, _S"sync_norun"),
                        state->shipname,
                        sector,
                        beacon,
                        unlocked,
                        achievements);
    strDestroy(&time);
    strDestroy(&sector);
    strDestroy(&beacon);
    strDestroy(&unlocked);
    strDestroy(&achievements);
}

static CxUiResult onSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    Chooser* self = stvlNextPtr(cvars);
    cxuiWidgetSetEnabled(self->ok, cxuiGridSelected(self->grid) >= 0);
    return CXUI_Handled;
}

static CxUiResult onOk(stvlist* cvars, CxUiActivateEvent* ev)
{
    Chooser* self = stvlNextPtr(cvars);
    int64 row     = cxuiGridSelected(self->grid);
    if (row >= 0) {
        self->choice = (int32)row;
        cxuiWindowClose(self->win);
    }
    return CXUI_Handled;
}

static CxUiResult onCancel(stvlist* cvars, CxUiActivateEvent* ev)
{
    Chooser* self = stvlNextPtr(cvars);
    cxuiWindowClose(self->win);
    return CXUI_Handled;
}

int32 chooseState(Subspace* ss, SyncLook* look)
{
    Chooser self = { .choice = -1 };
    self.win     = cxuiWindowCreate(&(CxUiWindowDesc){ .title  = langGet(ss, _S"sync_choose_title"),
                                                       .size   = { WIDTH, HEIGHT },
                                                       .sizing = CXUI_SIZE_Fixed,
                                                       .theme  = CXUI_Theme_Light });
    CxUiBox* box = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 10, 12, 10, 12 }, .gap = 11 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(self.win, box);
    pageText(box, langGet(ss, _S"sync_choose"), 0);

    CxUiListStore* store = cxuiListStoreCreate(COL_Count);
    foreach (sarray, idx, BackupState*, state, look->states) {
        addState(ss, store, state, idx == look->current);
    }
    CxUiGridColumn cols[COL_Count] = { 0 };
    for (int32 i = 0; i < COL_Count; i++) {
        cols[i].title = langGet(ss, columns[i].title);
        cols[i].width = cxuiLen(columns[i].width);
        if (i == COL_Name || i == COL_Computer)
            cols[i].flags = CXUI_COL_Stretch;
    }
    self.grid = cxuiGridCreate(&(CxUiGridDesc){
        .columns = cols, .ncolumns = COL_Count, .select = CXUI_SELECT_Single, .rowHeight = cxuiLen(23) });
    cxuiGridSetSource(self.grid, ObjInst(store));
    cxuiWidgetSetExpand(self.grid, CXUI_EXPAND_Both);
    cxuiOnChange(self.grid, onSelect, stvar(ptr, &self));
    cxuiOnActivate(self.grid, onOk, stvar(ptr, &self));
    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .border = 1 });
    cxuiWidgetSetExpand(frame, CXUI_EXPAND_Both);
    cxuiContainerAppend(frame, self.grid);
    cxuiContainerAppend(box, frame);

    CxUiBox* row = pageRow(box, 8);
    pageText(row, langGet(ss, _S"sync_choose_kept"), 0);
    self.ok = pageWinButton(row, langGet(ss, _S"sync_choose_ok"), onOk, &self);
    pageWinButton(row, langGet(ss, _S"cancel"), onCancel, &self);
    cxuiWidgetSetEnabled(self.ok, false);

    cxuiWindowPopup(self.win, ss->ui->mainw->win);

    cxuiDestroy(self.win);
    objRelease(&self.win);
    objRelease(&self.grid);
    objRelease(&store);
    objRelease(&frame);
    objRelease(&box);
    return self.choice;
}
