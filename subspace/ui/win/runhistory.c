// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/runhistory.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "db/database.h"
#include "feature/featureregistry.h"
#include "gamemgr/gameinst.h"
#include "run/rundb.h"
#include "run/runinfo.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/win/exportdialog.h"
#include "ui/win/mainwin.h"
#include "ui/win/seeddialog.h"

#define PAGESIZE 100

static const CxUiColor activecolor = CXUI_HEX(0xf0f0b4);

typedef struct ColumnInfo {
    strref title;
    strref order;      // what the column is sorted by in the database; NULL if it can't be sorted
    int32 width;       // fits the text if 0
} ColumnInfo;

static const ColumnInfo columns[RHC_Count] = {
    [RHC_Start]      = { _S"runhistory_col_start", _S"start", 0 },
    [RHC_Result]     = { _S"runhistory_col_result", _S"result", 0 },
    [RHC_ShipType]   = { _S"runhistory_col_shiptype", _S"shiptype", 0 },
    [RHC_ShipName]   = { _S"runhistory_col_shipname", _S"shipname", 180 },
    [RHC_Seed]       = { _S"runhistory_col_seed", _S"seed", 0 },
    [RHC_Sector]     = { _S"runhistory_col_sector", _S"sectorpoint", 0 },
    [RHC_Difficulty] = { _S"runhistory_col_difficulty", _S"difficulty", 0 },
    [RHC_Category]   = { _S"runhistory_col_category", NULL, 100 },
    [RHC_Notes]      = { _S"runhistory_col_notes", NULL, 100 },
};

