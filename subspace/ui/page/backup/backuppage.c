// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/page/backup/backuppage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/fs.h>
#include "backup/backup.h"
#include "feature/featureregistry.h"
#include "feature/tweaks/tweaks.h"
#include "gamemgr/gamemgr.h"
#include "ui/subspaceui.h"
#include "ui/util/msgbox.h"
#include "ui/util/runtext.h"
#include "ui/win/importdialog.h"
#include "ui/win/restorewin.h"
#include "ui/win/settingswin.h"
#include "util/syncfolder.h"

// What is made in a folder that has other things in it
#define SUBFOLDER _S"Subspace Backup"

// Characters in the name of a computer
#define MAX_NAME 40

_objfactory_guaranteed BackupPage* BackupPage_create(SubspaceUI* ui)
{
    BackupPage* self;
    self = objInstCreate(BackupPage);

    self->ui = ui;
    self->ss = ui->ss;

    self->name = _S"backup";
    strDup(&self->title, langGet(self->ss, _S"settings_backup"));
    strDup(&self->imgname, _S"cloud-small-black");
    objInstInit(self);
    return self;
}

static CxUiResult onCheck(stvlist* cvars, CxUiChangeEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    backupEnable(self->ss->backup, cxuiCheckValue(self->check));
    return CXUI_Handled;
}

// Whether a folder has anything in it, and none of it is a backup
static bool isForeign(strref dir)
{
    string path = 0;
    bool ret    = false;
    pathJoin(&path, dir, _S"states");
    bool ours = fsIsDir(path);
    pathJoin(&path, dir, _S"runs");
    ours = ours || fsIsDir(path);
    strDestroy(&path);
    if (ours)
        return false;

    FSSearchIter iter;
    if (fsSearchInit(&iter, dir, NULL, false))
        ret = fsSearchValid(&iter);
    fsSearchFinish(&iter);
    return ret;
}

static void showFolder(BackupPage* self)
{
    string dir = 0;
    backupGetFolder(self->ss->backup, &dir);
    pathToPlatform(&dir, dir);
    pageSetText(self->folder, dir);
    strDestroy(&dir);
}

static CxUiResult onBrowse(stvlist* cvars, CxUiActivateEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    string dir = 0, old = 0;

    backupGetFolder(self->ss->backup, &old);
    strDup(&dir, old);
    if (pageBrowseFolder(self->ui->settingsw->win, langGet(self->ss, _S"settings_backup_browse_title"), &dir) &&
        !pathIsSame(dir, old)) {
        if (isForeign(dir)) {
            pathJoin(&dir, dir, SUBFOLDER);
            if (!fsIsDir(dir))
                fsCreateDir(dir);
        }
        backupSetFolder(self->ss->backup, dir);
        showFolder(self);
    }

    strDestroy(&dir);
    strDestroy(&old);
    return CXUI_Handled;
}

static CxUiResult onOpen(stvlist* cvars, CxUiActivateEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    string dir       = 0;
    backupGetFolder(self->ss->backup, &dir);
    openFolder(dir);
    strDestroy(&dir);
    return CXUI_Handled;
}

static CxUiResult onNow(stvlist* cvars, CxUiActivateEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    backupNow(self->ss->backup);
    return CXUI_Handled;
}

static CxUiResult onSync(stvlist* cvars, CxUiChangeEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    backupEnableSync(self->ss->backup, cxuiCheckValue(self->sync));
    backuppageUpdate(self);
    ssuiUpdateMain(self->ui, _S"gameinfo");
    return CXUI_Handled;
}

static CxUiResult onWhat(stvlist* cvars, CxUiChangeEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    Backup* backup   = self->ss->backup;
    bool runfiles    = cxuiCheckValue(self->runfiles);
    bool pictures    = cxuiCheckValue(self->pictures);
    if (runfiles != backupSyncWanted(backup, SYNCWHAT_RunFiles))
        backupSetSyncsWhat(backup, SYNCWHAT_RunFiles, runfiles);
    if (pictures != backupSyncWanted(backup, SYNCWHAT_Pictures))
        backupSetSyncsWhat(backup, SYNCWHAT_Pictures, pictures);
    return CXUI_Handled;
}

static CxUiResult onName(stvlist* cvars, CxUiCommitEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    string name      = 0;
    strTrim(&name, cxuiTextFieldText(self->pcname), NULL);
    pageSetText(self->pcname, name);
    backupSetName(self->ss->backup, name);
    strDestroy(&name);
    return CXUI_Handled;
}

static CxUiResult onSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    backuppageUpdateButtons(self);
    return CXUI_Handled;
}

