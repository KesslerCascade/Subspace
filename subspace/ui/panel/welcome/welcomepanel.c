// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/welcome/welcomepanel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/closure.h>
#include <cx/format.h>
#include "feature/featureregistry.h"
#include "gamemgr/gamefinder.h"
#include "gamemgr/gamemgr.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"
#include "ui/widget/uitext.h"
#include "ui/win/importdialog.h"
#include "ui/win/mainwin.h"
#include "update/updater.h"

#define SETTING_ACTIVE _S"ui/firstrun"

enum { STEP_Game, STEP_Features, STEP_Updates };

_objfactory_guaranteed WelcomePanel* WelcomePanel_create(SubspaceUI* ui)
{
    WelcomePanel* self;
    self = objInstCreate(WelcomePanel);

    self->ui   = ui;
    self->ss   = ui->ss;
    self->name = _S"welcome";

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool WelcomePanel_init(_In_ WelcomePanel* self)
{
    // Autogen begins -----
    saInit(&self->games, object, 1);
    saInit(&self->features, object, 1);
    return true;
    // Autogen ends -------
}

static bool haveGame(WelcomePanel* self)
{
    string exe = 0;
    ssdStringOut(self->ss->settings, _S"ftl/exe", &exe);
    bool ret = !strEmpty(exe);
    strDestroy(&exe);
    return ret;
}

static bool firstRun(WelcomePanel* self)
{
    return !haveGame(self) || ssdVal(bool, self->ss->settings, SETTING_ACTIVE, false);
}

static int32 getProblem(WelcomePanel* self)
{
    return atomicLoad(int32, &self->ss->gmgr->problem, Acquire);
}

bool WelcomePanel_active(_In_ WelcomePanel* self)
{
    return firstRun(self) || getProblem(self) != GP_None;
}

/* ---------- Finding FTL ---------- */

static GameCard* chosenGame(WelcomePanel* self)
{
    foreach (sarray, idx, GameCard*, card, self->games) {
        if (card->chosen)
            return card;
    }
    return NULL;
}

static void choose(WelcomePanel* self, GameCard* chosen)
{
    foreach (sarray, idx, GameCard*, card, self->games) {
        gamecardSetChosen(card, card == chosen);
    }
}

static void refreshGames(WelcomePanel* self)
{
    // the first of those that work best, until the user picks one
    if (!self->picked) {
        GameCard* best = NULL;
        foreach (sarray, idx, GameCard*, card, self->games) {
            if (gamecardUsable(card) && (!best || (strEq(card->compat, _S"full") &&
                                                   !strEq(best->compat, _S"full"))))
                best = card;
        }
        choose(self, best);
    }

    GameCard* chosen = chosenGame(self);
    cxuiWidgetSetEnabled(self->next, chosen && gamecardUsable(chosen));

    strref text = _S"welcome_found";
    if (saSize(self->games) == 0)
        text = self->searching ? _S"welcome_searching" : _S"welcome_notfound";
    string status = 0;
    strFormat(&status, langGet(self->ss, text), stvar(strref, FTL_FILENAME));
    cxuiLabelSetText(self->status, status);
    strDestroy(&status);
}

GameCard* WelcomePanel_addGame(_In_ WelcomePanel* self, _In_opt_ strref exe, _In_opt_ strref store)
{
    foreach (sarray, idx, GameCard*, card, self->games) {
        if (strEqi(card->exe, exe)) {
            if (strEmpty(card->store))
                strDup(&card->store, store);
            return card;
        }
    }

    GameCard* ret = gamecardCreate(self, exe, store);
    cxuiContainerAppend(self->gamelist, ret->canvas);
    saPush(&self->games, object, ret);

    if (!gmgrProbe(self->ss->gmgr, exe, &ret->inst))
        objRelease(&ret->inst);
    if (!ret->inst)
        gamecardCheck(ret);

    GameCard* card = ret;
    objRelease(&ret);   // the list has it
    return card;
}

void WelcomePanel_pick(_In_ WelcomePanel* self, GameCard* card)
{
    self->picked = true;
    choose(self, card);
    refreshGames(self);
}

static bool searchTask(stvlist* cvars, stvlist* args)
{
    SubspaceUI* ui = stvlNextObj(cvars, SubspaceUI);
    if (!ui)
        return false;

    sa_string exes, stores;
    saInit(&exes, string, 4);
    saInit(&stores, string, 4);
    gameFind(&exes, &stores);
    ssuiNotify(ui, _S"Games_Found", stvar(sarray, exes), stvar(sarray, stores));
    saDestroy(&exes);
    saDestroy(&stores);
    return true;
}

static void startSearch(WelcomePanel* self)
{
    self->searched = self->searching = true;
    tqCall(self->ss->workq, closureCreate(searchTask, stvar(object, self->ui)));

    // coming back to this, the one from last time may not be in any of the usual places
    if (haveGame(self) && self->problem != GP_Missing) {
        string exe = 0;
        ssdStringOut(self->ss->settings, _S"ftl/exe", &exe);
        GameCard* card = welcomepanelAddGame(self, exe, NULL);
        if (self->problem == GP_None)
            welcomepanelPick(self, card);
        strDestroy(&exe);
    }
    refreshGames(self);
}

void WelcomePanel_onFound(_In_ WelcomePanel* self, _In_opt_ strref event, stvlist* params)
{
    if (!self->h)
        return;

    stvar *exes = NULL, *stores = NULL;
    if (params->count >= 2) {
        exes   = &params->vars[0];
        stores = &params->vars[1];
    }
    if (exes && stvarIs(exes, sarray) && stvarIs(stores, sarray)) {
        sa_string* e = (sa_string*)&exes->data.st_sarray;
        sa_string* s = (sa_string*)&stores->data.st_sarray;
        for (int i = 0; i < saSize(*e) && i < saSize(*s); i++) {
            welcomepanelAddGame(self, e->a[i], s->a[i]);
        }
    }
    self->searching = false;
    refreshGames(self);
}

void WelcomePanel_onProbe(_In_ WelcomePanel* self, _In_opt_ strref event, stvlist* params)
{
    GameInst* inst = stvlNextObj(params, GameInst);
    if (!inst || !self->h)
        return;

    foreach (sarray, idx, GameCard*, card, self->games) {
        if (card->inst == inst)
            gamecardCheck(card);
    }
    refreshGames(self);
}

// Another copy was chosen in the settings window
void WelcomePanel_onValidate(_In_ WelcomePanel* self, _In_opt_ strref event, stvlist* params)
{
    GameInst* inst = stvlNextObj(params, GameInst);
    if (!inst || !self->h || !welcomepanelActive(self) || ginstGetState(inst) != GI_Validated)
        return;

    welcomepanelPick(self, welcomepanelAddGame(self, inst->exepath, NULL));
}

// Starting FTL is a way to say where it is
static CxUiResult onTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    string exe         = 0;

    if (self->step == STEP_Game && gameFindRunning(&exe) && !strEqi(exe, self->running)) {
        strDup(&self->running, exe);
        welcomepanelPick(self, welcomepanelAddGame(self, exe, NULL));
    }
    strDestroy(&exe);
    return CXUI_Handled;
}

