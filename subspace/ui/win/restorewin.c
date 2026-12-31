// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/restorewin.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/taskqueue.h>
#include "backup/restore.h"
#include "control/controlclient.h"
#include "feature/featureregistry.h"
#include "gamemgr/gameinst.h"
#include "run/runinfo.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/util/msgbox.h"
#include "ui/util/runtext.h"

// The inside of the window, in device-independent pixels
#define WIDTH  920
#define HEIGHT 500

// in the order of the radio buttons
enum RestoreViews { VIEW_States, VIEW_Runs };

typedef struct ColumnInfo {
    strref title;
    int32 width;   // fits the text if 0
} ColumnInfo;

enum StateColumns { SC_Time, SC_Ship, SC_Name, SC_Sector, SC_Beacon, SC_Unlocked, SC_Achievements, SC_Note, SC_Count };

static const ColumnInfo statecolumns[SC_Count] = {
    [SC_Time]         = { _S"restore_col_time", 0 },
    [SC_Ship]         = { _S"runhistory_col_shiptype", 0 },
    [SC_Name]         = { _S"runhistory_col_shipname", 150 },
    [SC_Sector]       = { _S"runhistory_col_sector", 0 },
    [SC_Beacon]       = { _S"restore_col_beacon", 0 },
    [SC_Unlocked]     = { _S"restore_col_unlocked", 0 },
    [SC_Achievements] = { _S"restore_col_achievements", 0 },
    [SC_Note]         = { _S"runhistory_col_notes", 180 },
};

enum RunColumns { RC_Start, RC_Result, RC_Ship, RC_Name, RC_Sector, RC_Note, RC_Count };

static const ColumnInfo runcolumns[RC_Count] = {
    [RC_Start]  = { _S"runhistory_col_start", 0 },
    [RC_Result] = { _S"runhistory_col_result", 0 },
    [RC_Ship]   = { _S"runhistory_col_shiptype", 0 },
    [RC_Name]   = { _S"runhistory_col_shipname", 200 },
    [RC_Sector] = { _S"runhistory_col_sector", 0 },
    [RC_Note]   = { _S"runhistory_col_notes", 120 },
};

_objfactory_guaranteed RestoreWin* RestoreWin_create(SubspaceUI* ui)
{
    RestoreWin* self;
    self = objInstCreate(RestoreWin);

    self->ss = ui->ss;
    self->ui = ui;

    objInstInit(self);
    return self;
}

// Whether what was started for this window can still be shown in it
static bool isOpen(RestoreWin* self)
{
    return self->win && self->ui->restorew == self;
}

static bool inRuns(RestoreWin* self)
{
    return cxuiRadioGroupIndex(self->view) == VIEW_Runs;
}

static BackupState* selectedState(RestoreWin* self)
{
    int64 row = cxuiGridSelected(self->stategrid);
    return self->list && row >= 0 && row < saSize(self->list->states) ? self->list->states.a[row] : NULL;
}

/* ---------- What there is ---------- */

static void fitColumns(RestoreWin* self, CxUiGrid* grid, CxUiListStore* store, const ColumnInfo* columns,
                       int32 ncolumns, int32 rows)
{
    CxUiFont* font = cxuiWidgetFont(grid);
    float32 scale  = cxuiFontScale(font);
    for (int32 i = 0; i < ncolumns; i++) {
        if (columns[i].width)
            continue;
        int32 w = cxuiFontAdvance(font, langGet(self->ss, columns[i].title));
        for (int32 row = 0; row < rows; row++) {
            w = max(w, cxuiFontAdvance(font, cxuiListStoreText(store, row, i)));
        }
        cxuiGridSetColumnWidth(grid, i, cxuiLen((int32)(w / scale) + 18));
    }
}

static void addNote(string* out, strref note)
{
    if (!strEmpty(note))
        strNConcat(out, *out, strEmpty(*out) ? _S"" : _S", ", note);
}