_objfactory_guaranteed RunHistoryWin* RunHistoryWin_create(SubspaceUI* ui)
{
    RunHistoryWin* self;
    self = objInstCreate(RunHistoryWin);

    self->ss = ui->ss;
    self->ui = ui;

    self->sort     = RHC_Start;
    self->sortdesc = true;
    self->page     = 1;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool RunHistoryWin_init(_In_ RunHistoryWin* self)
{
    // Autogen begins -----
    saInit(&self->runids, int64, 1);
    saInit(&self->results, int32, 1);
    saInit(&self->seeds, int32, 1);
    saInit(&self->stable, bool, 1);
    return true;
    // Autogen ends -------
}

// Gets the run the game is in, or -1
static int64 activeRunId(RunHistoryWin* self)
{
    GameInst* inst = subspaceGame(self->ss);
    RunInfo* irun  = inst ? ginstRun(inst) : NULL;
    int64 ret      = irun ? irun->runid : -1;
    objRelease(&irun);
    objRelease(&inst);
    return ret;
}

static void loadSelected(RunHistoryWin* self)
{
    int64 runid = runhistorywinSelectedRunId(self);
    if (runid <= 0)
        return;

    GameInst* inst = subspaceGame(self->ss);
    RunInfo* run   = inst ? ginstRun(inst) : NULL;
    objRelease(&inst);

    // if this is the active run, just show it, otherwise load it from the database
    bool ok = run && run->runid == runid;
    if (!ok) {
        objRelease(&run);
        run = runinfoCreate(self->ss);
        ok  = runinfoLoadHistoric(run, runid);
    }

    if (ok) {
        subspaceSetRun(self->ss, run);
        runinfoReplayLog(run, 0, 0);
        cxuiWindowClose(self->win);
    }
    objRelease(&run);
}

static CxUiResult onLoad(stvlist* cvars, CxUiActivateEvent* ev)
{
    loadSelected(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static CxUiResult onUseSeed(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    int64 row           = cxuiGridSelected(self->grid);

    if (row >= 0 && row < saSize(self->seeds))
        changeSeedTo(self->ss, self->win, self->seeds.a[row], self->stable.a[row]);
    return CXUI_Handled;
}

static bool exportDone(stvlist* cvars, stvlist* args)
{
    RunHistoryWin* self = stvlAtObj(cvars, 0, RunHistoryWin);
    int32 count         = 0;
    string path         = 0;   // belongs to the closure
    string name = 0, text = 0;
    stvlNext(cvars, int32, &count);
    stvlNext(cvars, string, &path);

    // the window may have been closed since
    if (count >= 0 && self->win) {
        pathFilename(&name, path);
        strFormat(&text,
                  langGet(self->ss, _S"export_done"),
                  stvar(int32, count),
                  stvar(strref, name));
        cxuiLabelSetText(self->status, text);
    } else if (count < 0) {
        pathToPlatform(&name, path);
        strFormat(&text, langGet(self->ss, _S"export_failed"), stvar(strref, name));
        cxuiMessageBox(&(CxUiMessageBoxDesc){ .parent = self->win,
                                              .title  = langGet(self->ss, _S"export_title"),
                                              .text   = text,
                                              .kind   = CXUI_MB_Error });
    }
    strDestroy(&name);
    strDestroy(&text);
    return true;
}

static bool exportTask(stvlist* cvars, stvlist* args)
{
    RunHistoryWin* self = stvlAtObj(cvars, 0, RunHistoryWin);
    LogExportDesc desc  = { 0 };
    string path         = 0;   // belongs to the closure
    stvlNext(cvars, int64, &desc.runid);
    stvlNext(cvars, string, &path);
    stvlNext(cvars, bool, &desc.csv);
    stvlNext(cvars, bool, &desc.runlog);
    stvlNext(cvars, bool, &desc.combat);

    int32 count = logExport(self->ss, &desc, path);
    cxuiPost(closureCreate(exportDone,
                           stvar(object, self),
                           stvar(int32, count),
                           stvar(string, path)));
    return count >= 0;
}

static CxUiResult onExport(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    LogExportDesc desc  = { .runid = runhistorywinSelectedRunId(self) };
    string path         = 0;

    if (desc.runid > 0 && exportDialog(self->ss, self->win, &desc, &path)) {
        tqCall(self->ss->workq,
               closureCreate(exportTask,
                             stvar(object, self),
                             stvar(int64, desc.runid),
                             stvar(string, path),
                             stvar(bool, desc.csv),
                             stvar(bool, desc.runlog),
                             stvar(bool, desc.combat)));
    }
    strDestroy(&path);
    return CXUI_Handled;
}

static CxUiResult onCloseButton(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    cxuiWindowClose(self->win);
    return CXUI_Handled;
}

static bool confirm(RunHistoryWin* self, strref text, uint32 kind)
{
    return cxuiMessageBox(
               &(CxUiMessageBoxDesc){ .parent        = self->win,
                                      .title         = langGet(self->ss, _S"runhistory_title"),
                                      .text          = langGet(self->ss, text),
                                      .kind          = kind,
                                      .buttons       = CXUI_MB_YesNo,
                                      .defaultButton = 2 }) == 1;
}

static CxUiResult onAbandon(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    int64 runid         = runhistorywinSelectedRunId(self);

    if (runid > 0 && confirm(self, _S"runhistory_abandon_confirm", CXUI_MB_Question)) {
        rundbSetAbandoned(self->ss, runid);
        runhistorywinQuery(self);
    }
    return CXUI_Handled;
}

static CxUiResult onDelete(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    int64 runid         = runhistorywinSelectedRunId(self);

    if (runid > 0 && confirm(self, _S"runhistory_delete_confirm", CXUI_MB_Warning)) {
        rundbDelete(self->ss, runid);
        runhistorywinQuery(self);
    }
    return CXUI_Handled;
}

static CxUiResult onSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    runhistorywinUpdateButtons(self);
    return CXUI_Handled;
}

static CxUiResult onSort(stvlist* cvars, CxUiSortEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);

    if (ev->column != (int32)self->sort)
        self->page = 1;
    self->sort     = (RunHistoryColumn)ev->column;
    self->sortdesc = ev->descending;
    runhistorywinQuery(self);
    return CXUI_Handled;
}

static void search(RunHistoryWin* self)
{
    cxuiTimerStop(self->searchtimer);
    self->page = 1;
    runhistorywinQuery(self);
}

static CxUiResult onSearchText(stvlist* cvars, CxUiChangeEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);

    // wait for a second after the last input
    cxuiTimerStop(self->searchtimer);
    cxuiTimerStart(self->searchtimer);
    return CXUI_Handled;
}