static CxUiResult onForget(stvlist* cvars, CxUiActivateEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    int64 row        = cxuiGridSelected(self->grid);
    if (row < 0 || row >= saSize(self->installs) || strEmpty(self->installs.a[row]))
        return CXUI_Handled;

    string text = 0;
    strFormat(&text,
              langGet(self->ss, _S"sync_forget_ask"),
              stvar(strref, cxuiListStoreText(self->store, row, 0)));
    if (msgBox(self->ss, &(CxUiMessageBoxDesc){ .parent        = self->ui->settingsw->win,
                                                .title         = langGet(self->ss, _S"sync_title"),
                                                .text          = text,
                                                .kind          = CXUI_MB_Warning,
                                                .buttons       = CXUI_MB_YesNo,
                                                .defaultButton = 2 }) == 1)
        backupForget(self->ss->backup, self->installs.a[row]);
    strDestroy(&text);
    return CXUI_Handled;
}

static CxUiResult onRestore(stvlist* cvars, CxUiActivateEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    SubspaceUI* ui   = self->ui;
    objRelease(&ui->restorew);
    ui->restorew = restorewinCreate(ui);
    restorewinShow(ui->restorew, ui->settingsw->win);
    return CXUI_Handled;
}

static CxUiResult onImport(stvlist* cvars, CxUiActivateEvent* ev)
{
    BackupPage* self = stvlNextPtr(cvars);
    importFrom(self->ss, self->ui->settingsw->win, false);
    return CXUI_Handled;
}

static SubspaceFeature* tweaks(BackupPage* self)
{
    return (SubspaceFeature*)fregGet(Tweaks, self->ss->freg);
}

static CxUiResult onKeepSave(stvlist* cvars, CxUiActivateEvent* ev)
{
    BackupPage* self      = stvlNextPtr(cvars);
    SubspaceFeature* feat = tweaks(self);
    if (!feat)
        return CXUI_Handled;

    ssdSet(feat->settings, _S"preserveload", true, stvar(bool, true));
    if (featureIsEnabled(feat)) {
        featureSendSettingCur(feat, _S"preserveload");
        subspaceUpdateUI(self->ss);
    } else {
        // the user only asked for this one
        ssdSet(feat->settings, _S"savecompat", true, stvar(bool, false));
        ssdSet(feat->settings, _S"postgamesave", true, stvar(bool, false));
        featureEnable(feat, true);
    }
    return CXUI_Handled;
}