static void addState(RestoreWin* self, BackupState* state)
{
    Subspace* ss = self->ss;
    string time = 0, sector = 0, beacon = 0, unlocked = 0, achievements = 0, note = 0;
    runTextTime(&time, ss, state->time);
    if (state->hasrun) {
        strFromInt32(&sector, state->sector, 10);
        strFromInt32(&beacon, state->beacons, 10);
        addNote(&note, runTextResultInList(ss, state->result));
    }
    if (state->unlocked >= 0)
        strFromInt32(&unlocked, state->unlocked, 10);
    if (state->achievements >= 0)
        strFromInt32(&achievements, state->achievements, 10);
    if (state->replaced)
        addNote(&note, langGet(ss, _S"restore_note_replaced"));
    if (state->foreign)
        addNote(&note, strEmpty(state->computer) ? langGet(ss, _S"restore_note_foreign") : (strref)state->computer);

    cxuiListStoreAppend(self->statestore,
                        time,
                        state->hasrun ? runTextShipOf(ss, state->shiptype) : NULL,
                        state->shipname,
                        sector,
                        beacon,
                        unlocked,
                        achievements,
                        note);
    strDestroy(&time);
    strDestroy(&sector);
    strDestroy(&beacon);
    strDestroy(&unlocked);
    strDestroy(&achievements);
    strDestroy(&note);
}

static void addRun(RestoreWin* self, BackupRun* run)
{
    Subspace* ss = self->ss;
    string time = 0, sector = 0;
    runTextTime(&time, ss, run->start);
    spointFormat(&sector, run->sectorpoint);
    cxuiListStoreAppend(self->runstore,
                        time,
                        runTextResultInList(ss, run->result),
                        runTextShipOf(ss, run->shiptype),
                        run->shipname,
                        sector,
                        run->deleted ? langGet(ss, _S"restore_note_deleted") : NULL);
    strDestroy(&time);
    strDestroy(&sector);
}

static void countText(string* out, int32 count)
{
    if (count >= 0)
        strFromInt32(out, count, 10);
    else
        strCopy(out, _S"?");
}

static void showPresent(RestoreWin* self)
{
    BackupState* now = self->list->current;
    string text = 0, unlocked = 0, achievements = 0;
    countText(&unlocked, now->unlocked);
    countText(&achievements, now->achievements);
    if (now->hasrun)
        strFormat(&text,
                  langGet(self->ss, _S"restore_now_run"),
                  stvar(strref, runTextShipOf(self->ss, now->shiptype)),
                  stvar(string, now->shipname),
                  stvar(int32, now->sector),
                  stvar(int32, now->beacons),
                  stvar(string, unlocked),
                  stvar(string, achievements));
    else
        strFormat(&text,
                  langGet(self->ss, _S"restore_now_norun"),
                  stvar(string, unlocked),
                  stvar(string, achievements));
    pageLiteral(&text);
    cxuiLabelSetText(self->present, self->list->nosaves ? NULL : text);
    strDestroy(&text);
    strDestroy(&unlocked);
    strDestroy(&achievements);
}

static bool loadDone(stvlist* cvars, stvlist* args)
{
    RestoreWin* self = stvlNextObj(cvars, RestoreWin);
    BackupList* list = stvlNextObj(cvars, BackupList);
    if (!isOpen(self))
        return false;

    objRelease(&self->list);
    self->list = objAcquire(list);
    foreach (sarray, sidx, BackupState*, state, list->states) {
        addState(self, state);
    }
    foreach (sarray, ridx, BackupRun*, run, list->runs) {
        addRun(self, run);
        // those that weren't deleted on purpose are the ones to get back
        if (!run->deleted)
            cxuiGridSetSelected(self->rungrid, ridx, 1, true);
    }
    fitColumns(self, self->stategrid, self->statestore, statecolumns, SC_Count, saSize(list->states));
    fitColumns(self, self->rungrid, self->runstore, runcolumns, RC_Count, saSize(list->runs));
    showPresent(self);
    restorewinUpdateButtons(self);
    return true;
}

