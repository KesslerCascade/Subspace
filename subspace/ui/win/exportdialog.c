#include "exportdialog.h"
#include "lang/lang.h"
#include "run/rundb.h"
#include "run/runinfo.h"
#include "ui/page/pageform.h"

// in the order of the radio buttons
enum FormatChoices { FORMAT_CSV, FORMAT_JSON };

typedef struct ExportDialog {
    CxUiWindow* win;
    // these belong to win
    CxUiRadioGroup* format;
    CxUiCheck* runlog;
    CxUiCheck* combat;
    CxUiButton* ok;
} ExportDialog;

static CxUiResult onChoice(stvlist* cvars, CxUiChangeEvent* ev)
{
    ExportDialog* dlg = stvlNextPtr(cvars);
    cxuiWidgetSetEnabled(dlg->ok, cxuiCheckValue(dlg->runlog) || cxuiCheckValue(dlg->combat));
    return CXUI_Handled;
}

static CxUiResult onOk(stvlist* cvars, CxUiActivateEvent* ev)
{
    ExportDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 1);
    return CXUI_Handled;
}

static CxUiResult onCancel(stvlist* cvars, CxUiActivateEvent* ev)
{
    ExportDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 0);
    return CXUI_Handled;
}

static bool askContents(Subspace* ss, CxUiWindow* parent, LogExportDesc* desc)
{
    bool hascombat = rundbHasCombat(ss, desc->runid);

    ExportDialog dlg = { .win = cxuiWindowCreate(
                             &(CxUiWindowDesc){ .title = langGet(ss, _S"export_title"),
                                                .theme = CXUI_Theme_Light }) };
    CxUiBox* box     = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V,
                                                     .margin = { 14, 16, 14, 16 },
                                                     .gap    = 8 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(dlg.win, box);

    pageTitle(box, langGet(ss, _S"export_format"));
    dlg.format = pageRadioGroup(box, 6, NULL, &dlg);
    pageRadio(dlg.format, langGet(ss, _S"export_csv"), NULL);
    pageRadio(dlg.format, langGet(ss, _S"export_json"), NULL);

    pageSeparator(box);
    pageTitle(box, langGet(ss, _S"export_contents"));
    dlg.runlog = pageCheck(box, langGet(ss, _S"export_runlog"), NULL, onChoice, &dlg);
    dlg.combat = pageCheck(box, langGet(ss, _S"export_combatlog"), NULL, onChoice, &dlg);

    pageSpace(box, 1, 4);
    CxUiBox* row = pageRow(box, 6);
    pageSpace(row, 100, 1);
    pageFill(row);
    dlg.ok             = pageWinButton(row, langGet(ss, _S"export_save"), onOk, &dlg);
    CxUiButton* cancel = pageWinButton(row, langGet(ss, _S"cancel"), onCancel, &dlg);

    cxuiRadioGroupSetIndex(dlg.format, FORMAT_CSV);
    cxuiCheckSetValue(dlg.runlog, true);
    cxuiCheckSetValue(dlg.combat, hascombat);
    cxuiWidgetSetEnabled(dlg.combat, hascombat);
    cxuiWindowSetDefaultEnter(dlg.win, dlg.ok);
    cxuiWindowSetDefaultEsc(dlg.win, cancel);

    bool ret = cxuiWindowPopup(dlg.win, parent) == 1;
    if (ret) {
        desc->csv    = cxuiRadioGroupIndex(dlg.format) == FORMAT_CSV;
        desc->runlog = cxuiCheckValue(dlg.runlog);
        desc->combat = cxuiCheckValue(dlg.combat);
    }

    cxuiDestroy(dlg.win);
    objRelease(&box);
    objRelease(&dlg.win);
    return ret;
}

// Finds the folder of the run, or the one with all of them, and names the file after it
static void suggestFile(Subspace* ss, LogExportDesc* desc, string* dir, string* name)
{
    string rundir = 0;
    RunInfo* run  = runinfoCreate(ss);

    strDup(dir, RUNDIR_FILENAME);
    if (runinfoLoadHistoric(run, desc->runid) && runinfoGetRunDir(run, &rundir)) {
        pathFilename(name, rundir);
        pathJoin(&rundir, RUNDIR_FILENAME, rundir);
        if (vfsIsDir(ss->fs, rundir))
            strDup(dir, rundir);
    }
    vfsGetFSPath(dir, ss->fs, *dir);
    strNConcat(name, *name, desc->csv ? _S".csv" : _S".json");

    objRelease(&run);
    strDestroy(&rundir);
}

bool exportDialog(Subspace* ss, CxUiWindow* parent, LogExportDesc* desc, string* path)
{
    if (!askContents(ss, parent, desc))
        return false;

    string dir = 0, name = 0;
    suggestFile(ss, desc, &dir, &name);

    CxUiFileFilter filter = { langGet(ss, desc->csv ? _S"export_csv" : _S"export_json"),
                              desc->csv ? _S"*.csv" : _S"*.json" };
    bool ret = cxuiFileDialog(&(CxUiFileDialogDesc){ .parent      = parent,
                                                     .title       = langGet(ss, _S"export_title"),
                                                     .mode        = CXUI_FILE_Save,
                                                     .filters     = &filter,
                                                     .nfilters    = 1,
                                                     .defaultExt  = desc->csv ? _S"csv" : _S"json",
                                                     .initialDir  = dir,
                                                     .initialFile = name },
                              path) != CXUI_FILE_Cancelled;
    strDestroy(&dir);
    strDestroy(&name);
    return ret;
}
