#include "editrun.h"
#include <cx/format.h>
#include "lang/lang.h"
#include "run/categories.h"
#include "run/runedit.h"
#include "run/runinfo.h"
#include "ui/page/pageform.h"
#include "ui/util/msgbox.h"
#include "ui/util/runtext.h"
#include "ui/widget/categorybox.h"
#include "ui/win/categorydialog.h"

typedef struct EditDialog {
    Subspace* ss;
    sa_int64 runids;   // the caller's
    CxUiWindow* win;
    CategoryBox* category;
    bool changed;
    // these belong to win
    CxUiTextArea* notes;   // NULL with several runs
    CxUiLabel* combat;
    CxUiButton* remove;
} EditDialog;

static CxUiResult onOk(stvlist* cvars, CxUiActivateEvent* ev)
{
    EditDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 1);
    return CXUI_Handled;
}

static CxUiResult onCancel(stvlist* cvars, CxUiActivateEvent* ev)
{
    EditDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 0);
    return CXUI_Handled;
}

// Shows the category that the runs have now
static void loadCategory(EditDialog* dlg)
{
    string category = 0;
    if (runeditGetCategory(&category, dlg->ss, dlg->runids))
        categoryboxSetValue(dlg->category, category);
    else
        categoryboxSetDifferent(dlg->category);
    strDestroy(&category);
}

static CxUiResult onManage(stvlist* cvars, CxUiActivateEvent* ev)
{
    EditDialog* dlg = stvlNextPtr(cvars);
    string name     = 0;
    categoryManage(dlg->ss, dlg->win);
    dlg->changed = true;   // any of the other runs may have been

    // the one that is chosen can be gone, or have another name
    if (dlg->category->different)
        loadCategory(dlg);
    else if (strEmpty(dlg->category->value) || categoriesFind(&name, dlg->ss, dlg->category->value))
        categoryboxSetValue(dlg->category, name);
    else
        loadCategory(dlg);
    strDestroy(&name);
    return CXUI_Handled;
}

static void updateCombat(EditDialog* dlg)
{
    string text = 0;
    int64 count, size;
    runeditCombatSize(&count, &size, dlg->ss, dlg->runids);
    if (count > 0)
        strFormat(&text,
                  langGet(dlg->ss, _S"editrun_combat_size"),
                  stvar(int64, count),
                  stvar(int64, (size + 1023) / 1024));
    else
        strDup(&text, langGet(dlg->ss, _S"editrun_combat_none"));
    cxuiLabelSetText(dlg->combat, text);

    // more is still added to that of the run being played
    bool active = saFind(dlg->runids, int64, runeditActive(dlg->ss)) >= 0;
    cxuiWidgetSetEnabled(dlg->remove, count > 0 && !active);
    cxuiWidgetSetTip(dlg->remove, active ? langGet(dlg->ss, _S"editrun_combat_active") : NULL);
    strDestroy(&text);
}

static CxUiResult onRemove(stvlist* cvars, CxUiActivateEvent* ev)
{
    EditDialog* dlg = stvlNextPtr(cvars);
    Subspace* ss    = dlg->ss;
    string text     = 0;
    if (saSize(dlg->runids) > 1)
        strFormat(&text,
                  langGet(ss, _S"editrun_combat_confirm_many"),
                  stvar(int32, saSize(dlg->runids)));
    else
        strDup(&text, langGet(ss, _S"editrun_combat_confirm"));

    if (msgBox(ss, &(CxUiMessageBoxDesc){ .parent        = dlg->win,
                                          .title         = langGet(ss, _S"editrun_title"),
                                          .text          = text,
                                          .kind          = CXUI_MB_Warning,
                                          .buttons       = CXUI_MB_YesNo,
                                          .defaultButton = 2 }) == 1) {
        // one of them may be played by now
        if (saFind(dlg->runids, int64, runeditActive(ss)) < 0)
            runeditDeleteCombat(ss, dlg->runids);
        updateCombat(dlg);
    }
    strDestroy(&text);
    return CXUI_Handled;
}