// Reads the list and shows it. On the queue of the backups
static void readList(RestoreWin* self)
{
    BackupList* list = restoreList(self->ss->backup);
    cxuiPost(closureCreate(loadDone, stvar(object, self), stvar(object, list)));
    objRelease(&list);
}

static bool loadTask(stvlist* cvars, stvlist* args)
{
    readList(stvlNextObj(cvars, RestoreWin));
    return true;
}

static void clearList(RestoreWin* self)
{
    objRelease(&self->list);
    cxuiListStoreClear(self->statestore);
    cxuiListStoreClear(self->runstore);
    cxuiGridClearSelection(self->stategrid);
    cxuiGridClearSelection(self->rungrid);
    cxuiCheckSetValue(self->save, false);
    cxuiCheckSetValue(self->profile, false);
    restorewinUpdateButtons(self);
}

void RestoreWin_load(_In_ RestoreWin* self)
{
    clearList(self);
    restoreQueue(self->ss->backup, closureCreate(loadTask, stvar(object, self)));
}

/* ---------- Restoring ---------- */

static strref resultText(Subspace* ss, int32 result)
{
    static const strref texts[] = {
        [RESTORE_Done]    = _S"restore_done",
        [RESTORE_Playing] = _S"restore_playing",
        [RESTORE_NoSaves] = _S"restore_nosaves",
        [RESTORE_Damaged] = _S"restore_damaged",
        [RESTORE_NotKept] = _S"restore_notkept",
        [RESTORE_Failed]  = _S"restore_failed",
    };
    return langGet(ss, texts[result]);
}

static bool restoreDone(stvlist* cvars, stvlist* args)
{
    RestoreWin* self = stvlNextObj(cvars, RestoreWin);
    int32 result = RESTORE_Failed, count = -1;
    stvlNext(cvars, int32, &result);
    stvlNext(cvars, int32, &count);
    if (!isOpen(self))
        return false;

    self->restoring = false;
    if (count >= 0 && result == RESTORE_Done)
        strFormat(&self->message, langGet(self->ss, _S"restore_done_runs"), stvar(int32, count));
    else
        strDup(&self->message, resultText(self->ss, result));
    clearList(self);   // the new one is on its way
    return true;
}

static bool restoreTask(stvlist* cvars, stvlist* args)
{
    RestoreWin* self   = stvlNextObj(cvars, RestoreWin);
    BackupState* state = stvlNextObj(cvars, BackupState);
    bool profile = false, save = false;
    stvlNext(cvars, bool, &profile);
    stvlNext(cvars, bool, &save);
    int32 result = restoreState(self->ss->backup, state, profile, save);
    cxuiPost(closureCreate(restoreDone, stvar(object, self), stvar(int32, result)));
    readList(self);
    return true;
}

static bool restoreRunsTask(stvlist* cvars, stvlist* args)
{
    RestoreWin* self = stvlNextObj(cvars, RestoreWin);
    BackupList* list = stvlNextObj(cvars, BackupList);   // only with the runs that were chosen
    int32 count      = 0;
    int32 result     = restoreRuns(self->ss->backup, list->runs, &count);
    cxuiPost(closureCreate(restoreDone, stvar(object, self), stvar(int32, result), stvar(int32, count)));
    readList(self);
    return true;
}

static void addParagraph(string* out, strref text)
{
    strNConcat(out, *out, strEmpty(*out) ? _S"" : _S"\n\n", text);
}

// Says what is unlocked in a profile
static void addProfile(string* out, strref format, BackupState* state)
{
    string para = 0, unlocked = 0, achievements = 0;
    countText(&unlocked, state->unlocked);
    countText(&achievements, state->achievements);
    strFormat(&para, format, stvar(string, unlocked), stvar(string, achievements));
    addParagraph(out, para);
    strDestroy(&para);
    strDestroy(&unlocked);
    strDestroy(&achievements);
}

