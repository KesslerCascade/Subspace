#include "seeddialog.h"
#include "feature/featureregistry.h"
#include "feature/seededruns/seededruns.h"
#include "lang/lang.h"
#include "ui/page/pageform.h"

// in the order of the radio buttons
enum SeedChoices { SEED_Random, SEED_Typed };
enum KindChoices { KIND_Vanilla, KIND_Stable };

typedef struct SeedDialog {
    CxUiWindow* win;
    // these belong to win
    CxUiRadioGroup* seed;
    CxUiTextField* number;
    CxUiRadioGroup* kind;
    CxUiButton* ok;
} SeedDialog;

// Gets the seed as it is chosen now; false if what is typed isn't one
static bool chosenSeed(SeedDialog* dlg, int32* seed)
{
    bool stable;
    *seed = 0;
    return cxuiRadioGroupIndex(dlg->seed) == SEED_Random ||
        seedParse(seed, &stable, cxuiTextFieldText(dlg->number));
}

static void update(SeedDialog* dlg)
{
    int32 seed;
    cxuiWidgetSetEnabled(dlg->number, cxuiRadioGroupIndex(dlg->seed) == SEED_Typed);
    cxuiWidgetSetEnabled(dlg->ok, chosenSeed(dlg, &seed));
}

static void setAll(SeedDialog* dlg, int32 seed, bool stable)
{
    string text = 0;
    if (seed != 0)
        seedFormat(&text, seed, stable);

    cxuiTextFieldSetText(dlg->number, text);
    cxuiRadioGroupSetIndex(dlg->seed, seed != 0 ? SEED_Typed : SEED_Random);
    cxuiRadioGroupSetIndex(dlg->kind, stable ? KIND_Stable : KIND_Vanilla);
    update(dlg);
    strDestroy(&text);
}

static CxUiResult onSeed(stvlist* cvars, CxUiChangeEvent* ev)
{
    SeedDialog* dlg = stvlNextPtr(cvars);
    update(dlg);
    if (cxuiRadioGroupIndex(dlg->seed) == SEED_Typed)
        cxuiFocus(dlg->number);
    return CXUI_Handled;
}

static CxUiResult onNumber(stvlist* cvars, CxUiChangeEvent* ev)
{
    SeedDialog* dlg = stvlNextPtr(cvars);
    int32 seed;
    bool stable;

    if (seedParse(&seed, &stable, cxuiTextFieldText(dlg->number)) && stable)
        cxuiRadioGroupSetIndex(dlg->kind, KIND_Stable);
    update(dlg);
    return CXUI_Handled;
}

static CxUiResult onKind(stvlist* cvars, CxUiChangeEvent* ev)
{
    SeedDialog* dlg = stvlNextPtr(cvars);
    string text     = 0;
    int32 seed;
    bool stable;

    // what is typed has to agree
    if (seedParse(&seed, &stable, cxuiTextFieldText(dlg->number))) {
        seedFormat(&text, seed, cxuiRadioGroupIndex(dlg->kind) == KIND_Stable);
        cxuiTextFieldSetText(dlg->number, text);
        strDestroy(&text);
    }
    return CXUI_Handled;
}

static CxUiResult onReset(stvlist* cvars, CxUiActivateEvent* ev)
{
    setAll(stvlNextPtr(cvars), 0, false);
    return CXUI_Handled;
}

static CxUiResult onOk(stvlist* cvars, CxUiActivateEvent* ev)
{
    SeedDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 1);
    return CXUI_Handled;
}

static CxUiResult onCancel(stvlist* cvars, CxUiActivateEvent* ev)
{
    SeedDialog* dlg = stvlNextPtr(cvars);
    cxuiWindowEndPopup(dlg->win, 0);
    return CXUI_Handled;
}

void changeSeedTo(Subspace* ss, CxUiWindow* parent, int32 seed, bool stable)
{
    SeededRuns* feature = fregGet(SeededRuns, ss->freg);
    if (!feature)
        return;

    SeedDialog dlg = { .win = cxuiWindowCreate(
                           &(CxUiWindowDesc){ .title = langGet(ss, _S"seededruns_title"),
                                              .theme = CXUI_Theme_Light }) };
    CxUiBox* box   = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V,
                                                   .margin = { 14, 16, 14, 16 },
                                                   .gap    = 8 });
    cxuiWidgetSetExpand(box, CXUI_EXPAND_Both);
    cxuiContainerAppend(dlg.win, box);

    dlg.seed = pageRadioGroup(box, 6, onSeed, &dlg);
    pageRadio(dlg.seed, langGet(ss, _S"seededruns_random"), NULL);
    CxUiBox* row = pageRow(dlg.seed, 8);
    pageRadio(row, langGet(ss, _S"seededruns_seed"), NULL);
    dlg.number = pageTextField(row, 16, onNumber, &dlg);
    cxuiTextFieldSetMaxLength(dlg.number, 16);

    pageSeparator(box);
    pageTitle(box, langGet(ss, _S"seededruns_kind"));
    dlg.kind = pageRadioGroup(box, 6, onKind, &dlg);
    pageRadio(dlg.kind, langGet(ss, _S"seededruns_vanilla"), NULL);
    pageRadio(dlg.kind, langGet(ss, _S"seededruns_stable"), NULL);
    row = pageRow(dlg.kind, 0);
    pageSpace(row, 18, 1);
    pageLabel(row, langGet(ss, _S"seededruns_stable_desc"));

    pageSpace(box, 1, 4);
    row = pageRow(box, 6);
    pageWinButton(row, langGet(ss, _S"seededruns_reset"), onReset, &dlg);
    pageSpace(row, 40, 1);
    pageFill(row);
    dlg.ok             = pageWinButton(row, langGet(ss, _S"ok"), onOk, &dlg);
    CxUiButton* cancel = pageWinButton(row, langGet(ss, _S"cancel"), onCancel, &dlg);

    setAll(&dlg, seed, stable);
    cxuiWindowSetDefaultEnter(dlg.win, dlg.ok);
    cxuiWindowSetDefaultEsc(dlg.win, cancel);
    if (cxuiWindowPopup(dlg.win, parent) == 1 && chosenSeed(&dlg, &seed))
        seededrunsSetNext(feature, seed, cxuiRadioGroupIndex(dlg.kind) == KIND_Stable);

    cxuiDestroy(dlg.win);
    objRelease(&box);
    objRelease(&dlg.win);
}

void changeSeed(Subspace* ss, CxUiWindow* parent)
{
    SeededRuns* feature = fregGet(SeededRuns, ss->freg);
    int32 seed;
    bool stable;

    if (feature) {
        seededrunsGetNext(feature, &seed, &stable);
        changeSeedTo(ss, parent, seed, stable);
    }
}
