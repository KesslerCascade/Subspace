// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/syncbar.h"
// clang-format on
// ==================== Auto-generated section ends ======================

#include <cx/format.h>
#include <cx/taskqueue.h>
#include "backup/restore.h"
#include "backup/syncstate.h"
#include "gamemgr/gamemgr.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"
#include "ui/util/runtext.h"
#include "ui/widget/colors.h"
#include "ui/win/mainwin.h"
#include "ui/win/syncwin.h"

#define SHOW_DELAY timeMS(500)
#define WAIT_LOOK  timeS(3)      // between looks for a file that is on its way

static CxUiResult onTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    SyncBar* self = stvlNextPtr(cvars);
    if (self->state == SYNCBAR_Looking) {
        self->slow = true;
        syncbarUpdate(self);
    } else if (self->state == SYNCBAR_Waiting) {
        syncbarBegin(self, self->look);
    }
    return CXUI_Handled;
}

static void startTimer(SyncBar* self, int64 delay)
{
    objRelease(&self->timer);
    self->timer = cxuiTimerCreate(delay, CXUI_Timer_OneShot, onTimer, stvar(ptr, self));
    cxuiTimerStart(self->timer);
}

// The one that is there when something comes back from the queue, as the window may be another by then
static SyncBar* current(Subspace* ss)
{
    return ss->ui->mainw ? ss->ui->mainw->syncbar : NULL;
}

static bool lookDone(stvlist* cvars, stvlist* args)
{
    SyncBar* self  = current(stvlNextPtr(cvars));
    SyncLook* look = stvlNextObj(cvars, SyncLook);
    // unless the user didn't wait for it
    if (self && self->look == look)
        syncbarOnLook(self, look);
    return true;
}

static bool lookTask(stvlist* cvars, stvlist* args)
{
    Subspace* ss   = stvlNextPtr(cvars);
    SyncLook* look = stvlNextObj(cvars, SyncLook);
    syncLook(ss->backup, look);
    cxuiPost(closureCreate(lookDone, stvar(ptr, ss), stvar(object, look)));
    return true;
}

static bool answerDone(stvlist* cvars, stvlist* args)
{
    SyncBar* self  = current(stvlNextPtr(cvars));
    SyncLook* look = stvlNextObj(cvars, SyncLook);
    int32 outcome  = SYNCED_Failed;
    stvlNext(cvars, int32, &outcome);
    if (self && self->look == look)
        syncbarOnAnswer(self, look, outcome);
    return true;
}

static bool answerTask(stvlist* cvars, stvlist* args)
{
    Subspace* ss   = stvlNextPtr(cvars);
    SyncLook* look = stvlNextObj(cvars, SyncLook);
    int32 choice   = -1;
    stvlNext(cvars, int32, &choice);
    int32 outcome = syncAnswer(ss->backup, look, choice);
    cxuiPost(closureCreate(answerDone, stvar(ptr, ss), stvar(object, look), stvar(int32, outcome)));
    return true;
}

void SyncBar_stop(_In_ SyncBar* self)
{
    if (self->look)
        synclookCancel(self->look);
    objRelease(&self->look);
    objRelease(&self->timer);
    self->state = SYNCBAR_None;
    self->slow  = false;
    syncbarUpdate(self);
}

void SyncBar_launch(_In_ SyncBar* self)
{
    syncbarStop(self);
    gmgrPlay(self->mainw->ss->gmgr, NULL);
}

void SyncBar_begin(_In_ SyncBar* self, SyncLook* last)
{
    Subspace* ss   = self->mainw->ss;
    SyncLook* look = synclookCreate();
    if (last) {
        look->evenplaying = last->evenplaying;
        look->evenlate    = last->evenlate;
        look->evenmisfit  = last->evenmisfit;
    }
    objRelease(&self->look);
    self->look = look;
    // the line stays while it looks again and again
    if (self->state != SYNCBAR_Waiting) {
        self->state = SYNCBAR_Looking;
        startTimer(self, SHOW_DELAY);
    }
    if (!restoreQueue(ss->backup, closureCreate(lookTask, stvar(ptr, ss), stvar(object, look))))
        syncbarLaunch(self);
}

void SyncBar_play(_In_ SyncBar* self)
{
    Subspace* ss = self->mainw->ss;
    if (self->state != SYNCBAR_None)
        return;
    strClear(&self->message);
    if (backupSyncEnabled(ss->backup) && !restorePlaying(ss))
        syncbarBegin(self, SyncLookNone);
    else
        syncbarLaunch(self);
}

// @return The number of the button, from 1
static int32 ask(SyncBar* self, strref text, SyncLook* look, strref first, strref second, strref third)
{
    Subspace* ss = self->mainw->ss;
    string msg = 0, time = 0;
    if (look->time > 0)
        runTextTime(&time, ss, look->time);
    strFormat(&msg, langGet(ss, text), stvar(string, look->name), stvar(string, time));
    self->state = SYNCBAR_Choosing;
    syncbarUpdate(self);
    int32 ret = cxuiMessageBox(&(CxUiMessageBoxDesc){
        .parent       = self->mainw->win,
        .title        = langGet(ss, _S"sync_title"),
        .text         = msg,
        .kind         = CXUI_MB_Question,
        .buttons      = CXUI_MB_Custom,
        .custom       = { langGet(ss, first), langGet(ss, second), third ? langGet(ss, third) : NULL },
        .cancelButton = third ? 3 : 2,
    });
    strDestroy(&msg);
    strDestroy(&time);
    return ret;
}

void SyncBar_answer(_In_ SyncBar* self, int32 choice)
{
    Subspace* ss = self->mainw->ss;
    self->state  = SYNCBAR_Choosing;
    if (!restoreQueue(ss->backup,
                      closureCreate(answerTask, stvar(ptr, ss), stvar(object, self->look), stvar(int32, choice))))
        syncbarStop(self);
}