// Asks if something would be lost, or if it isn't what the user may think
static bool confirm(RestoreWin* self, BackupState* state, bool profile, bool save)
{
    Subspace* ss     = self->ss;
    BackupState* now = self->list->current;
    string text = 0, para = 0, time = 0;
    bool samerun = strEq(state->shipname, now->shipname) && strEq(state->shiptype, now->shiptype);

    runTextTime(&time, ss, state->saved);
    if (save && now->hasrun && samerun && state->beacons < now->beacons) {
        strFormat(&para,
                  langGet(ss, _S"restore_ask_older"),
                  stvar(int32, state->sector),
                  stvar(string, time),
                  stvar(int32, now->sector));
        addParagraph(&text, para);
    } else if (save && now->hasrun && !samerun) {
        strFormat(&para,
                  langGet(ss, _S"restore_ask_other"),
                  stvar(string, now->shipname),
                  stvar(int32, now->sector));
        addParagraph(&text, para);
    }
    if (save && state->result != RUN_Active)
        addParagraph(&text, langGet(ss, _S"restore_ask_ended"));
    if (profile && now->hasprofile) {
        runTextTime(&time, ss, state->time);
        strFormat(&para, langGet(ss, _S"restore_ask_profile"), stvar(string, time));
        addParagraph(&text, para);
        addProfile(&text, langGet(ss, _S"restore_ask_profile_now"), now);
        addProfile(&text, langGet(ss, _S"restore_ask_profile_new"), state);
    }

    bool ret = true;
    if (!strEmpty(text)) {
        addParagraph(&text, langGet(ss, _S"restore_ask"));
        ret = msgBox(ss, &(CxUiMessageBoxDesc){ .parent  = self->win,
                                                .title   = langGet(ss, _S"restore_title"),
                                                .text    = text,
                                                .kind    = CXUI_MB_Question,
                                                .buttons = CXUI_MB_YesNo }) == 1;
    }
    strDestroy(&text);
    strDestroy(&para);
    strDestroy(&time);
    return ret;
}

static void startRestoring(RestoreWin* self, closure cls)
{
    strClear(&self->message);
    self->restoring = restoreQueue(self->ss->backup, cls);
    restorewinUpdateButtons(self);
}

static void startRuns(RestoreWin* self)
{
    BackupList* chosen = backuplistCreate();
    int64 row          = cxuiGridNextSelected(self->rungrid, -1);
    while (row >= 0 && row < saSize(self->list->runs)) {
        saPush(&chosen->runs, object, self->list->runs.a[row]);
        row = cxuiGridNextSelected(self->rungrid, row);
    }
    startRestoring(self, closureCreate(restoreRunsTask, stvar(object, self), stvar(object, chosen)));
    objRelease(&chosen);
}

static CxUiResult onRestore(stvlist* cvars, CxUiActivateEvent* ev)
{
    RestoreWin* self = stvlNextPtr(cvars);

    // a double click gets here too
    if (!self->canrestore)
        return CXUI_Handled;
    if (inRuns(self)) {
        startRuns(self);
        return CXUI_Handled;
    }

    BackupState* state = objAcquire(selectedState(self));
    bool profile       = cxuiCheckValue(self->profile);
    bool save          = cxuiCheckValue(self->save);
    if (state && confirm(self, state, profile, save))
        startRestoring(self,
                       closureCreate(restoreTask,
                                     stvar(object, self),
                                     stvar(object, state),
                                     stvar(bool, profile),
                                     stvar(bool, save)));
    objRelease(&state);
    return CXUI_Handled;
}

/* ---------- Practice mode ---------- */

