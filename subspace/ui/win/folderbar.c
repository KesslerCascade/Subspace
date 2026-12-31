// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/folderbar.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include <cx/taskqueue.h>
#include "backup/restore.h"
#include "gamemgr/gamemgr.h"
#include "ui/page/pageform.h"
#include "ui/panel/welcome/welcomepanel.h"
#include "ui/subspaceui.h"
#include "ui/util/msgbox.h"
#include "ui/widget/colors.h"
#include "ui/win/mainwin.h"
#include "util/syncfolder.h"

#define GUIDE_URL _S"https://kesslercascade.github.io/Subspace/sync-troubleshooting.html#move"

// Whether the user has seen it
#define SETTING_SEEN      _S"ui/syncfolder/subspace"
#define SETTING_SEENSAVES _S"ui/syncfolder/saves"

enum FolderBarTopic { TOPIC_None, TOPIC_Subspace, TOPIC_Saves };

// The one that is there when something comes back, as the window may be another by then
static FolderBar* current(Subspace* ss)
{
    return ss->ui->mainw ? ss->ui->mainw->folderbar : NULL;
}

static int32 topic(FolderBar* self)
{
    SSDNode* settings = self->mainw->ss->settings;
    if (!strEmpty(self->service) && !ssdVal(bool, settings, SETTING_SEEN, false))
        return TOPIC_Subspace;
    if (!strEmpty(self->savesservice) && !ssdVal(bool, settings, SETTING_SEENSAVES, false))
        return TOPIC_Saves;
    return TOPIC_None;
}

/* ---------- Looking ---------- */

static bool lookDone(stvlist* cvars, stvlist* args)
{
    FolderBar* self = current(stvlNextPtr(cvars));
    string service = 0, savesservice = 0;   // the closure has them
    if (!self || !stvlNext(cvars, string, &service) || !stvlNext(cvars, string, &savesservice))
        return false;
    strDup(&self->service, service);
    strDup(&self->savesservice, savesservice);
    folderbarUpdate(self);
    return true;
}

// A folder may be on a drive that takes a while to answer
static bool lookTask(stvlist* cvars, stvlist* args)
{
    Subspace* ss = stvlNextPtr(cvars);
    string saves = 0;   // the closure has it
    string service = 0, savesservice = 0;
    stvlNext(cvars, string, &saves);
    if (syncFolderFind(&service, ss->basedir))
        logFmt(Info, _S"Subspace is in a folder of ${string}", stvar(string, service));
    // one that is in ours goes along with it
    if (!pathIsInside(saves, ss->basedir) && syncFolderFind(&savesservice, saves))
        logFmt(Info, _S"FTL's files are in a folder of ${string}", stvar(string, savesservice));
    cxuiPost(closureCreate(lookDone, stvar(ptr, ss), stvar(string, service), stvar(string, savesservice)));
    strDestroy(&service);
    strDestroy(&savesservice);
    return true;
}

/* ---------- Moving the saves ---------- */

static bool moveDone(stvlist* cvars, stvlist* args)
{
    static const strref messages[] = {
        [RESTORE_Done]    = _S"movesaves_done",
        [RESTORE_Playing] = _S"import_playing",
        [RESTORE_NoSaves] = _S"restore_nosaves",
        [RESTORE_Damaged] = _S"movesaves_failed",
        [RESTORE_NotKept] = _S"movesaves_failed",
        [RESTORE_Taken]   = _S"movesaves_taken",
        [RESTORE_Failed]  = _S"movesaves_failed",
    };
    FolderBar* self = current(stvlNextPtr(cvars));
    int32 result    = RESTORE_Failed;
    stvlNext(cvars, int32, &result);
    if (!self)
        return false;
    self->moving  = false;
    self->message = messages[result];
    subspaceUpdateUI(self->mainw->ss);
    return true;
}

static bool moveTask(stvlist* cvars, stvlist* args)
{
    Subspace* ss = stvlNextPtr(cvars);
    string dir   = 0;   // the closure has it
    stvlNext(cvars, string, &dir);
    int32 result = restoreMoveSaves(ss->backup, dir);
    cxuiPost(closureCreate(moveDone, stvar(ptr, ss), stvar(int32, result)));
    return true;
}

