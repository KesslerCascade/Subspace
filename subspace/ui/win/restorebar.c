// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/restorebar.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/taskqueue.h>
#include "backup/restore.h"
#include "gamemgr/gamemgr.h"
#include "ui/page/pageform.h"
#include "ui/panel/welcome/welcomepanel.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"
#include "ui/win/mainwin.h"

static bool restoreDone(stvlist* cvars, stvlist* args)
{
    static const strref messages[] = {
        [RESTORE_Done]    = _S"lostrun_done",
        [RESTORE_Playing] = _S"restore_playing",
        [RESTORE_NoSaves] = _S"restore_nosaves",
        [RESTORE_Damaged] = _S"restore_damaged",
        [RESTORE_NotKept] = _S"restore_notkept",
        [RESTORE_Failed]  = _S"restore_failed",
    };
    Subspace* ss = stvlNextPtr(cvars);
    int32 result = RESTORE_Failed;
    stvlNext(cvars, int32, &result);
    if (!ss->ui->mainw)   // it's shutting down
        return false;

    RestoreBar* self = ss->ui->mainw->restorebar;
    self->restoring  = false;
    self->message    = messages[result];
    restorebarUpdate(self);
    return true;
}

static bool restoreTask(stvlist* cvars, stvlist* args)
{
    Subspace* ss       = stvlNextPtr(cvars);
    BackupState* state = stvlNextObj(cvars, BackupState);
    int32 result       = restoreState(ss->backup, state, false, true);
    cxuiPost(closureCreate(restoreDone, stvar(ptr, ss), stvar(int32, result)));
    return true;
}

static CxUiResult onYes(stvlist* cvars, CxUiActivateEvent* ev)
{
    RestoreBar* self = stvlNextPtr(cvars);
    Subspace* ss     = self->mainw->ss;
    bool crashed;

    if (self->message) {
        // it was read
        self->message = NULL;
    } else {
        BackupState* state = backupLost(ss->backup, &crashed);
        if (state)
            self->restoring = restoreQueue(ss->backup,
                                           closureCreate(restoreTask, stvar(ptr, ss), stvar(object, state)));
        objRelease(&state);
    }
    restorebarUpdate(self);
    return CXUI_Handled;
}

static CxUiResult onNo(stvlist* cvars, CxUiActivateEvent* ev)
{
    RestoreBar* self = stvlNextPtr(cvars);
    backupForgetLost(self->mainw->ss->backup);
    return CXUI_Handled;
}

_objfactory_guaranteed RestoreBar* RestoreBar_create(MainWin* mainw)
{
    RestoreBar* self;
    self = objInstCreate(RestoreBar);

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
    self->no  = pageButton(self->h, langGet(mainw->ss, _S"lostrun_no"), onNo, self);
    return self;
}

void RestoreBar_update(_In_ RestoreBar* self)
{
    Subspace* ss          = self->mainw->ss;
    WelcomePanel* welcome = objDynCast(WelcomePanel, self->mainw->welcomepanel);
    bool crashed          = false;
    BackupState* state    = ss->backup ? backupLost(ss->backup, &crashed) : NULL;
    bool playing          = gmgrIsPlaying(ss->gmgr);
    string text           = 0;

    // this is no news anymore once FTL has the run
    if (playing && self->message)
        self->message = NULL;
    bool offer = state && !playing && !self->message && !self->restoring;

    if (self->message)
        strDup(&text, langGet(ss, self->message));
    else if (self->restoring)
        strDup(&text, langGet(ss, _S"restore_restoring"));
    else if (offer)
        strFormat(&text,
                  langGet(ss, crashed ? _S"lostrun_crash" : _S"lostrun_gone"),
                  stvar(string, state->shipname),
                  stvar(int32, state->beacons));

    pageLiteral(&text);
    cxuiLabelSetText(self->text, text);
    cxuiButtonSetTitle(self->yes, langGet(ss, self->message ? _S"ok" : _S"lostrun_yes"));
    cxuiWidgetSetVisible(self->yes, self->message || offer);
    cxuiWidgetSetVisible(self->no, offer);
    cxuiWidgetSetVisible(self->h, !strEmpty(text) && !welcomepanelActive(welcome));
    strDestroy(&text);
    objRelease(&state);
}

void RestoreBar_destroy(_In_ RestoreBar* self)
{
    // Autogen begins -----
    objRelease(&self->h);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/win/restorebar.auto.inc"
// clang-format on
// Autogen ends -------