static CxUiResult onSearchKey(stvlist* cvars, CxUiKeyEvent* ev)
{
    if (!ev->down || (ev->key != CXUI_KEY_Enter && ev->key != CXUI_KEY_PadEnter))
        return CXUI_Default;

    search(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static CxUiResult onSearchTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    search(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static CxUiResult onPageUp(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    self->page          = clamplow(self->page - 1, 1);
    runhistorywinQuery(self);
    return CXUI_Handled;
}

static CxUiResult onPageDown(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    self->page          = clamphigh(self->page + 1, self->npages);
    runhistorywinQuery(self);
    return CXUI_Handled;
}

static void makeGrid(RunHistoryWin* self)
{
    CxUiGridColumn cols[RHC_Count] = { 0 };
    for (int32 i = 0; i < RHC_Count; i++) {
        cols[i].title = langGet(self->ss, columns[i].title);
        cols[i].width = cxuiLen(columns[i].width);
        if (columns[i].order)
            cols[i].flags |= CXUI_COL_Sortable;
        if (i == RHC_ShipName || i == RHC_Notes)
            cols[i].flags |= CXUI_COL_Stretch;
    }

    self->store = cxuiListStoreCreate(RHC_Count);
    self->grid  = cxuiGridCreate(&(CxUiGridDesc){ .columns   = cols,
                                                 .ncolumns  = RHC_Count,
                                                 .rowHeight = cxuiLen(23) });
    cxuiGridSetSource(self->grid, ObjInst(self->store));
    cxuiWidgetSetExpand(self->grid, CXUI_EXPAND_Both);
    cxuiOnChange(self->grid, onSelect, stvar(ptr, self));
    cxuiOnActivate(self->grid, onLoad, stvar(ptr, self));
    cxuiOnSort(self->grid, onSort, stvar(ptr, self));
}

bool RunHistoryWin_make(_In_ RunHistoryWin* self)
{
    Subspace* ss = self->ss;

    self->searchtimer = cxuiTimerCreate(timeS(1), CXUI_Timer_OneShot, onSearchTimer, stvar(ptr, self));

    self->win = cxuiWindowCreate(
        &(CxUiWindowDesc){ .title  = langGet(ss, _S"runhistory_title"),
                           .size   = { RUNHISTORYWIN_WIDTH, RUNHISTORYWIN_HEIGHT },
                           .sizing = CXUI_SIZE_Fixed,
                           .theme  = CXUI_Theme_Light });

    CxUiBox* box = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 10, 12, 10, 12 }, .gap = 11 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->win, box);

    CxUiBox* row = pageRow(box, 5);
    pageLabel(row, langGet(ss, _S"runhistory_search"));
    self->search = pageTextField(row, 0, onSearchText, self);
    cxuiOnKey(self->search, onSearchKey, stvar(ptr, self));
    pageSpace(row, 25, 1);
    pageLabel(row, langGet(ss, _S"runhistory_category"));
    CxUiDropdown* category = cxuiDropdownCreate(
        &(CxUiDropdownDesc){ .items = (strref[]){ langGet(ss, _S"runhistory_category_all"), NULL } });
    cxuiWidgetSetEnabled(category, false);
    cxuiContainerAppend(row, category);

    makeGrid(self);
    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .border = 1 });
    cxuiContainerAppend(frame, self->grid);
    cxuiContainerAppend(box, frame);
    objRelease(&frame);

    row          = pageRow(box, 5);
    self->status = pageLabel(row, _S"");
    pageFill(row);
    self->pgup   = pageButton(row, _S"<", onPageUp, self);
    self->pages  = pageLabel(row, _S"0 / 0");
    self->pgdown = pageButton(row, _S">", onPageDown, self);
    cxuiWidgetSetNaturalSize(self->pgup, cxuiLen(24), cxuiLen(25));
    cxuiWidgetSetNaturalSize(self->pgdown, cxuiLen(24), cxuiLen(25));

    row = pageRow(box, 5);
    pageWinButton(row, langGet(ss, _S"runhistory_close"), onCloseButton, self);
    self->loadbtn       = pageWinButton(row, langGet(ss, _S"runhistory_load"), onLoad, self);
    CxUiButton* editbtn = pageWinButton(row, langGet(ss, _S"runhistory_edit"), NULL, self);
    cxuiWidgetSetEnabled(editbtn, false);
    self->seedbtn = pageWinButton(row, langGet(ss, _S"runhistory_useseed"), onUseSeed, self);
    self->exportbtn = pageWinButton(row, langGet(ss, _S"runhistory_export"), onExport, self);
    pageFill(row);
    self->deletebtn  = pageWinButton(row, langGet(ss, _S"runhistory_delete"), onDelete, self);
    self->abandonbtn = pageWinButton(row, langGet(ss, _S"runhistory_abandon"), onAbandon, self);

    objRelease(&category);
    objRelease(&box);
    return true;
}

void RunHistoryWin_show(_In_ RunHistoryWin* self)
{
    if (!self->win)
        runhistorywinMake(self);

    runhistorywinQuery(self);
    cxuiWindowShowModal(self->win, self->ui->mainw->win, NULL);
}

void RunHistoryWin_finish(_In_ RunHistoryWin* self)
{
    if (!self->win)
        return;

    cxuiTimerStop(self->searchtimer);
    cxuiDestroy(self->win);
    objRelease(&self->win);
}