static void moveSaves(FolderBar* self)
{
    Subspace* ss = self->mainw->ss;
    string dir = 0, text = 0;
    // ours is no better if it's synchronized too
    bool ours = strEmpty(self->service);
    if (!ours && !pageBrowseFolder(self->mainw->win, langGet(ss, _S"settings_saveoverride_browse_title"), &dir))
        return;

    string shown = 0;
    if (ours)
        strConcat(&shown, ss->basedir, SAVEDIR_FILENAME);
    pathToPlatform(&shown, ours ? shown : dir);
    strFormat(&text, langGet(ss, _S"movesaves_ask"), stvar(string, shown));
    if (msgBox(ss, &(CxUiMessageBoxDesc){ .parent  = self->mainw->win,
                                          .title   = langGet(ss, _S"movesaves_title"),
                                          .text    = text,
                                          .kind    = CXUI_MB_Question,
                                          .buttons = CXUI_MB_OkCancel }) == 1)
        self->moving =
            restoreQueue(ss->backup, closureCreate(moveTask, stvar(ptr, ss), stvar(string, dir)));
    strDestroy(&dir);
    strDestroy(&text);
    strDestroy(&shown);
}

/* ---------- The line ---------- */

static CxUiResult onYes(stvlist* cvars, CxUiActivateEvent* ev)
{
    FolderBar* self = stvlNextPtr(cvars);
    if (self->message)
        self->message = NULL;   // it was read
    else if (topic(self) == TOPIC_Subspace)
        openURL(GUIDE_URL);
    else
        moveSaves(self);
    folderbarUpdate(self);
    return CXUI_Handled;
}

static CxUiResult onNo(stvlist* cvars, CxUiActivateEvent* ev)
{
    FolderBar* self = stvlNextPtr(cvars);
    ssdSet(self->mainw->ss->settings,
           topic(self) == TOPIC_Subspace ? SETTING_SEEN : SETTING_SEENSAVES,
           true,
           stvar(bool, true));
    folderbarUpdate(self);
    return CXUI_Handled;
}

_objfactory_guaranteed FolderBar* FolderBar_create(MainWin* mainw)
{
    FolderBar* self;
    self = objInstCreate(FolderBar);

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
    self->no  = pageButton(self->h, langGet(mainw->ss, _S"syncfolder_seen"), onNo, self);
    return self;
}

void FolderBar_update(_In_ FolderBar* self)
{
    Subspace* ss          = self->mainw->ss;
    WelcomePanel* welcome = objDynCast(WelcomePanel, self->mainw->welcomepanel);
    string saves = 0, text = 0;

    restoreSavesFolder(ss->backup, &saves);
    if (!self->started || !pathIsSame(saves, self->looked)) {
        self->started = true;
        strDup(&self->looked, saves);
        tqCall(ss->workq, closureCreate(lookTask, stvar(ptr, ss), stvar(string, saves)));
    }

    int32 about = self->moving ? TOPIC_None : topic(self);
    if (self->message)
        strDup(&text, langGet(ss, self->message));
    else if (about == TOPIC_Subspace)
        strFormat(&text, langGet(ss, _S"syncfolder_subspace"), stvar(string, self->service));
    else if (about == TOPIC_Saves)
        strFormat(&text, langGet(ss, _S"syncfolder_saves"), stvar(string, self->savesservice));

    cxuiLabelSetText(self->text, text);
    strref yes = about == TOPIC_Subspace ? _S"syncfolder_how" : _S"syncfolder_move";
    cxuiButtonSetTitle(self->yes, langGet(ss, self->message ? _S"ok" : yes));
    cxuiWidgetSetEnabled(self->yes, self->message || about != TOPIC_Saves || !gmgrIsPlaying(ss->gmgr));
    cxuiWidgetSetVisible(self->no, !self->message);
    cxuiWidgetSetVisible(self->h, !strEmpty(text) && !welcomepanelActive(welcome));
    strDestroy(&saves);
    strDestroy(&text);
}

void FolderBar_destroy(_In_ FolderBar* self)
{
    // Autogen begins -----
    objRelease(&self->h);
    strDestroy(&self->looked);
    strDestroy(&self->service);
    strDestroy(&self->savesservice);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/win/folderbar.auto.inc"
// clang-format on
// Autogen ends -------
