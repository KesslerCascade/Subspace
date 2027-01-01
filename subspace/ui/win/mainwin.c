// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/mainwin.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "feature/featureregistry.h"
#include "feature/runtracker/runtracker.h"
#include "gamemgr/gamemgr.h"
#include "run/runinfo.h"
#include "run/streak.h"
#include "ui/panel/gameinfo/gameinfopanel.h"
#include "ui/panel/hullgraph/hullgraphpanel.h"
#include "ui/panel/notes/notespanel.h"
#include "ui/panel/runsummary/runsummarypanel.h"
#include "ui/panel/scrapgraph/scrapgraphpanel.h"
#include "ui/panel/sectordetail/sectordetailpanel.h"
#include "ui/panel/streak/streakpanel.h"
#include "ui/panel/welcome/welcomepanel.h"
#include "ui/subspaceui.h"
#include "ui/summaryimage/share.h"
#include "ui/util/msgbox.h"
#include "ui/widget/colors.h"
#include "ui/win/settingswin.h"
#include "ui/win/folderbar.h"
#include "ui/win/restorebar.h"
#include "ui/win/syncbar.h"
#include "ui/win/updatebar.h"
#include "quitconfirm.h"

#define REGISTERPANEL(mprefix)         \
    p = Panel(mprefix##Create(ui));    \
    saPush(&titles, string, p->title); \
    htInsertC(&tpanels, strref, p->title, object, &p)

void showLayoutMenu(void* ctx, DockNode* node, DockPage* page, CxUiWidget* w, int32 x, int32 y);

static void MainWin_registerPanels(MainWin* self, SubspaceUI* ui)
{
    Panel* p;

    sa_string titles;
    saInit(&titles, string, 8, SA_Sorted);
    hashtable tpanels;   // temp hashtable
    htInit(&tpanels, string, object, 8);

    REGISTERPANEL(gameinfopanel);
    REGISTERPANEL(hullgraphpanel);
    REGISTERPANEL(notespanel);
    REGISTERPANEL(runsummarypanel);
    REGISTERPANEL(scrapgraphpanel);
    REGISTERPANEL(streakpanel);
    // Hidden until it shows something. Layouts skip it as long as it isn't here.
    // REGISTERPANEL(sectordetailpanel);

    // insert them into the real hashtable in sorted order, for convenience later
    foreach (sarray, idx, string, title, titles) {
        htelem e = htFind(tpanels, string, title, none, NULL);
        p        = (Panel*)hteVal(tpanels, object, e);
        htInsert(&self->panels, strref, p->name, object, p);
    }

    htDestroy(&tpanels);
    saDestroy(&titles);

    self->welcomepanel = Panel(welcomepanelCreate(ui));
}

_objfactory_guaranteed MainWin* MainWin_create(SubspaceUI* ui)
{
    MainWin* self;
    self = objInstCreate(MainWin);

    self->ui = ui;
    self->ss = ui->ss;

    objInstInit(self);
    MainWin_registerPanels(self, self->ui);

    return self;
}

_objinit_guaranteed bool MainWin_init(_In_ MainWin* self)
{
    // Autogen begins -----
    htInit(&self->panels, string, object, 16);
    return true;
    // Autogen ends -------
}

static void showSettings(SubspaceUI* ui)
{
    settingswinShow(ui->settingsw);
}

static void playGame(SubspaceUI* ui)
{
    // this shows the page to choose another
    if (!gmgrFindGame(ui->ss->gmgr))
        return;

    // whoever plays is done with choosing features
    WelcomePanel* welcome = objDynCast(WelcomePanel, ui->mainw->welcomepanel);
    if (welcome && welcomepanelActive(welcome))
        welcomepanelFinish(welcome);

    syncbarPlay(ui->mainw->syncbar);
}

static void togglePause(SubspaceUI* ui)
{
    RunTracker* rt = fregGet(RunTracker, ui->ss->freg);

    // same rules as feature enable/disable apply here; can't change it while the game is running
    if (rt && !featureIsLocked(rt)) {
        runtrackerPause(rt, !runtrackerIsPaused(rt));
        mainwinUpdate(ui->mainw);
    }
}

static void toggleStreakMode(SubspaceUI* ui)
{
    streakSetMode(ui->ss, !streakMode(ui->ss));
}

static void updateStreakButton(MainWin* self, RunTracker* rt, GameInst* inst)
{
    Subspace* ss = self->ss;
    bool show    = fregIsEnabled(ss->freg, _S"Streaks");
    cxuiWidgetSetVisible(self->streakbtn->canvas, show);
    if (!show)
        return;

    bool on      = streakMode(ss);
    bool playing = false;
    RunInfo* run = inst ? ginstRun(inst) : NULL;
    string tip   = 0;
    if (run && runinfoIsRecording(run)) {
        string category = 0;
        streakCategory(&category, ss);
        withReadLock (&run->lock) {
            playing = strEqi(run->category, category);
        }
        strDestroy(&category);
    }
    objRelease(&run);

    strref img = _S"streakbar-off", hover = _S"streakbar-off-hover";
    int32 ship = streakOnDeck(ss);
    if (playing) {
        img = hover = on ? _S"streakbar-playing" : _S"streakbar-playing-off";
        strDup(&tip, langGet(ss, on ? _S"streakbar_playing" : _S"streakbar_playing_off"));
    } else if (!on) {
        strDup(&tip, langGet(ss, _S"streakbar_off"));
    } else {
        bool paused = rt && runtrackerIsPaused(rt);
        img         = paused ? _S"streakbar-paused" : _S"streakbar";
        hover       = paused ? _S"streakbar-paused" : _S"streakbar-hover";
        if (!paused && ship >= 0)
            strFormat(&tip,
                      langGet(ss, _S"streakbar_on_ship"),
                      stvar(strref, (strref)streakShips[ship].label));
        else
            strDup(&tip, langGet(ss, paused ? _S"streakbar_paused" : _S"streakbar_on"));
    }
    imagebuttonSetImages(self->streakbtn, img, hover, img);
    cxuiWidgetSetTip(self->streakbtn->canvas, tip);
    strDestroy(&tip);
}

static void updateShareButton(MainWin* self, bool copied)
{
    if (copied)
        imagebuttonSetImages(self->sharebtn, _S"share-done", _S"share-done", _S"share-done");
    else
        imagebuttonSetImages(self->sharebtn, _S"share", _S"share-hover", _S"share-disabled");
    cxuiWidgetSetTip(self->sharebtn->canvas,
                     langGet(self->ss, copied ? _S"share_done" : _S"share_tip"));
}

static CxUiResult onShareTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    updateShareButton(stvlNextPtr(cvars), false);
    return CXUI_Handled;
}

