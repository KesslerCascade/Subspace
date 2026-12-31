#include "importdialog.h"
#include <cx/format.h>
#include <cx/time.h>
#include "backup/backup.h"
#include "backup/importjob.h"
#include "backup/restore.h"
#include "ui/page/pageform.h"
#include "ui/subspaceui.h"

typedef struct ImportDialog {
    Subspace* ss;
    ImportJob* job;
    CxUiWindow* win;
    CxUiButton* button;
    CxUiLabel* text;
    bool finished;
} ImportDialog;

static const strref results[] = {
    [IMPORT_Done]      = _S"import_done",
    [IMPORT_Partly]    = _S"import_partly",
    [IMPORT_Nothing]   = _S"import_nothing",
    [IMPORT_Playing]   = _S"import_playing",
    [IMPORT_InUse]     = _S"import_inuse",
    [IMPORT_Newer]     = _S"import_newer",
    [IMPORT_Cancelled] = _S"import_cancelled",
    [IMPORT_Failed]    = _S"import_failed",
};

static bool importTask(stvlist* cvars, stvlist* args)
{
    Subspace* ss   = stvlNextPtr(cvars);
    ImportJob* job = stvlNextObj(cvars, ImportJob);
    importRun(ss->backup, job);
    atomicStore(int32, &job->stage, IMPORTSTAGE_Finished, Release);
    return true;
}

static void showResult(ImportDialog* dlg)
{
    Subspace* ss   = dlg->ss;
    ImportJob* job = dlg->job;
    string text = 0, count = 0;
    strDup(&text, langGet(ss, results[job->result]));
    if (job->runs > 0 || job->files > 0 || job->result == IMPORT_Done) {
        strFormat(&count, langGet(ss, _S"import_count"), stvar(int32, job->runs), stvar(int32, job->files));
        strNConcat(&text, text, _S"\n\n", count);
    }
    if (job->settings)
        strNConcat(&text, text, _S"\n\n", langGet(ss, _S"import_restart_long"));
    cxuiLabelSetText(dlg->text, text);
    cxuiButtonSetTitle(dlg->button, langGet(ss, job->settings ? _S"import_restart" : _S"ok"));
    cxuiWidgetSetEnabled(dlg->button, true);
    dlg->finished = true;
    strDestroy(&text);
    strDestroy(&count);
}

static CxUiResult onTimer(stvlist* cvars, CxUiTimerEvent* ev)
{
    ImportDialog* dlg = stvlNextPtr(cvars);
    ImportJob* job    = dlg->job;
    int32 stage       = atomicLoad(int32, &job->stage, Acquire);
    if (dlg->finished)
        return CXUI_Handled;
    if (stage == IMPORTSTAGE_Finished) {
        showResult(dlg);
        return CXUI_Handled;
    }

    string text = 0;
    if (stage == IMPORTSTAGE_Looking)
        strDup(&text, langGet(dlg->ss, _S"import_looking"));
    else
        strFormat(&text,
                  langGet(dlg->ss, stage == IMPORTSTAGE_Runs ? _S"import_runs" : _S"import_files"),
                  stvar(int32, atomicLoad(int32, &job->done, Acquire)),
                  stvar(int32, atomicLoad(int32, &job->total, Acquire)));
    cxuiLabelSetText(dlg->text, text);
    strDestroy(&text);
    return CXUI_Handled;
}

// It ends after the file or run that it's at
static bool finish(ImportDialog* dlg)
{
    if (dlg->finished) {
        cxuiWindowEndPopup(dlg->win, 0);
        return true;
    }
    atomicStore(bool, &dlg->job->cancel, true, Release);
    cxuiWidgetSetEnabled(dlg->button, false);
    return false;
}

static CxUiResult onButton(stvlist* cvars, CxUiActivateEvent* ev)
{
    finish(stvlNextPtr(cvars));
    return CXUI_Handled;
}

static CxUiResult onClose(stvlist* cvars, CxUiCloseEvent* ev)
{
    finish(stvlNextPtr(cvars));
    return CXUI_Handled;
}

void importFrom(Subspace* ss, CxUiWindow* parent, bool all)
{
    string dir = 0;
    if (!pageBrowseFolder(parent, langGet(ss, _S"import_browse_title"), &dir))
        return;
    while (strEndsWith(dir, _S"/")) strSubStrI(&dir, 0, (int32)strLen(dir) - 1);

    ImportDialog dlg = { .ss  = ss,
                         .job = importjobCreate(dir, all),
                         .win = cxuiWindowCreate(&(CxUiWindowDesc){ .title  = langGet(ss, _S"import_title"),
                                                                    .size   = { 420, 150 },
                                                                    .sizing = CXUI_SIZE_Fixed,
                                                                    .theme  = CXUI_Theme_Light }) };
    CxUiBox* box     = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 14, 16, 14, 16 }, .gap = 8 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(dlg.win, box);
    dlg.text = pageText(box, langGet(ss, _S"import_looking"), 0);
    pageFill(box);
    CxUiBox* row = pageRow(box, 6);
    pageFill(row);
    dlg.button = pageWinButton(row, langGet(ss, _S"cancel"), onButton, &dlg);
    cxuiWindowSetDefaultEsc(dlg.win, dlg.button);
    cxuiOnClose(dlg.win, onClose, stvar(ptr, &dlg));

    CxUiTimer* timer = cxuiTimerCreate(timeMS(200), 0, onTimer, stvar(ptr, &dlg));
    if (!restoreQueue(ss->backup, closureCreate(importTask, stvar(ptr, ss), stvar(object, dlg.job)))) {
        dlg.job->result = IMPORT_Failed;
        atomicStore(int32, &dlg.job->stage, IMPORTSTAGE_Finished, Release);
    }
    cxuiTimerStart(timer);
    cxuiWindowPopup(dlg.win, parent);
    cxuiTimerStop(timer);

    if (dlg.job->settings) {
        ss->restart = true;
        ss->exit    = true;
        eventSignal(&ss->notify);
    } else if (dlg.job->runs > 0) {
        subspaceUpdateUI(ss);
        backupLook(ss->backup);
    }

    cxuiDestroy(dlg.win);
    objRelease(&timer);
    objRelease(&box);
    objRelease(&dlg.win);
    objRelease(&dlg.job);
    strDestroy(&dir);
}