void SyncBar_onAnswer(_In_ SyncBar* self, SyncLook* look, int32 outcome)
{
    if (outcome != SYNCED_Failed || ask(self, _S"sync_failed", look, _S"sync_play", _S"cancel", NULL) == 1)
        syncbarLaunch(self);
    else
        syncbarStop(self);
}

void SyncBar_onLook(_In_ SyncBar* self, SyncLook* look)
{
    Subspace* ss = self->mainw->ss;
    bool waiting = self->state == SYNCBAR_Waiting;
    string time  = 0;
    int32 choice;

    objAcquire(look);   // the next one may take its place
    switch (look->outcome) {
    case SYNCED_Took:
        runTextTime(&time, ss, look->time);
        strFormat(&self->message, langGet(ss, _S"sync_took"), stvar(string, look->name), stvar(string, time));
        pageLiteral(&self->message);
        syncbarLaunch(self);
        break;
    case SYNCED_NoFolder:
        strDup(&self->message, langGet(ss, _S"sync_nofolder"));
        syncbarLaunch(self);
        break;
    case SYNCED_Playing:
        if (ask(self, _S"sync_playing", look, _S"sync_play", _S"cancel", NULL) == 1) {
            look->evenplaying = true;
            syncbarBegin(self, look);
        } else {
            syncbarStop(self);
        }
        break;
    case SYNCED_Late:
        if (!waiting) {
            choice = ask(self, _S"sync_late", look, _S"sync_wait", _S"sync_play", _S"cancel");
            if (choice == 2) {
                look->evenlate = true;
                syncbarBegin(self, look);
                break;
            } else if (choice != 1) {
                syncbarStop(self);
                break;
            }
        }
        self->state = SYNCBAR_Waiting;
        startTimer(self, WAIT_LOOK);
        syncbarUpdate(self);
        break;
    case SYNCED_Misfit:
        choice = ask(self, _S"sync_misfit", look, _S"sync_misfit_take", _S"sync_misfit_keep", _S"cancel");
        if (choice == 1) {
            look->evenmisfit = true;
            syncbarBegin(self, look);
        } else if (choice == 2) {
            syncbarLaunch(self);
        } else {
            syncbarStop(self);
        }
        break;
    case SYNCED_Choose:
        self->state = SYNCBAR_Choosing;
        syncbarUpdate(self);
        choice = chooseState(ss, look);
        if (choice >= 0)
            syncbarAnswer(self, choice);
        else
            syncbarStop(self);
        break;
    case SYNCED_Failed:
        syncbarOnAnswer(self, look, SYNCED_Failed);
        break;
    default:
        syncbarLaunch(self);
    }
    objRelease(&look);
    strDestroy(&time);
}

static CxUiResult onYes(stvlist* cvars, CxUiActivateEvent* ev)
{
    SyncBar* self = stvlNextPtr(cvars);
    if (self->state == SYNCBAR_None) {
        // it was read
        strClear(&self->message);
        syncbarUpdate(self);
    } else if (self->look && synclookCancel(self->look)) {
        // otherwise it's just being taken, which is over in a moment
        syncbarLaunch(self);
    }
    return CXUI_Handled;
}

static CxUiResult onNo(stvlist* cvars, CxUiActivateEvent* ev)
{
    SyncBar* self = stvlNextPtr(cvars);
    syncbarStop(self);
    return CXUI_Handled;
}

_objfactory_guaranteed SyncBar* SyncBar_create(MainWin* mainw)
{
    SyncBar* self;
    self = objInstCreate(SyncBar);

    self->mainw = mainw;

    objInstInit(self);

    self->h = cxuiPanelCreate(&(CxUiPanelDesc){ .margin = { 10, 5, 6, 5 },
                                                .gap    = 8,
                                                .align  = { CXUI_ALIGN_Start, CXUI_ALIGN_Center },
                                                .bg     = colorTabStrip });
    cxuiWidgetSetExpand(self->h, CXUI_EXPAND_H);
    cxuiWidgetSetVisible(self->h, false);

    self->text = pageText(self->h, _S"", 0);
    cxuiLabelSetColor(self->text, colorText);
    self->yes = pageButton(self->h, _S"", onYes, self);
    self->no  = pageButton(self->h, langGet(mainw->ss, _S"cancel"), onNo, self);
    return self;
}

void SyncBar_update(_In_ SyncBar* self)
{
    Subspace* ss = self->mainw->ss;
    strref text  = NULL;
    bool looking = false;
    if (self->state == SYNCBAR_Looking && self->slow) {
        text    = langGet(ss, _S"sync_looking");
        looking = true;
    } else if (self->state == SYNCBAR_Waiting) {
        text    = langGet(ss, _S"sync_waiting");
        looking = true;
    } else if (self->state == SYNCBAR_None) {
        text = self->message;
    }
    cxuiLabelSetText(self->text, text);
    cxuiButtonSetTitle(self->yes, langGet(ss, looking ? _S"sync_play" : _S"ok"));
    cxuiWidgetSetVisible(self->no, looking);
    cxuiWidgetSetVisible(self->h, !strEmpty(text));
}

void SyncBar_finish(_In_ SyncBar* self)
{
    if (self->look)
        synclookCancel(self->look);
    objRelease(&self->look);
    objRelease(&self->timer);
}

void SyncBar_destroy(_In_ SyncBar* self)
{
    // Autogen begins -----
    objRelease(&self->h);
    objRelease(&self->timer);
    objRelease(&self->look);
    strDestroy(&self->message);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/win/syncbar.auto.inc"
// clang-format on
// Autogen ends -------