static bool canPractice(RestoreWin* self)
{
    GameInst* inst      = subspaceGame(self->ss);
    GameInstState state = inst ? ginstGetState(inst) : GI_Init;
    objRelease(&inst);
    return fregIsEnabled(self->ss->freg, _S"PracticeMode") && (state == GI_Menu || state == GI_Practice);
}

static bool practiceDone(stvlist* cvars, stvlist* args)
{
    RestoreWin* self = stvlNextObj(cvars, RestoreWin);
    string path      = 0;   // belongs to the closure
    stvlNext(cvars, string, &path);

    GameInst* inst        = subspaceGame(self->ss);
    ControlClient* client = inst ? objAcquireFromWeak(ControlClient, inst->client) : NULL;
    if (client && !strEmpty(path)) {
        string native = 0;
        pathToPlatform(&native, path);
        ControlMsg* msg = controlMsgCreate(_S"LoadPractice");
        cfieldSet(msg, _S"savepath", strref, native);
        cclientQueue(client, msg);
        strDestroy(&native);
    }
    if (isOpen(self)) {
        self->restoring = false;
        strDup(&self->message,
               langGet(self->ss, strEmpty(path) ? _S"restore_damaged" : _S"restore_done_practice"));
        restorewinUpdateButtons(self);
    }
    objRelease(&client);
    objRelease(&inst);
    return true;
}

static bool practiceTask(stvlist* cvars, stvlist* args)
{
    RestoreWin* self   = stvlNextObj(cvars, RestoreWin);
    BackupState* state = stvlNextObj(cvars, BackupState);
    string path        = 0;
    if (!restoreForPractice(self->ss->backup, state, &path))
        strClear(&path);
    cxuiPost(closureCreate(practiceDone, stvar(object, self), stvar(string, path)));
    strDestroy(&path);
    return true;
}

static CxUiResult onPractice(stvlist* cvars, CxUiActivateEvent* ev)
{
    RestoreWin* self   = stvlNextPtr(cvars);
    BackupState* state = selectedState(self);
    if (state)
        startRestoring(self, closureCreate(practiceTask, stvar(object, self), stvar(object, state)));
    return CXUI_Handled;
}

/* ---------- The window ---------- */

// What stands beside the buttons: what came of the last click, or why nothing can be done
static strref statusText(RestoreWin* self, bool playing)
{
    BackupList* list = self->list;
    bool runs        = inRuns(self);
    strref key       = NULL;
    if (self->restoring)
        key = _S"restore_restoring";
    else if (!list)
        key = _S"restore_loading";
    else if (!strEmpty(self->message))
        return self->message;
    else if (list->nofolder)
        key = _S"settings_backup_nofolder";
    else if (runs && saSize(list->runs) == 0)
        key = _S"restore_noruns";
    else if (!runs && saSize(list->states) == 0)
        key = _S"settings_backup_none";
    else if (playing)
        key = _S"restore_playing";
    else if (!runs && list->nosaves)
        key = _S"restore_nosaves";
    return key ? langGet(self->ss, key) : NULL;
}

void RestoreWin_updateButtons(_In_ RestoreWin* self)
{
    BackupState* state = selectedState(self);
    bool runs          = inRuns(self);
    bool playing       = restorePlaying(self->ss);
    bool ready         = self->list && !self->restoring;

    cxuiZBoxSetActive(self->views, runs ? 1 : 0);
    cxuiLabelSetText(self->status, statusText(self, playing));

    cxuiWidgetSetEnabled(self->save, state && state->hasrun);
    cxuiWidgetSetEnabled(self->profile, state && state->hasprofile);
    bool chosen = false;
    if (runs)
        chosen = cxuiGridSelectedCount(self->rungrid) > 0;
    else if (state && !self->list->nosaves)
        chosen = cxuiCheckValue(self->save) || cxuiCheckValue(self->profile);
    self->canrestore = ready && !playing && chosen;
    cxuiWidgetSetEnabled(self->restorebtn, self->canrestore);

    cxuiWidgetSetVisible(self->practicebtn, !runs && fregIsEnabled(self->ss->freg, _S"PracticeMode"));
    cxuiWidgetSetEnabled(self->practicebtn, ready && state && state->hasrun && canPractice(self));
}