static CxUiResult onBrowse(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    string path        = 0;

    CxUiFileFilter filter = { langGet(self->ss, _S"exe_files"), FTL_FILTER };
    if (cxuiFileDialog(&(CxUiFileDialogDesc){ .parent   = self->ui->mainw->win,
                                              .title    = langGet(self->ss, _S"ftl_browse_title"),
                                              .filters  = &filter,
                                              .nfilters = 1 },
                       &path) != CXUI_FILE_Cancelled) {
        pathNormalize(&path);
        welcomepanelPick(self, welcomepanelAddGame(self, path, NULL));
    }
    strDestroy(&path);
    return CXUI_Handled;
}

static CxUiResult onImport(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    importFrom(self->ss, self->ui->mainw->win, true);
    return CXUI_Handled;
}

/* ---------- Steps ---------- */

static bool chooseTask(stvlist* cvars, stvlist* args)
{
    GameInst* inst = stvlNextObj(cvars, GameInst);
    if (!inst)
        return false;

    ginstChoose(inst);
    return true;
}

static CxUiResult onNext(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    GameCard* card     = chosenGame(self);

    if (card && gamecardUsable(card)) {
        // this reads FTL's data, which takes a moment
        tqCall(self->ss->workq, closureCreate(chooseTask, stvar(object, card->inst)));
        // otherwise this goes away once it's chosen
        if (firstRun(self))
            welcomepanelShowStep(self, STEP_Features);
        else
            cxuiWidgetSetEnabled(self->next, false);
    }
    return CXUI_Handled;
}

static CxUiResult onBack(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    welcomepanelShowStep(self, STEP_Game);
    return CXUI_Handled;
}

static CxUiResult onDismiss(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    gmgrSetProblem(self->ss->gmgr, GP_None);
    return CXUI_Handled;
}

static bool askUpdates(WelcomePanel* self)
{
    UpdateStatus st;
    updaterGetStatus(self->ss->updater, &st);
    bool ret = st.ask;
    updateStatusDestroy(&st);
    return ret;
}

static CxUiResult onFinish(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    if (askUpdates(self))
        welcomepanelShowStep(self, STEP_Updates);
    else
        welcomepanelFinish(self);
    return CXUI_Handled;
}