static void shareRun(SubspaceUI* ui)
{
    MainWin* self = ui->mainw;
    if (summaryImageCopy(ui)) {
        updateShareButton(self, true);
        cxuiTimerStart(self->sharetimer);
    } else {
        msgBox(ui->ss, &(CxUiMessageBoxDesc){ .parent = self->win,
                                              .title  = langGet(ui->ss, _S"subspace_title"),
                                              .text   = langGet(ui->ss, _S"share_failed"),
                                              .kind   = CXUI_MB_Error });
    }
}

static void showMainMenu(SubspaceUI* ui)
{
    mainwinShowMenu(ui->mainw);
}

static void checkLayout(MainWin* self)
{
    if (self->layoutDirty) {
        self->layoutDirty = false;
        mainwinSaveLayout(self);
    }
}

static CxUiResult onClose(stvlist* cvars, CxUiCloseEvent* ev)
{
    MainWin* self = stvlNextPtr(cvars);
    bool quit     = true;
    checkLayout(self);

    // check if a recorded run is in progress
    GameInst* inst = subspaceGame(self->ss);
    RunInfo* run   = inst ? ginstRun(inst) : NULL;
    if (run && runinfoIsRecording(run))
        quit = confirmQuit(self->ss);
    objRelease(&run);
    objRelease(&inst);

    if (!quit)
        return CXUI_Handled;

    self->ss->exit = true;
    eventSignal(&self->ss->notify);
    return CXUI_Default;
}