static DbStmt* runQuery(RunHistoryWin* self, int limit, int offset, bool countonly)
{
    Database* db      = self->ss->db;
    string sql        = 0;
    string searchlike = 0;

    if (!strEmpty(cxuiTextFieldText(self->search)))
        strNConcat(&searchlike, _S"%", cxuiTextFieldText(self->search), _S"%");

    if (countonly)
        strDup(&sql, _S"SELECT COUNT(runid) FROM runs");
    else
        strDup(
            &sql,
            _S"SELECT runid, start, result, shiptype, shipname, sectorpoint, difficulty, seed, stableid "
              "FROM runs");

    if (!strEmpty(searchlike)) {
        strAppend(&sql,
                  _S" WHERE shiptype LIKE ? OR shipname LIKE ? "
                    "OR (CASE WHEN stableid THEN 'S-' ELSE '' END || seed) LIKE ?");
    }

    if (!countonly) {
        strAppend(&sql, _S" ORDER BY ");
        strAppend(&sql, columns[self->sort].order);
        if (self->sortdesc)
            strAppend(&sql, _S" DESC");
    }

    if (limit > 0)
        strAppend(&sql, _S" LIMIT ?");

    if (offset > 0)
        strAppend(&sql, _S" OFFSET ?");

    DbStmt* ret = dbstmtCreate(db, sql);
    if (!ret)
        goto out;

    int bc = 1;
    if (!strEmpty(searchlike)) {
        for (int i = 0; i < 3; i++) dbstmtBind(ret, bc++, stvar(strref, searchlike));
    }

    if (limit > 0)
        dbstmtBind(ret, bc++, stvar(int32, limit));

    if (offset > 0)
        dbstmtBind(ret, bc++, stvar(int32, offset));

out:
    strDestroy(&sql);
    strDestroy(&searchlike);
    return ret;
}

static void formatStart(RunHistoryWin* self, string* out, int64 start)
{
    TimeParts p;
    string day = 0;

    timeDecompose(&p, toLocalTime(start));
    strFormat(&day, _S"weekday_short${int}", stvar(int32, p.wday));
    strFormat(out,
              _S"${string} ${int}-${0int(2)}-${0int(2)} ${0int(2)}:${0int(2)}:${0int(2)}",
              stvar(strref, langGet(self->ss, day)),
              stvar(int32, p.year),
              stvar(int32, p.month),
              stvar(int32, p.day),
              stvar(int32, p.hour),
              stvar(int32, p.minute),
              stvar(int32, p.second));
    strDestroy(&day);
}

static strref resultName(RunHistoryWin* self, int32 result)
{
    switch (result) {
    case RUN_Victory:
        return langGet(self->ss, _S"runhistory_victory");
    case RUN_Defeat:
        return langGet(self->ss, _S"runhistory_defeat");
    case RUN_Abandoned:
        return langGet(self->ss, _S"runhistory_abandoned");
    }
    return NULL;
}

static strref difficultyName(RunHistoryWin* self, int32 difficulty)
{
    switch (difficulty) {
    case 0:
        return langGet(self->ss, _S"difficulty_easy");
    case 1:
        return langGet(self->ss, _S"difficulty_normal");
    case 2:
        return langGet(self->ss, _S"difficulty_hard");
    }
    return langGet(self->ss, _S"difficulty_unknown");
}

// Adds a row from the database to the grid
static void addRow(RunHistoryWin* self, sa_stvar cols, int64 activeid)
{
    string start = 0, shiptype = 0, shipkey = 0, shipname = 0, seedtext = 0, sector = 0;
    int64 runid = 0, starttime = 0, sectorpoint = 0, stableid = 0;
    int32 result = 0, difficulty = 0, seed = 0;

    stConvert(int64, &runid, stvar, cols.a[0]);
    stConvert(int64, &starttime, stvar, cols.a[1]);
    stConvert(int32, &result, stvar, cols.a[2]);
    stConvert(string, &shiptype, stvar, cols.a[3]);
    stConvert(string, &shipname, stvar, cols.a[4]);
    stConvert(int64, &sectorpoint, stvar, cols.a[5]);
    stConvert(int32, &difficulty, stvar, cols.a[6]);
    stConvert(int32, &seed, stvar, cols.a[7]);
    stConvert(int64, &stableid, stvar, cols.a[8]);

    formatStart(self, &start, starttime);
    strConcat(&shipkey, _S"ship_shortname_", shiptype);
    seedFormat(&seedtext, seed, stableid != 0);
    spointFormat(&sector, sectorpoint);

    int64 row = cxuiListStoreAppend(self->store,
                                    start,
                                    resultName(self, result),
                                    langGetD(self->ss, shipkey, shiptype),
                                    shipname,
                                    seedtext,
                                    sector,
                                    difficultyName(self, difficulty));
    if (runid == activeid)
        cxuiListStoreSetColors(self->store, row, (CxUiColor){ 0 }, activecolor);

    saPush(&self->runids, int64, runid);
    saPush(&self->results, int32, result);
    saPush(&self->seeds, int32, seed);
    saPush(&self->stable, bool, stableid != 0);

    strDestroy(&start);
    strDestroy(&shiptype);
    strDestroy(&shipkey);
    strDestroy(&shipname);
    strDestroy(&seedtext);
    strDestroy(&sector);
}