static CxUiResult onView(stvlist* cvars, CxUiChangeEvent* ev)
{
    RestoreWin* self = stvlNextPtr(cvars);
    strClear(&self->message);
    restorewinUpdateButtons(self);
    return CXUI_Handled;
}

static CxUiResult onCheck(stvlist* cvars, CxUiChangeEvent* ev)
{
    RestoreWin* self = stvlNextPtr(cvars);
    restorewinUpdateButtons(self);
    return CXUI_Handled;
}

static CxUiResult onSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    RestoreWin* self   = stvlNextPtr(cvars);
    BackupState* state = selectedState(self);
    strClear(&self->message);
    // the profile may have more in it by now, so it only comes along by itself if there is none
    bool save = state && state->hasrun;
    cxuiCheckSetValue(self->save, save);
    cxuiCheckSetValue(self->profile,
                      state && state->hasprofile && (!save || !self->list->current->hasprofile));
    restorewinUpdateButtons(self);
    return CXUI_Handled;
}

static CxUiResult onRunSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    RestoreWin* self = stvlNextPtr(cvars);
    strClear(&self->message);
    restorewinUpdateButtons(self);
    return CXUI_Handled;
}

// FTL may be started or closed at any time
static CxUiResult onTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    RestoreWin* self = stvlNextPtr(cvars);
    restorewinUpdateButtons(self);
    return CXUI_Handled;
}

static CxUiResult onCloseButton(stvlist* cvars, CxUiActivateEvent* ev)
{
    RestoreWin* self = stvlNextPtr(cvars);
    cxuiWindowClose(self->win);
    return CXUI_Handled;
}

static CxUiResult onClose(stvlist* cvars, CxUiCloseEvent* ev)
{
    RestoreWin* self = stvlNextPtr(cvars);
    cxuiTimerStop(self->timer);
    return CXUI_Default;
}

static CxUiGrid* makeGrid(RestoreWin* self, CxUiBox* parent, CxUiListStore* store, const ColumnInfo* columns,
                          int32 ncolumns, uint8 select, CxUiChangeFn changed)
{
    CxUiGridColumn cols[SC_Count] = { 0 };
    for (int32 i = 0; i < ncolumns; i++) {
        cols[i].title = langGet(self->ss, columns[i].title);
        cols[i].width = cxuiLen(columns[i].width);
        if (columns[i].width)
            cols[i].flags = CXUI_COL_Stretch;
    }
    CxUiGrid* grid = cxuiGridCreate(&(CxUiGridDesc){ .columns   = cols,
                                                     .ncolumns  = ncolumns,
                                                     .select    = select,
                                                     .rowHeight = cxuiLen(23) });
    cxuiGridSetSource(grid, ObjInst(store));
    cxuiWidgetSetExpand(grid, CXUI_EXPAND_Both);
    cxuiOnChange(grid, changed, stvar(ptr, self));
    cxuiOnActivate(grid, onRestore, stvar(ptr, self));

    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .border = 1 });
    cxuiWidgetSetExpand(frame, CXUI_EXPAND_Both);
    cxuiContainerAppend(frame, grid);
    cxuiContainerAppend(parent, frame);
    objRelease(&frame);
    return grid;
}

static CxUiBox* addView(RestoreWin* self)
{
    CxUiBox* box = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .gap = 8 });
    CxUiBox* ret = box;   // it belongs to the views
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->views, box);
    objRelease(&box);
    return ret;
}