static CxUiResult onShowState(stvlist* cvars, CxUiShowStateEvent* ev)
{
    MainWin* self   = stvlNextPtr(cvars);
    self->showstate = ev->state;
    return CXUI_Default;
}

static CxUiResult onResize(stvlist* cvars, CxUiResizeEvent* ev)
{
    MainWin* self = stvlNextPtr(cvars);
    CxUiPlacement place;
    CxUiSize size;

    // don't save the size of a maximized window
    if (self->showstate != CXUI_WINDOW_Normal ||
        (cxuiWindowPlacement(self->win, &place) && place.state != CXUI_WINDOW_Normal))
        return CXUI_Default;

    if (cxuiWindowSize(self->win, &size) && size.w > 0 && size.h > 0 &&
        (size.w != self->size.w || size.h != self->size.h)) {
        self->size = size;
        mainwinSetLayoutDirty(self);
    }

    return CXUI_Default;
}

static CxUiResult onTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    checkLayout(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static void onLayoutChanged(void* ctx)
{
    mainwinSetLayoutDirty((MainWin*)ctx);
}

static void addButton(MainWin* self, CxUiBox* sidebar, ImageButton** out, strref tip,
                      uiActionFn action)
{
    *out = imagebuttonCreate(self->ui, langGet(self->ss, tip), action);
    cxuiContainerAppend(sidebar, (*out)->canvas);
}

bool MainWin_make(_In_ MainWin* self)
{
    SSDNode* sets = self->ss->settings;

    self->dock = dockCreate(self, showLayoutMenu, onLayoutChanged);
    foreach (hashtable, hti, self->panels) {
        Panel* p = objDynCast(Panel, htiVal(object, hti));
        if (p) {
            panelMake(p);
            dockAddPage(self->dock, p->name, p->title, p->h);
        }
    }
    panelMake(self->welcomepanel);
    mainwinLoadLayout(self);

    CxUiBox* sidebar = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V,
                                                     .margin = { 3, 4, 3, 4 },
                                                     .gap    = 4 });
    addButton(self, sidebar, &self->menubtn, _S"hamburger_tip", showMainMenu);
    imagebuttonSetImages(self->menubtn, _S"hamburger", _S"hamburger-hover", _S"hamburger");
    addButton(self, sidebar, &self->playbtn, _S"play_tip", playGame);
    imagebuttonSetImages(self->playbtn, _S"play", _S"play-hover", _S"play-disabled");
    addButton(self, sidebar, &self->settingsbtn, _S"settings_tip", showSettings);
    imagebuttonSetImages(self->settingsbtn, _S"settings", _S"settings-hover", _S"settings");
    addButton(self, sidebar, &self->runtrackerbtn, _S"runtracker_ready", togglePause);
    cxuiWidgetSetVisible(self->runtrackerbtn->canvas, false);
    addButton(self, sidebar, &self->streakbtn, _S"streakbar_off", toggleStreakMode);
    cxuiWidgetSetVisible(self->streakbtn->canvas, false);
    addButton(self, sidebar, &self->sharebtn, _S"share_tip", shareRun);
    updateShareButton(self, false);
    self->sharetimer = cxuiTimerCreate(timeS(2), CXUI_Timer_OneShot, onShareTimer, stvar(ptr, self));

    CxUiPanel* line = cxuiPanelCreate(&(CxUiPanelDesc){ .bg = colorBorder });
    cxuiWidgetSetNaturalSize(line, cxuiLen(1), cxuiLen(1));
    cxuiWidgetSetExpand(line, CXUI_EXPAND_V);
    CxUiWidget* space = CxUiWidget(cxuiSpaceCreate(cxuiLen(2), cxuiLen(1)));

    self->zbox = cxuiZBoxCreate(NULL);
    cxuiWidgetSetExpand(self->zbox, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->zbox, self->welcomepanel->h);
    cxuiContainerAppend(self->zbox, self->dock->box);

    self->updatebar  = updatebarCreate(self);
    self->folderbar  = folderbarCreate(self);
    self->restorebar = restorebarCreate(self);
    self->syncbar    = syncbarCreate(self);
    CxUiBox* main    = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V });
    cxuiWidgetSetExpand(main, CXUI_EXPAND_Both);
    cxuiContainerAppend(main, self->updatebar->h);
    cxuiContainerAppend(main, self->folderbar->h);
    cxuiContainerAppend(main, self->restorebar->h);
    cxuiContainerAppend(main, self->syncbar->h);
    cxuiContainerAppend(main, self->zbox);

    CxUiBox* content = cxuiBoxCreate(NULL);
    cxuiWidgetSetExpand(content, CXUI_EXPAND_Both);
    cxuiContainerAppend(content, sidebar);
    cxuiContainerAppend(content, line);
    cxuiContainerAppend(content, space);
    cxuiContainerAppend(content, main);

    self->size.w = ssdVal(int32, sets, _S"ui/size/width", MAINWIN_DEFAULT_WIDTH);
    self->size.h = ssdVal(int32, sets, _S"ui/size/height", MAINWIN_DEFAULT_HEIGHT);
    self->win    = cxuiWindowCreate(&(CxUiWindowDesc){ .title   = langGet(self->ss, _S"subspace_title"),
                                                       .size    = self->size,
                                                       .sizing  = CXUI_SIZE_Start,
                                                       .minSize = { 484, 261 },
                                                       .flags   = CXUI_WINDOW_Shrink,
                                                       .theme   = CXUI_Theme_Light });
    cxuiContainerAppend(self->win, content);
    cxuiOnClose(self->win, onClose, stvar(ptr, self));
    cxuiOnShowState(self->win, onShowState, stvar(ptr, self));
    cxuiOnResize(self->win, onResize, stvar(ptr, self));

    self->timer = cxuiTimerCreate(timeS(10), 0, onTimer, stvar(ptr, self));
    cxuiTimerStart(self->timer);

    objRelease(&sidebar);
    objRelease(&line);
    objRelease(&space);
    objRelease(&main);
    objRelease(&content);
    return true;
}

