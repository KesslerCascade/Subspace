#include "categorydialog.h"
#include <cx/format.h>
#include "lang/lang.h"
#include "run/categories.h"
#include "ui/page/pageform.h"
#include "ui/util/msgbox.h"

/* ---------- A name ---------- */

typedef struct NameDialog {
    CxUiWindow* win;
    // these belong to win
    CxUiTextField* name;
    CxUiButton* ok;
} NameDialog;

static CxUiResult onName(stvlist* cvars, CxUiChangeEvent* ev)
{
    NameDialog* dlg = stvlNextPtr(cvars);
    string name     = 0;
    strDup(&name, cxuiTextFieldText(dlg->name));
    cxuiWidgetSetEnabled(dlg->ok, categoriesClean(&name));
    strDestroy(&name);
    return CXUI_Handled;
}

static CxUiResult onNameOk(stvlist* cvars, CxUiActivateEvent* ev)
{
    NameDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 1);
    return CXUI_Handled;
}

static CxUiResult onNameCancel(stvlist* cvars, CxUiActivateEvent* ev)
{
    NameDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 0);
    return CXUI_Handled;
}

static CxUiBox* makeBox(CxUiWindow* win)
{
    CxUiBox* box = cxuiBoxCreate(
        &(CxUiBoxDesc){ .orient = CXUI_ORIENT_V, .margin = { 14, 16, 14, 16 }, .gap = 8 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(win, box);
    return box;
}

// @param name What it is to begin with; receives what was typed
static bool askName(Subspace* ss, CxUiWindow* parent, strref title, string* name)
{
    NameDialog dlg = { .win = cxuiWindowCreate(
                           &(CxUiWindowDesc){ .title = langGet(ss, title),
                                              .theme = CXUI_Theme_Light }) };
    CxUiBox* box   = makeBox(dlg.win);

    pageLabel(box, langGet(ss, _S"category_name"));
    dlg.name = pageTextField(box, 40, onName, &dlg);
    cxuiTextFieldSetMaxLength(dlg.name, CATEGORY_MAXLEN);
    cxuiTextFieldSetText(dlg.name, *name);
    cxuiTextFieldSelectAll(dlg.name);

    pageSpace(box, 1, 4);
    CxUiBox* row = pageRow(box, 6);
    pageFill(row);
    dlg.ok             = pageWinButton(row, langGet(ss, _S"ok"), onNameOk, &dlg);
    CxUiButton* cancel = pageWinButton(row, langGet(ss, _S"cancel"), onNameCancel, &dlg);
    cxuiWidgetSetEnabled(dlg.ok, !strEmpty(*name));
    cxuiWindowSetDefaultEnter(dlg.win, dlg.ok);
    cxuiWindowSetDefaultEsc(dlg.win, cancel);
    pageFocusFirst(dlg.name);

    bool ret = cxuiWindowPopup(dlg.win, parent) == 1;
    if (ret) {
        strDup(name, cxuiTextFieldText(dlg.name));
        ret = categoriesClean(name);
    }

    cxuiDestroy(dlg.win);
    objRelease(&box);
    objRelease(&dlg.win);
    return ret;
}

bool categoryNew(Subspace* ss, CxUiWindow* parent, _Inout_ string* name)
{
    string typed = 0;
    bool ret     = askName(ss, parent, _S"category_new_title", &typed);
    if (ret) {
        // one that only a run has is kept from now on
        if (!categoriesFind(name, ss, typed))
            strDup(name, typed);
        ret = categoriesAdd(ss, *name);
    }
    strDestroy(&typed);
    return ret;
}

/* ---------- The list ---------- */

typedef struct ManageDialog {
    Subspace* ss;
    CxUiWindow* win;
    CxUiGrid* grid;
    CxUiListStore* store;
    sa_string names;
    // these belong to win
    CxUiButton* rename;
    CxUiButton* remove;
} ManageDialog;

static void updateButtons(ManageDialog* dlg)
{
    bool valid = cxuiGridSelected(dlg->grid) >= 0;
    cxuiWidgetSetEnabled(dlg->rename, valid);
    cxuiWidgetSetEnabled(dlg->remove, valid);
}

// @param select The one to select
static void fillList(ManageDialog* dlg, strref select)
{
    string count = 0;
    saDestroy(&dlg->names);
    categoriesList(&dlg->names, dlg->ss);
    cxuiListStoreClear(dlg->store);
    cxuiGridClearSelection(dlg->grid);
    foreach (sarray, idx, string, name, dlg->names) {
        strFromInt32(&count, categoriesCount(dlg->ss, name), 10);
        cxuiListStoreAppend(dlg->store, name, count);
        if (strEqi(name, select)) {
            cxuiGridSetSelected(dlg->grid, idx, 1, true);
            cxuiGridSetFocusRow(dlg->grid, idx);
        }
    }
    updateButtons(dlg);
    strDestroy(&count);
}

// Gets the name that is selected; empty if there is none
static void selectedName(ManageDialog* dlg, string* out)
{
    int64 row = cxuiGridSelected(dlg->grid);
    if (row >= 0 && row < saSize(dlg->names))
        strDup(out, dlg->names.a[row]);
    else
        strClear(out);
}

static bool confirm(ManageDialog* dlg, strref text)
{
    return msgBox(dlg->ss, &(CxUiMessageBoxDesc){ .parent = dlg->win,
                                                  .title  = langGet(dlg->ss, _S"category_manage_title"),
                                                  .text   = text,
                                                  .kind   = CXUI_MB_Question,
                                                  .buttons       = CXUI_MB_YesNo,
                                                  .defaultButton = 2 }) == 1;
}

static CxUiResult onAdd(stvlist* cvars, CxUiActivateEvent* ev)
{
    ManageDialog* dlg = stvlNextPtr(cvars);
    string name       = 0;
    if (categoryNew(dlg->ss, dlg->win, &name))
        fillList(dlg, name);
    strDestroy(&name);
    return CXUI_Handled;
}

static CxUiResult onRename(stvlist* cvars, CxUiActivateEvent* ev)
{
    ManageDialog* dlg = stvlNextPtr(cvars);
    string from = 0, to = 0, other = 0, text = 0;
    selectedName(dlg, &from);
    strDup(&to, from);

    bool ok = !strEmpty(from) && askName(dlg->ss, dlg->win, _S"category_rename_title", &to) &&
        !strEq(from, to);
    if (ok && !strEqi(from, to) && categoriesFind(&other, dlg->ss, to)) {
        strFormat(&text,
                  langGet(dlg->ss, _S"category_merge_confirm"),
                  stvar(string, other),
                  stvar(string, from));
        ok = confirm(dlg, text);
        strDup(&to, other);
    }
    if (ok && categoriesRename(dlg->ss, from, to))
        fillList(dlg, to);

    strDestroy(&from);
    strDestroy(&to);
    strDestroy(&other);
    strDestroy(&text);
    return CXUI_Handled;
}

static CxUiResult onRemove(stvlist* cvars, CxUiActivateEvent* ev)
{
    ManageDialog* dlg = stvlNextPtr(cvars);
    string name = 0, text = 0;
    selectedName(dlg, &name);

    int32 count = categoriesCount(dlg->ss, name);
    strFormat(&text,
              langGet(dlg->ss, _S"category_delete_confirm"),
              stvar(string, name),
              stvar(int32, count));
    if (!strEmpty(name) && (count == 0 || confirm(dlg, text)) && categoriesDelete(dlg->ss, name))
        fillList(dlg, NULL);

    strDestroy(&name);
    strDestroy(&text);
    return CXUI_Handled;
}

static CxUiResult onClose(stvlist* cvars, CxUiActivateEvent* ev)
{
    ManageDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 0);
    return CXUI_Handled;
}

static CxUiResult onSelect(stvlist* cvars, CxUiChangeEvent* ev)
{
    updateButtons(stvlNextPtr(cvars));
    return CXUI_Handled;
}

void categoryManage(Subspace* ss, CxUiWindow* parent)
{
    ManageDialog dlg = { .ss    = ss,
                         .win   = cxuiWindowCreate(
                             &(CxUiWindowDesc){ .title = langGet(ss, _S"category_manage_title"),
                                                .theme = CXUI_Theme_Light }),
                         .store = cxuiListStoreCreate(2) };
    CxUiBox* box     = makeBox(dlg.win);

    CxUiGridColumn cols[] = {
        { .title = langGet(ss, _S"category_col_name"), .flags = CXUI_COL_Stretch },
        { .title = langGet(ss, _S"category_col_runs"), .width = cxuiLen(60) },
    };
    dlg.grid = cxuiGridCreate(
        &(CxUiGridDesc){ .columns = cols, .ncolumns = 2, .rowHeight = cxuiLen(23) });
    cxuiGridSetSource(dlg.grid, ObjInst(dlg.store));
    cxuiWidgetSetExpand(dlg.grid, CXUI_EXPAND_Both);
    cxuiWidgetSetNaturalSize(dlg.grid, cxuiLen(320), cxuiLen(210));
    cxuiOnChange(dlg.grid, onSelect, stvar(ptr, &dlg));
    cxuiOnActivate(dlg.grid, onRename, stvar(ptr, &dlg));
    CxUiPanel* frame = cxuiPanelCreate(&(CxUiPanelDesc){ .border = 1 });
    cxuiContainerAppend(frame, dlg.grid);
    cxuiContainerAppend(box, frame);
    objRelease(&frame);

    CxUiBox* row = pageRow(box, 6);
    pageWinButton(row, langGet(ss, _S"category_add"), onAdd, &dlg);
    dlg.rename = pageWinButton(row, langGet(ss, _S"category_rename"), onRename, &dlg);
    dlg.remove = pageWinButton(row, langGet(ss, _S"category_delete"), onRemove, &dlg);
    pageSpace(row, 20, 1);
    pageFill(row);
    CxUiButton* close = pageWinButton(row, langGet(ss, _S"category_close"), onClose, &dlg);
    cxuiWindowSetDefaultEsc(dlg.win, close);

    fillList(&dlg, NULL);
    cxuiWindowPopup(dlg.win, parent);

    cxuiDestroy(dlg.win);
    objRelease(&box);
    objRelease(&dlg.grid);
    objRelease(&dlg.store);
    objRelease(&dlg.win);
    saDestroy(&dlg.names);
}