// Which run it is, or how many
static void makeTitle(EditDialog* dlg, CxUiBox* box, RunInfo* run)
{
    string text = 0, ship = 0, time = 0;
    if (run) {
        strDup(&text, run->shipName);
        pageLiteral(&text);
        pageTitle(box, text);
        runTextShip(&ship, dlg->ss, run);
        runTextTime(&time, dlg->ss, run->startTime);
        strNConcat(&text, ship, _S", ", time);
        pageLiteral(&text);
        pageLabel(box, text);
    } else {
        strFormat(&text, langGet(dlg->ss, _S"editrun_count"), stvar(int32, saSize(dlg->runids)));
        pageTitle(box, text);
    }
    strDestroy(&text);
    strDestroy(&ship);
    strDestroy(&time);
}

static bool save(EditDialog* dlg, RunInfo* run)
{
    bool ret      = false;
    string before = 0;
    bool same     = runeditGetCategory(&before, dlg->ss, dlg->runids);
    if (!dlg->category->different && !(same && strEq(before, dlg->category->value)))
        ret = runeditSetCategory(dlg->ss, dlg->runids, dlg->category->value) || ret;
    if (run && !strEq(run->notes, cxuiTextAreaText(dlg->notes)))
        ret = runeditSetNotes(dlg->ss, run->runid, cxuiTextAreaText(dlg->notes)) || ret;
    strDestroy(&before);
    return ret;
}

bool editRunDialog(Subspace* ss, CxUiWindow* parent, sa_int64 runids)
{
    RunInfo* run = NULL;
    if (saSize(runids) == 0)
        return false;
    if (saSize(runids) == 1) {
        run = runinfoCreate(ss);
        if (!runinfoLoadHistoric(run, runids.a[0])) {
            objRelease(&run);
            return false;
        }
    }

    EditDialog dlg = { .ss     = ss,
                       .runids = runids,
                       .win    = cxuiWindowCreate(
                           &(CxUiWindowDesc){ .title = langGet(ss, _S"editrun_title"),
                                              .theme = CXUI_Theme_Light }) };
    CxUiBox* box   = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V,
                                                   .margin = { 14, 16, 14, 16 },
                                                   .gap    = 8 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(dlg.win, box);
    makeTitle(&dlg, box, run);
    pageSeparator(box);

    CxUiBox* row = pageRow(box, 6);
    pageLabel(row, langGet(ss, _S"runhistory_category"));
    dlg.category      = categoryboxCreate(ss, NULL, NULL);
    dlg.category->win = dlg.win;
    cxuiContainerAppend(row, dlg.category->box);
    pageButton(row, langGet(ss, _S"category_manage"), onManage, &dlg);
    loadCategory(&dlg);

    if (run) {
        pageLabel(box, langGet(ss, _S"editrun_notes"));
        dlg.notes = cxuiTextAreaCreate(
            &(CxUiTextAreaDesc){ .text = run->notes, .columns = 60, .lines = 8, .wrap = true });
        cxuiContainerAppend(box, dlg.notes);
    }

    pageSeparator(box);
    row = pageRow(box, 6);
    pageLabel(row, langGet(ss, _S"editrun_combat"));
    dlg.combat = pageLabel(row, _S"");
    pageSpace(row, 20, 1);
    pageFill(row);
    dlg.remove = pageButton(row, langGet(ss, _S"editrun_combat_delete"), onRemove, &dlg);
    updateCombat(&dlg);

    pageSpace(box, 1, 4);
    row = pageRow(box, 6);
    pageFill(row);
    CxUiButton* ok     = pageWinButton(row, langGet(ss, _S"ok"), onOk, &dlg);
    CxUiButton* cancel = pageWinButton(row, langGet(ss, _S"cancel"), onCancel, &dlg);
    cxuiWindowSetDefaultEnter(dlg.win, ok);
    cxuiWindowSetDefaultEsc(dlg.win, cancel);
    if (dlg.notes)
        pageFocusFirst(dlg.notes);

    bool ret = false;
    if (cxuiWindowPopup(dlg.win, parent) == 1)
        ret = save(&dlg, run);
    ret = ret || dlg.changed;

    cxuiDestroy(dlg.win);
    objRelease(&dlg.notes);
    objRelease(&dlg.category);
    objRelease(&box);
    objRelease(&dlg.win);
    objRelease(&run);
    return ret;
}