void MainWin_show(_In_ MainWin* self)
{
    mainwinUpdateAll(self);
    cxuiWindowMoveNear(self->win, CxUiWindowNone, CXUI_NEAR_Center);
    cxuiWindowShow(self->win, CXUI_SHOW_Normal);
}

void MainWin_update(_In_ MainWin* self)
{
    Subspace* ss   = self->ss;
    string tmp     = 0;
    bool pbenabled = false;
    bool haveexe   = ssdStringOut(ss->settings, _S"ftl/exe", &tmp);
    strDestroy(&tmp);

    if (!self->win)
        return;

    WelcomePanel* welcome = objDynCast(WelcomePanel, self->welcomepanel);
    panelUpdate(welcome);
    cxuiZBoxSetActive(self->zbox, welcomepanelActive(welcome) ? 0 : 1);
    updatebarUpdate(self->updatebar);
    folderbarUpdate(self->folderbar);
    restorebarUpdate(self->restorebar);
    syncbarUpdate(self->syncbar);

    GameInst* inst = NULL;
    // update play button state
    if (haveexe) {
        inst = subspaceGame(ss);
        if (inst) {
            GameInstState st = ginstGetState(inst);
            if (st == GI_Init || st == GI_Exited)
                pbenabled = true;
        } else {
            pbenabled = true;
        }
    }
    imagebuttonSetEnabled(self->playbtn, pbenabled);

    // update run tracker button state
    RunTracker* rt = fregGet(RunTracker, ss->freg);
    bool havert    = rt && featureIsEnabled(rt);
    if (havert) {
        RunInfo* run = inst ? ginstRun(inst) : NULL;
        strref img = _S"runtrackerbar", hover = _S"runtrackerbar-hover", tip = _S"runtracker_ready";

        if (run && runinfoIsRecording(run)) {
            img = hover = _S"runtrackerbar-recording";
            tip         = _S"runtracker_recording";
        } else if (runtrackerIsPaused(rt)) {
            img = _S"runtrackerbar-paused";
            // only give hover feedback if feature is unlocked and can be toggled
            hover = featureIsLocked(rt) ? img : _S"runtrackerbar-paused-hover";
            tip   = _S"runtracker_paused";
        }
        imagebuttonSetImages(self->runtrackerbtn, img, hover, img);
        cxuiWidgetSetTip(self->runtrackerbtn->canvas, langGet(ss, tip));
        objRelease(&run);
    }
    cxuiWidgetSetVisible(self->runtrackerbtn->canvas, havert);

    updateStreakButton(self, rt, inst);

    RunInfo* shown = subspaceRun(ss);
    imagebuttonSetEnabled(self->sharebtn, shown != NULL);
    objRelease(&shown);

    objRelease(&inst);
}