extern bool SettingsPage_make(_In_ SettingsPage* self);   // parent
#define parent_make() SettingsPage_make((SettingsPage*)(self))
bool BackupPage_make(_In_ BackupPage* self)
{
    Subspace* ss = self->ss;
    // with everything that can be on it, it may be taller than the window
    CxUiScrollBox* box = cxuiScrollBoxCreate(&(CxUiScrollBoxDesc){ .orient = CXUI_ORIENT_V,
                                                                   .scroll = CXUI_EXPAND_V,
                                                                   .margin = { 10, 12, 10, 10 },
                                                                   .gap    = 7 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);

    pageTitle(box, langGet(ss, _S"settings_backup"));
    pageText(box, langGet(ss, _S"settings_backup_long"), 0);
    self->check = pageCheck(box,
                            langGet(ss, _S"settings_backup_enable"),
                            langGet(ss, _S"settings_backup_enable_tip"),
                            onCheck,
                            self);

    CxUiBox* row = pageRow(box, 8);
    pageLabel(row, langGet(ss, _S"settings_backup_folder"));
    self->folder = pageTextField(row, 0, NULL, self);
    cxuiWidgetSetEnabled(self->folder, false);
    pageButton(row, langGet(ss, _S"settings_backup_browse"), onBrowse, self);
    self->open = pageButton(row, langGet(ss, _S"settings_backup_open"), onOpen, self);
    self->inside = pageText(box, langGet(ss, _S"settings_backup_folder_long"), 0);

    pageSpace(box, 1, 5);
    row           = pageRow(box, 8);
    self->now     = pageButton(row, langGet(ss, _S"settings_backup_now"), onNow, self);
    pageButton(row, langGet(ss, _S"settings_backup_restore"), onRestore, self);
    CxUiButton* import = pageButton(row, langGet(ss, _S"settings_backup_import"), onImport, self);
    cxuiWidgetSetTip(import, langGet(ss, _S"settings_backup_import_tip"));
    self->status  = pageText(row, _S"", 0);
    self->nosaves = pageText(box, langGet(ss, _S"settings_backup_nosaves"), 0);

    pageSpace(box, 1, 5);
    pageSeparator(box);
    pageText(box, langGet(ss, _S"sync_long"), 0);
    self->sync     = pageCheck(box, langGet(ss, _S"sync_enable"), langGet(ss, _S"sync_enable_tip"), onSync, self);
    row            = pageRow(box, 8);
    pageSpace(row, 12, 1);
    self->runfiles =
        pageCheck(row, langGet(ss, _S"sync_runfiles"), langGet(ss, _S"sync_runfiles_tip"), onWhat, self);
    self->runfilesize = pageLabel(row, _S"");
    row               = pageRow(box, 8);
    pageSpace(row, 12, 1);
    self->pictures =
        pageCheck(row, langGet(ss, _S"sync_pictures"), langGet(ss, _S"sync_pictures_tip"), onWhat, self);
    self->picturesize = pageLabel(row, _S"");
    row               = pageRow(box, 8);
    pageLabel(row, langGet(ss, _S"sync_name"));
    self->pcname = pageTextField(row, 30, NULL, self);
    string pcname = 0;
    computerName(&pcname);
    cxuiTextFieldSetCue(self->pcname, pcname);
    strDestroy(&pcname);
    cxuiTextFieldSetMaxLength(self->pcname, MAX_NAME);
    cxuiWidgetSetTip(self->pcname, langGet(ss, _S"sync_name_tip"));
    cxuiOnCommit(self->pcname, onName, stvar(ptr, self));
    self->syncnote = pageText(box, _S"", 0);

    CxUiGridColumn cols[] = {
        { .title = langGet(ss, _S"sync_col_computer"), .width = cxuiLen(150), .flags = CXUI_COL_Stretch },
        { .title = langGet(ss, _S"sync_col_last"), .width = cxuiLen(150) },
        { .title = langGet(ss, _S"sync_col_state"), .width = cxuiLen(130) },
    };
    self->syncbox    = pageRow(box, 8);
    self->store      = cxuiListStoreCreate(3);
    CxUiGrid* grid   = cxuiGridCreate(&(CxUiGridDesc){
          .columns = cols, .ncolumns = 3, .select = CXUI_SELECT_Single, .rowHeight = cxuiLen(21) });
    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .border = 1 });
    cxuiGridSetSource(grid, ObjInst(self->store));
    cxuiWidgetSetExpand(grid, CXUI_EXPAND_H);
    cxuiOnChange(grid, onSelect, stvar(ptr, self));
    cxuiWidgetSetExpand(frame, CXUI_EXPAND_H);
    cxuiWidgetSetNaturalSize(frame, cxuiLen(100), cxuiLen(90));
    cxuiContainerAppend(frame, grid);
    cxuiContainerAppend(self->syncbox, frame);
    self->grid = grid;   // it belongs to the frame
    objRelease(&grid);
    objRelease(&frame);
    self->forget = pageButton(self->syncbox, langGet(ss, _S"sync_forget"), onForget, self);

    self->keepsave = pageStack(box, 6);
    pageSpace(self->keepsave, 1, 5);
    pageSeparator(self->keepsave);
    pageText(self->keepsave, langGet(ss, _S"settings_backup_keepsave"), 0);
    row = pageRow(self->keepsave, 8);
    pageButton(row, langGet(ss, _S"settings_backup_keepsave_on"), onKeepSave, self);

    self->h = CxUiWidget(box);
    return true;
}

void BackupPage_updateStatus(_In_ BackupPage* self)
{
    static const strref results[] = {
        [BACKUPRES_None]     = _S"settings_backup_none",
        [BACKUPRES_Running]  = _S"settings_backup_running",
        [BACKUPRES_Good]     = _S"settings_backup_last",
        [BACKUPRES_NoFolder] = _S"settings_backup_nofolder",
        [BACKUPRES_Failed]   = _S"settings_backup_failed",
    };
    string text = 0, time = 0;
    BackupStatus st;

    backupGetStatus(self->ss->backup, &st);
    if (st.last > 0)
        runTextTime(&time, self->ss, st.last);
    strFormat(&text, langGet(self->ss, results[st.result]), stvar(string, time));
    cxuiLabelSetText(self->status, text);
    cxuiWidgetSetEnabled(self->now, st.result != BACKUPRES_Running);
    cxuiWidgetSetVisible(self->nosaves, st.nosaves);
    strDestroy(&text);
    strDestroy(&time);
    backuppageUpdateComputers(self);
}

static void showWhat(BackupPage* self, int32 what, CxUiCheck* check, CxUiLabel* label, bool enabled)
{
    Subspace* ss = self->ss;
    SyncSize size;
    string text = 0, mb = 0;
    if (backupGetSize(ss->backup, what, &size)) {
        int64 tenths = (size.bytes * 10 + (1 << 20) - 1) >> 20;   // of a MB
        if (tenths >= 100)
            strFormat(&mb, _S"${int}", stvar(int64, (tenths + 9) / 10));
        else
            strFormat(&mb, _S"${int}.${int}", stvar(int64, tenths / 10), stvar(int64, tenths % 10));
        strFormat(&text, langGet(ss, _S"sync_size"), stvar(int32, size.count), stvar(string, mb));
    }
    cxuiLabelSetText(label, text);
    cxuiCheckSetValue(check, backupSyncWanted(ss->backup, what));
    cxuiWidgetSetEnabled(check, enabled);
    strDestroy(&text);
    strDestroy(&mb);
}