static CxUiResult onUpdatesBack(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    welcomepanelShowStep(self, STEP_Features);
    return CXUI_Handled;
}

static CxUiResult onUpdatesNo(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    updaterAllow(self->ss->updater, false);
    welcomepanelFinish(self);
    return CXUI_Handled;
}

static CxUiResult onUpdatesYes(stvlist* cvars, CxUiActivateEvent* ev)
{
    WelcomePanel* self = stvlNextPtr(cvars);
    updaterAllow(self->ss->updater, true);
    welcomepanelFinish(self);
    return CXUI_Handled;
}

// Fills in what the first step says, and looks for FTL anew
static void beginGameStep(WelcomePanel* self)
{
    Subspace* ss   = self->ss;
    strref title   = _S"welcome", subtitle = _S"welcomesubheader";
    bool first     = firstRun(self);
    if (self->problem == GP_Missing) {
        title    = _S"welcome_missing";
        subtitle = _S"welcome_missing_text";
    } else if (self->problem == GP_Incompat) {
        title    = _S"welcome_changed";
        subtitle = _S"welcome_changed_text";
    }

    string exe = 0, text = 0;
    ssdStringOut(ss->settings, _S"ftl/exe", &exe);
    pathToPlatform(&exe, exe);
    strFormat(&text, langGet(ss, subtitle), stvar(string, exe));
    cxuiLabelSetText(self->headline, langGet(ss, title));
    cxuiLabelSetText(self->subtitle, text);
    cxuiLabelSetText(self->prompt,
                     langGet(ss, self->problem ? _S"welcome_choose" : _S"welcomefirst"));
    cxuiButtonSetTitle(self->next, langGet(ss, first ? _S"welcome_next" : _S"welcome_use"));
    cxuiWidgetSetVisible(self->dismiss, !first);
    cxuiWidgetSetVisible(self->import, first);
    strDestroy(&exe);
    strDestroy(&text);

    saClear(&self->games);
    strClear(&self->running);
    self->picked = self->searched = false;
}

void WelcomePanel_showStep(_In_ WelcomePanel* self, int32 step)
{
    self->step = step;
    cxuiZBoxSetActive(self->steps, step);
    if (step == STEP_Game && !self->searched)
        startSearch(self);
    if (step == STEP_Features)
        cxuiButtonSetTitle(self->finish,
                           langGet(self->ss,
                                   askUpdates(self) ? _S"welcome_next" : _S"welcome_finish"));
}

void WelcomePanel_finish(_In_ WelcomePanel* self)
{
    ssdRemove(self->ss->settings, SETTING_ACTIVE);
    mainwinUpdate(self->ui->mainw);
}

/* ---------- Layout ---------- */

static CxUiLabel* heading(CxUiBox* box, strref text, float32 size, bool bold)
{
    CxUiLabel* label = pageText(box, text, 0);
    cxuiLabelSetColor(label, colorText);
    cxuiWidgetSetFont(label,
                      &(CxUiFontDesc){ .faces = UI_FONT_SANS,
                                       .size  = size,
                                       .flags = bold ? CXUI_FONT_Bold : 0 });
    return label;
}

static CxUiBox* stepColumn(WelcomePanel* self)
{
    CxUiBox* box = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 14, 18, 14, 14 }, .gap = 10 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(self->steps, box);

    CxUiBox* ret = box;
    objRelease(&box);   // the zbox has it
    return ret;
}

static CxUiScrollBox* cardList(CxUiBox* box)
{
    CxUiScrollBox* list = cxuiScrollBoxCreate(
        &(CxUiScrollBoxDesc){ .orient = CXUI_ORIENT_V, .scroll = CXUI_EXPAND_V, .gap = 7 });
    cxuiWidgetSetExpand(list, CXUI_EXPAND_Both);
    cxuiContainerAppend(box, list);

    CxUiScrollBox* ret = list;
    objRelease(&list);
    return ret;
}

static void makeGameStep(WelcomePanel* self)
{
    Subspace* ss = self->ss;
    CxUiBox* box = stepColumn(self);

    // these say something else when the page comes back
    self->headline    = heading(box, langGet(ss, _S"welcome"), 14, true);
    self->subtitle = heading(box, langGet(ss, _S"welcomesubheader"), 10, false);
    pageSpace(box, 1, 6);
    self->prompt   = heading(box, langGet(ss, _S"welcomefirst"), 12, true);
    self->status   = heading(box, langGet(ss, _S"welcome_searching"), 10, false);
    self->gamelist = cardList(box);

    CxUiBox* buttons = pageRow(box, 6);
    pageWinButton(buttons, langGet(ss, _S"settings_ftl_browse"), onBrowse, self);
    self->import = pageWinButton(buttons, langGet(ss, _S"welcome_import"), onImport, self);
    cxuiWidgetSetTip(self->import, langGet(ss, _S"welcome_import_tip"));
    pageFill(buttons);
    self->dismiss = pageWinButton(buttons, langGet(ss, _S"welcome_dismiss"), onDismiss, self);
    self->next    = pageWinButton(buttons, langGet(ss, _S"welcome_next"), onNext, self);
    cxuiWidgetSetEnabled(self->next, false);
}