void MainWin_updateAll(_In_ MainWin* self)
{
    MainWin_update(self);

    // update all the panels
    foreach (hashtable, hti, self->panels) {
        Panel* panel = (Panel*)htiVal(object, hti);
        panelUpdate(panel);
    }
}

bool MainWin_updatePanel(_In_ MainWin* self, _In_opt_ strref name)
{
    Panel* panel;
    if (htFind(self->panels, strref, name, object, &panel)) {
        panelUpdate(panel);
        objRelease(&panel);
        return true;
    }

    return false;
}

void MainWin_finish(_In_ MainWin* self)
{
    checkLayout(self);
    Panel* notes = NULL;
    if (self->win && htFind(self->panels, strref, _S"notes", object, &notes))
        notespanelSave(objDynCast(NotesPanel, notes));
    objRelease(&notes);
    if (self->timer)
        cxuiTimerStop(self->timer);
    if (self->sharetimer)
        cxuiTimerStop(self->sharetimer);
    if (self->syncbar)
        syncbarFinish(self->syncbar);
    if (self->win)
        cxuiDestroy(self->win);
    objRelease(&self->timer);
    objRelease(&self->sharetimer);
    objRelease(&self->win);
}

void MainWin_destroy(_In_ MainWin* self)
{
    MainWin_finish(self);
    // Autogen begins -----
    objRelease(&self->win);
    objRelease(&self->menubtn);
    objRelease(&self->playbtn);
    objRelease(&self->settingsbtn);
    objRelease(&self->runtrackerbtn);
    objRelease(&self->streakbtn);
    objRelease(&self->sharebtn);
    objRelease(&self->sharetimer);
    objRelease(&self->updatebar);
    objRelease(&self->folderbar);
    objRelease(&self->restorebar);
    objRelease(&self->syncbar);
    objRelease(&self->zbox);
    objRelease(&self->dock);
    objRelease(&self->timer);
    strDestroy(&self->lastPracticeSaveDir);
    htDestroy(&self->panels);
    objRelease(&self->welcomepanel);
    // Autogen ends -------
}

void MainWin_setLayoutDirty(_In_ MainWin* self)
{
    self->layoutDirty = true;
}

// Autogen begins -----
// clang-format off
void MainWin_showMenu(_In_ MainWin* self);
void MainWin_loadLayout(_In_ MainWin* self);
void MainWin_saveLayout(_In_ MainWin* self);
void MainWin_resetLayout(_In_ MainWin* self);
#include "ui/win/mainwin.auto.inc"
// clang-format on
// Autogen ends -------
