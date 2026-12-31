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
#include "backup/backup.h"
#include "db/database.h"
#include "feature/featureregistry.h"
#include "gamemgr/gameinst.h"
#include "run/categories.h"
#include "run/rundb.h"
#include "run/runedit.h"
#include "run/runinfo.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/util/msgbox.h"
#include "ui/util/runtext.h"
#include "ui/win/editrun.h"
#include "ui/win/exportdialog.h"
#include "ui/win/mainwin.h"
#include "ui/win/seeddialog.h"

#define PAGESIZE 100

static const CxUiColor activecolor = CXUI_HEX(0xffe08c);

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
    saInit(&self->categories, string, 1);
    saInit(&self->runids, int64, 1);
    saInit(&self->results, int32, 1);
    saInit(&self->seeds, int32, 1);
    saInit(&self->stable, bool, 1);
    return true;
    // Autogen ends -------
}

// Gets the row that is selected, or -1 unless it is exactly one
static int64 selectedRow(RunHistoryWin* self)
{
    int64 row = cxuiGridSelectedCount(self->grid) == 1 ? cxuiGridSelected(self->grid) : -1;
    return row < saSize(self->runids) ? row : -1;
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
    int64 row           = selectedRow(self);

    if (row >= 0)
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
        msgBox(self->ss, &(CxUiMessageBoxDesc){ .parent = self->win,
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
    return msgBox(self->ss, &(CxUiMessageBoxDesc){ .parent        = self->win,
                                                   .title         = langGet(self->ss, _S"runhistory_title"),
                                                   .text          = text,
                                                   .kind          = kind,
                                                   .buttons       = CXUI_MB_YesNo,
                                                   .defaultButton = 2 }) == 1;
}

static CxUiResult onAbandon(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    int64 runid         = runhistorywinSelectedRunId(self);

    if (runid > 0 &&
        confirm(self, langGet(self->ss, _S"runhistory_abandon_confirm"), CXUI_MB_Question)) {
        rundbSetAbandoned(self->ss, runid);
        runhistorywinRefresh(self);
    }
    return CXUI_Handled;
}

static CxUiResult onDelete(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    Subspace* ss        = self->ss;
    bool kept           = backupEnabled(ss->backup);
    string text         = 0;
    sa_int64 runids;
    runhistorywinGetSelected(self, &runids);

    if (saSize(runids) > 1)
        strFormat(&text,
                  langGet(ss, kept ? _S"runhistory_delete_many_kept" : _S"runhistory_delete_many_confirm"),
                  stvar(int32, saSize(runids)));
    else
        strDup(&text, langGet(ss, kept ? _S"runhistory_delete_kept" : _S"runhistory_delete_confirm"));

    if (saSize(runids) > 0 && confirm(self, text, CXUI_MB_Warning)) {
        foreach (sarray, idx, int64, runid, runids) {
            // one may be played by now
            if (runid != runeditActive(ss))
                rundbDelete(ss, runid);
        }
        runhistorywinRefresh(self);
    }
    saDestroy(&runids);
    strDestroy(&text);
    return CXUI_Handled;
}

static CxUiResult onEdit(stvlist* cvars, CxUiActivateEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    sa_int64 runids;
    runhistorywinGetSelected(self, &runids);
    if (editRunDialog(self->ss, self->win, runids))
        runhistorywinRefresh(self);
    saDestroy(&runids);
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

// Gets the categories again, and goes back to all runs if the one that was chosen is gone
static void fillCategories(RunHistoryWin* self)
{
    saDestroy(&self->categories);
    categoriesList(&self->categories, self->ss);

    cxuiDropdownClear(self->category);
    cxuiDropdownAppend(self->category, langGet(self->ss, _S"runhistory_category_all"));
    cxuiDropdownAppend(self->category, langGet(self->ss, _S"category_none"));
    int32 chosen = self->filter == RHF_None ? 1 : 0;
    foreach (sarray, idx, string, name, self->categories) {
        cxuiDropdownAppend(self->category, name);
        if (self->filter == RHF_Category && strEqi(name, self->filtername))
            chosen = idx + RHF_Category;
    }
    if (chosen == 0)
        self->filter = RHF_All;
    cxuiDropdownSetValue(self->category, chosen);
}

static CxUiResult onCategory(stvlist* cvars, CxUiChangeEvent* ev)
{
    RunHistoryWin* self = stvlNextPtr(cvars);
    int32 chosen        = cxuiDropdownValue(self->category);
    self->filter        = (RunHistoryFilter)clamp(chosen, RHF_All, RHF_Category);
    if (chosen >= RHF_Category && chosen - RHF_Category < saSize(self->categories))
        strDup(&self->filtername, self->categories.a[chosen - RHF_Category]);
    search(self);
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
                                                 .rowHeight = cxuiLen(23),
                                                 .select    = CXUI_SELECT_Multi });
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
    CxUiDropdown* category = cxuiDropdownCreate(&(CxUiDropdownDesc){ .columns = 20 });
    cxuiOnChange(category, onCategory, stvar(ptr, self));
    cxuiContainerAppend(row, category);
    self->category = category;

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
    self->loadbtn = pageWinButton(row, langGet(ss, _S"runhistory_load"), onLoad, self);
    self->editbtn = pageWinButton(row, langGet(ss, _S"runhistory_edit"), onEdit, self);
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

    fillCategories(self);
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
            _S"SELECT runid, start, result, shiptype, shipname, sectorpoint, difficulty, seed, stableid, "
              "category, substr(notes, 1, 200) FROM runs");

    strAppend(&sql, _S" WHERE true");
    if (!strEmpty(searchlike)) {
        strAppend(&sql,
                  _S" AND (shiptype LIKE ? OR shipname LIKE ? "
                    "OR (CASE WHEN stableid THEN 'S-' ELSE '' END || seed) LIKE ?)");
    }
    if (self->filter != RHF_All)
        strAppend(&sql, _S" AND category = ? COLLATE NOCASE");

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
    if (self->filter != RHF_All)
        dbstmtBind(ret,
                   bc++,
                   stvar(strref, self->filter == RHF_Category ? (strref)self->filtername : _S""));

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
    string category = 0, notes = 0;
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
    stConvert(string, &category, stvar, cols.a[9]);
    stConvert(string, &notes, stvar, cols.a[10]);

    formatStart(self, &start, starttime);
    strConcat(&shipkey, _S"ship_shortname_", shiptype);
    seedFormat(&seedtext, seed, stableid != 0);
    spointFormat(&sector, sectorpoint);
    int32 line = strFindAny(notes, 0, _S"\r\n");
    if (line >= 0)
        strSubStr(&notes, notes, 0, line);

    int64 row = cxuiListStoreAppend(self->store,
                                    start,
                                    runTextResultInList(self->ss, result),
                                    langGetD(self->ss, shipkey, shiptype),
                                    shipname,
                                    seedtext,
                                    sector,
                                    difficultyName(self, difficulty),
                                    category,
                                    notes);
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
    strDestroy(&category);
    strDestroy(&notes);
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

    int64 activeid = runeditActive(self->ss);

    saClear(&self->runids);
    saClear(&self->results);
    saClear(&self->seeds);
    saClear(&self->stable);
    cxuiListStoreClear(self->store);
    while (dbstmtExec(stmt) && saSize(stmt->row) == 11) {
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

void RunHistoryWin_refresh(_In_ RunHistoryWin* self)
{
    sa_int64 selected;
    int64 top = cxuiGridTop(self->grid);
    runhistorywinGetSelected(self, &selected);

    fillCategories(self);
    runhistorywinQuery(self);
    if (self->page > max(self->npages, 1)) {
        self->page = max(self->npages, 1);
        runhistorywinQuery(self);
    }

    foreach (sarray, idx, int64, runid, self->runids) {
        if (saFind(selected, int64, runid) >= 0)
            cxuiGridSetSelected(self->grid, idx, 1, true);
    }
    cxuiGridSetTop(self->grid, top);
    runhistorywinUpdateButtons(self);
    saDestroy(&selected);
}

void RunHistoryWin_updateButtons(_In_ RunHistoryWin* self)
{
    int64 row    = selectedRow(self);
    bool valid   = row >= 0;
    bool ongoing = valid && self->results.a[row] == RUN_Active;
    sa_int64 selected;
    runhistorywinGetSelected(self, &selected);
    bool any    = saSize(selected) > 0;
    bool active = saFind(selected, int64, runeditActive(self->ss)) >= 0;
    saDestroy(&selected);

    cxuiWidgetSetEnabled(self->editbtn, any);
    cxuiWidgetSetEnabled(self->loadbtn, valid);
    cxuiWidgetSetEnabled(self->seedbtn, valid && fregIsEnabled(self->ss->freg, _S"SeededRuns"));
    cxuiWidgetSetEnabled(self->exportbtn, valid);
    cxuiWidgetSetEnabled(self->abandonbtn, ongoing && !active);
    cxuiWidgetSetEnabled(self->deletebtn, any && !active);
}

int64 RunHistoryWin_selectedRunId(_In_ RunHistoryWin* self)
{
    int64 row = selectedRow(self);
    return row >= 0 ? self->runids.a[row] : 0;
}

void RunHistoryWin_getSelected(_In_ RunHistoryWin* self, _Out_ sa_int64* out)
{
    saInit(out, int64, 8);
    int64 row = cxuiGridSelected(self->grid);
    for (; row >= 0 && row < saSize(self->runids); row = cxuiGridNextSelected(self->grid, row)) {
        saPush(out, int64, self->runids.a[row]);
    }
}

void RunHistoryWin_destroy(_In_ RunHistoryWin* self)
{
    RunHistoryWin_finish(self);
    // Autogen begins -----
    objRelease(&self->win);
    objRelease(&self->grid);
    objRelease(&self->store);
    objRelease(&self->searchtimer);
    strDestroy(&self->filtername);
    saDestroy(&self->categories);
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