void BackupPage_updateComputers(_In_ BackupPage* self)
{
    Subspace* ss    = self->ss;
    Backup* backup  = ss->backup;
    bool on         = backupSyncEnabled(backup);
    int64 selected  = cxuiGridSelected(self->grid);
    string was = 0, time = 0, since = 0, state = 0;
    sa_SyncComputer computers;
    if (selected >= 0 && selected < saSize(self->installs))
        strDup(&was, self->installs.a[selected]);

    saClear(&self->installs);
    cxuiListStoreClear(self->store);
    cxuiGridClearSelection(self->grid);
    backupGetComputers(backup, &computers);
    foreach (sarray, idx, SyncComputer*, computer, computers) {
        runTextTime(&time, ss, computer->time);
        strClear(&state);
        if (computer->self) {
            strCopy(&state, langGet(ss, _S"sync_this"));
        } else if (computer->playing > 0) {
            runTextTime(&since, ss, computer->playing);
            strFormat(&state, langGet(ss, _S"sync_state_playing"), stvar(string, since));
        }
        cxuiListStoreAppend(self->store, computer->name, time, state);
        saPush(&self->installs, strref, computer->self ? _S"" : (strref)computer->install);
        if (!computer->self && strEq(was, computer->install))
            cxuiGridSetSelected(self->grid, idx, 1, true);
    }
    saDestroy(&computers);

    strref note = NULL;
    if (backupEnabled(backup) && !backupSyncPossible(backup))
        note = _S"sync_elsewhere";
    else if (on)
        note = backup->newer ? _S"sync_newer" : _S"sync_on";
    cxuiLabelSetText(self->syncnote, note ? langGet(ss, note) : NULL);
    cxuiWidgetSetVisible(self->syncnote, note != NULL);
    cxuiWidgetSetVisible(self->syncbox, on);
    bool possible = backupEnabled(backup) && backupSyncPossible(backup);
    cxuiWidgetSetEnabled(self->sync, possible);
    showWhat(self, SYNCWHAT_RunFiles, self->runfiles, self->runfilesize, on);
    showWhat(self, SYNCWHAT_Pictures, self->pictures, self->picturesize, on);
    cxuiWidgetSetEnabled(self->pcname, possible);
    if (cxuiFocused(self->ui->settingsw->win) != CxUiWidget(self->pcname)) {
        backupGetName(backup, &was);
        pageSetText(self->pcname, was);
    }
    cxuiCheckSetValue(self->sync, on);
    backuppageUpdateButtons(self);
    strDestroy(&was);
    strDestroy(&time);
    strDestroy(&since);
    strDestroy(&state);
}

void BackupPage_updateButtons(_In_ BackupPage* self)
{
    int64 row = cxuiGridSelected(self->grid);
    cxuiWidgetSetEnabled(self->forget,
                         row >= 0 && row < saSize(self->installs) && !strEmpty(self->installs.a[row]) &&
                             !gmgrIsPlaying(self->ss->gmgr));
}

extern bool SettingsPage_update(_In_ SettingsPage* self);   // parent
#define parent_update() SettingsPage_update((SettingsPage*)(self))
bool BackupPage_update(_In_ BackupPage* self)
{
    bool enabled          = backupEnabled(self->ss->backup);
    SubspaceFeature* feat = tweaks(self);

    cxuiCheckSetValue(self->check, enabled);
    showFolder(self);
    cxuiWidgetSetVisible(self->inside, !backupSyncPossible(self->ss->backup));
    cxuiWidgetSetVisible(self->keepsave,
                         enabled && feat && featureIsAvailable(feat) &&
                             !(featureIsEnabled(feat) &&
                               ssdVal(bool, feat->settings, _S"preserveload", false)));
    backuppageUpdateStatus(self);
    return true;
}

void BackupPage_destroy(_In_ BackupPage* self)
{
    // Autogen begins -----
    objRelease(&self->store);
    saDestroy(&self->installs);
    // Autogen ends -------
}
_objinit_guaranteed bool BackupPage_init(_In_ BackupPage* self)
{
    // Autogen begins -----
    saInit(&self->installs, string, 1);
    return true;
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/page/backup/backuppage.auto.inc"
// clang-format on
// Autogen ends -------