static void fitColumns(RunHistoryWin* self)
{
    CxUiFont* font = cxuiWidgetFont(self->grid);
    float32 scale  = cxuiFontScale(font);

    for (int32 i = 0; i < RHC_Count; i++) {
        if (columns[i].width)
            continue;

        int32 w = cxuiFontAdvance(font, langGet(self->ss, columns[i].title));
        for (int64 row = 0; row < saSize(self->runids); row++) {
            w = max(w, cxuiFontAdvance(font, cxuiListStoreText(self->store, row, i)));
        }
        // with room for the arrow in the title
        cxuiGridSetColumnWidth(self->grid, i, cxuiLen((int32)(w / scale) + 26));
    }
}

void RunHistoryWin_query(_In_ RunHistoryWin* self)
{
    DbStmt* stmt = runQuery(self, PAGESIZE, (self->page - 1) * PAGESIZE, false);
    if (!stmt)
        return;

    int64 activeid = activeRunId(self);

    saClear(&self->runids);
    saClear(&self->results);
    saClear(&self->seeds);
    saClear(&self->stable);
    cxuiListStoreClear(self->store);
    while (dbstmtExec(stmt) && saSize(stmt->row) == 9) {
        addRow(self, stmt->row, activeid);
    }
    objRelease(&stmt);

    cxuiGridSetSort(self->grid, self->sort, self->sortdesc);
    fitColumns(self);
    cxuiGridClearSelection(self->grid);
    cxuiGridSetTop(self->grid, 0);
    runhistorywinUpdateButtons(self);

    int32 total     = 0;
    DbStmt* countst = runQuery(self, 0, 0, true);
    if (countst && dbstmtExec(countst) && saSize(countst->row) == 1)
        stConvert(int32, &total, stvar, countst->row.a[0]);
    objRelease(&countst);

    string temp = 0;
    strFormat(&temp,
              langGet(self->ss, _S"runhistory_status"),
              stvar(int32, saSize(self->runids)),
              stvar(int32, total));
    cxuiLabelSetText(self->status, temp);

    self->npages = (total + PAGESIZE - 1) / PAGESIZE;
    strFormat(&temp, _S"${int} / ${int}", stvar(int32, self->page), stvar(int32, self->npages));
    cxuiLabelSetText(self->pages, temp);
    strDestroy(&temp);

    cxuiWidgetSetEnabled(self->pgup, self->page > 1);
    cxuiWidgetSetEnabled(self->pgdown, self->page < self->npages);
}

void RunHistoryWin_updateButtons(_In_ RunHistoryWin* self)
{
    int64 row    = cxuiGridSelected(self->grid);
    bool valid   = row >= 0 && row < saSize(self->runids);
    bool active  = valid && self->runids.a[row] == activeRunId(self);
    bool ongoing = valid && self->results.a[row] == RUN_Active;

    cxuiWidgetSetEnabled(self->loadbtn, valid);
    cxuiWidgetSetEnabled(self->seedbtn, valid && fregIsEnabled(self->ss->freg, _S"SeededRuns"));
    cxuiWidgetSetEnabled(self->exportbtn, valid);
    cxuiWidgetSetEnabled(self->abandonbtn, ongoing && !active);
    cxuiWidgetSetEnabled(self->deletebtn, valid && !active);
}

int64 RunHistoryWin_selectedRunId(_In_ RunHistoryWin* self)
{
    int64 row = cxuiGridSelected(self->grid);
    return row >= 0 && row < saSize(self->runids) ? self->runids.a[row] : 0;
}

void RunHistoryWin_destroy(_In_ RunHistoryWin* self)
{
    RunHistoryWin_finish(self);
    // Autogen begins -----
    objRelease(&self->win);
    objRelease(&self->grid);
    objRelease(&self->store);
    objRelease(&self->searchtimer);
    saDestroy(&self->runids);
    saDestroy(&self->results);
    saDestroy(&self->seeds);
    saDestroy(&self->stable);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/win/runhistory.auto.inc"
// clang-format on
// Autogen ends -------