static void makeStates(RestoreWin* self)
{
    Subspace* ss     = self->ss;
    CxUiBox* view    = addView(self);
    self->present    = pageLabel(view, _S"");
    self->statestore = cxuiListStoreCreate(SC_Count);
    self->stategrid =
        makeGrid(self, view, self->statestore, statecolumns, SC_Count, CXUI_SELECT_Single, onSelect);

    CxUiBox* row = pageRow(view, 14);
    pageLabel(row, langGet(ss, _S"restore_what"));
    self->save    = pageCheck(row, langGet(ss, _S"restore_what_save"), NULL, onCheck, self);
    self->profile = pageCheck(row,
                              langGet(ss, _S"restore_what_profile"),
                              langGet(ss, _S"restore_what_profile_tip"),
                              onCheck,
                              self);
}

static void makeRuns(RestoreWin* self)
{
    CxUiBox* view  = addView(self);
    self->runstore = cxuiListStoreCreate(RC_Count);
    pageText(view, langGet(self->ss, _S"restore_runs_long"), 0);
    self->rungrid = makeGrid(self, view, self->runstore, runcolumns, RC_Count, CXUI_SELECT_Multi, onRunSelect);
}

bool RestoreWin_make(_In_ RestoreWin* self)
{
    Subspace* ss = self->ss;
    self->timer  = cxuiTimerCreate(timeS(1), 0, onTimer, stvar(ptr, self));
    self->win    = cxuiWindowCreate(&(CxUiWindowDesc){ .title  = langGet(ss, _S"restore_title"),
                                                       .size   = { WIDTH, HEIGHT },
                                                       .sizing = CXUI_SIZE_Fixed,
                                                       .theme  = CXUI_Theme_Light });
    cxuiOnClose(self->win, onClose, stvar(ptr, self));

    CxUiBox* box = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 10, 12, 10, 12 }, .gap = 11 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->win, box);

    self->view = pageRadioGroup(box, 6, NULL, self);
    pageRadio(self->view, langGet(ss, _S"restore_view_states"), NULL);
    pageRadio(self->view, langGet(ss, _S"restore_view_runs"), NULL);
    cxuiRadioGroupSetIndex(self->view, VIEW_States);
    cxuiOnChange(self->view, onView, stvar(ptr, self));

    CxUiZBox* views = cxuiZBoxCreate(NULL);
    cxuiWidgetSetExpand(views, CXUI_EXPAND_Both);
    cxuiContainerAppend(box, views);
    self->views = views;
    objRelease(&views);
    makeStates(self);
    makeRuns(self);

    CxUiBox* row      = pageRow(box, 8);
    self->status      = pageText(row, _S"", 0);
    self->practicebtn = pageWinButton(row, langGet(ss, _S"restore_practice"), onPractice, self);
    self->restorebtn  = pageWinButton(row, langGet(ss, _S"restore_restore"), onRestore, self);
    pageWinButton(row, langGet(ss, _S"settings_close"), onCloseButton, self);

    objRelease(&box);
    return true;
}

void RestoreWin_show(_In_ RestoreWin* self, CxUiWindow* parent)
{
    if (!self->win)
        restorewinMake(self);
    restorewinLoad(self);
    cxuiTimerStart(self->timer);
    cxuiWindowShowModal(self->win, parent, NULL);
}

void RestoreWin_finish(_In_ RestoreWin* self)
{
    if (!self->win)
        return;
    cxuiTimerStop(self->timer);
    cxuiDestroy(self->win);
    objRelease(&self->win);
}

void RestoreWin_destroy(_In_ RestoreWin* self)
{
    RestoreWin_finish(self);
    // Autogen begins -----
    objRelease(&self->win);
    objRelease(&self->stategrid);
    objRelease(&self->statestore);
    objRelease(&self->rungrid);
    objRelease(&self->runstore);
    objRelease(&self->timer);
    objRelease(&self->list);
    strDestroy(&self->message);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/win/restorewin.auto.inc"
// clang-format on
// Autogen ends -------