static void makeFeatureStep(WelcomePanel* self)
{
    Subspace* ss = self->ss;
    CxUiBox* box = stepColumn(self);

    heading(box, langGet(ss, _S"welcome_features"), 12, true);
    heading(box, langGet(ss, _S"welcome_features_text"), 10, false);

    CxUiScrollBox* list = cardList(box);
    foreach (hashtable, hti, ss->freg->features) {
        FeatureCard* card = featurecardCreate(self->ui,
                                              (SubspaceFeature*)htiVal(object, hti),
                                              &cardDark);
        cxuiContainerAppend(list, card->canvas);
        saPushC(&self->features, object, &card);
    }

    CxUiBox* buttons = pageRow(box, 6);
    pageWinButton(buttons, langGet(ss, _S"welcome_back"), onBack, self);
    pageFill(buttons);
    self->finish = pageWinButton(buttons, langGet(ss, _S"welcome_finish"), onFinish, self);
}

static void makeUpdateStep(WelcomePanel* self)
{
    Subspace* ss = self->ss;
    CxUiBox* box = stepColumn(self);

    heading(box, langGet(ss, _S"welcome_updates"), 12, true);
    heading(box, langGet(ss, _S"welcome_updates_text"), 10, false);
    pageFill(box);

    CxUiBox* buttons = pageRow(box, 6);
    pageWinButton(buttons, langGet(ss, _S"welcome_back"), onUpdatesBack, self);
    pageFill(buttons);
    pageWinButton(buttons, langGet(ss, _S"welcome_updates_no"), onUpdatesNo, self);
    pageWinButton(buttons, langGet(ss, _S"welcome_updates_yes"), onUpdatesYes, self);
}

extern bool Panel_make(_In_ Panel* self);   // parent
#define parent_make() Panel_make((Panel*)(self))
bool WelcomePanel_make(_In_ WelcomePanel* self)
{
    CxUiPanel* panel = cxuiPanelCreate(&(CxUiPanelDesc){ .bg = colorPanel });
    cxuiWidgetSetExpand(panel, CXUI_EXPAND_Both);
    self->h = CxUiWidget(panel);

    CxUiZBox* steps = cxuiZBoxCreate(NULL);
    cxuiWidgetSetExpand(steps, CXUI_EXPAND_Both);
    cxuiContainerAppend(panel, steps);
    self->steps = steps;
    objRelease(&steps);

    makeGameStep(self);
    makeFeatureStep(self);
    makeUpdateStep(self);

    self->timer = cxuiTimerCreate(timeS(2), 0, onTimer, stvar(ptr, self));
    ssuiListen(self->ui, self, (uiNotifyCallback)WelcomePanel_onFound, _S"Games_Found");
    ssuiListen(self->ui, self, (uiNotifyCallback)WelcomePanel_onProbe, _S"Probe_Finish");
    ssuiListen(self->ui, self, (uiNotifyCallback)WelcomePanel_onValidate, _S"Validate_Finish");

    return parent_make();
}

extern bool Panel_update(_In_ Panel* self);   // parent
#define parent_update() Panel_update((Panel*)(self))
bool WelcomePanel_update(_In_ WelcomePanel* self)
{
    if (!welcomepanelActive(self)) {
        cxuiTimerStop(self->timer);
        return true;
    }

    int32 problem = getProblem(self);
    if (!cxuiTimerIsRunning(self->timer) || problem != self->problem) {
        // it stays until the user is done, also when Subspace is closed before that
        if (!haveGame(self))
            ssdSet(self->ss->settings, SETTING_ACTIVE, true, stvar(bool, true));
        self->problem = problem;
        cxuiTimerStart(self->timer);
        beginGameStep(self);
        welcomepanelShowStep(self, haveGame(self) && !problem ? STEP_Features : STEP_Game);
    }

    foreach (sarray, idx, FeatureCard*, card, self->features) {
        featurecardUpdate(card);
    }
    return parent_update();
}

void WelcomePanel_destroy(_In_ WelcomePanel* self)
{
    if (self->timer)
        cxuiTimerStop(self->timer);
    // Autogen begins -----
    saDestroy(&self->games);
    saDestroy(&self->features);
    objRelease(&self->timer);
    strDestroy(&self->running);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/welcome/welcomepanel.auto.inc"
// clang-format on
// Autogen ends -------
