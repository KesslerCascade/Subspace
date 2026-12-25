#include "about.h"
#include <cxui.h>
#include "ui/subspaceui.h"
#include "ui/widget/uitext.h"
#include "ui/win/mainwin.h"
#include "version.h"

#define LICENSE_WIDTH 375

static void addText(CxUiBox* box, strref text, bool title)
{
    CxUiLabel* label = cxuiLabelCreate(&(CxUiLabelDesc){ .text = text });
    if (title) {
        cxuiWidgetSetFont(label,
                          &(CxUiFontDesc){ .faces = UI_FONT_SANS, .size = 11, .flags = CXUI_FONT_Bold });
    }
    cxuiContainerAppend(box, label);
    objRelease(&label);
}

static void addSpace(CxUiBox* box)
{
    CxUiSpace* space = cxuiSpaceCreate(cxuiLen(1), cxuiLen(20));
    cxuiContainerAppend(box, space);
    objRelease(&space);
}

static CxUiResult onOk(stvlist* cvars, CxUiActivateEvent* ev)
{
    CxUiWindow* win = stvlNextPtr(cvars);
    cxuiWindowEndPopup(win, 1);
    return CXUI_Handled;
}

void showAbout(Subspace* ss)
{
    CxUiWindow* win = cxuiWindowCreate(&(CxUiWindowDesc){ .title  = langGet(ss, _S"subspace_about"),
                                                                                                                    .theme  = CXUI_Theme_Light });
    CxUiBox* box    = cxuiBoxCreate(&(CxUiBoxDesc){
        .orient = CXUI_ORIENT_V,
        .margin = { 18, 18, 18, 18 },
        .gap    = 3,
        .align  = { CXUI_ALIGN_Center, CXUI_ALIGN_Start } });

    string verstr = 0;
    strNConcat(&verstr, langGet(ss, _S"version"), _S" ", (strref)subspace_version_str);

    addText(box, langGet(ss, _S"subspace_title"), true);
    addText(box, verstr, false);
    addSpace(box);
    addText(box, langGet(ss, _S"copyright"), false);
    addText(box, langGet(ss, _S"contact"), false);
    addSpace(box);

    CxUiLabel* license = cxuiLabelCreate(&(CxUiLabelDesc){ .text  = langGet(ss, _S"license"),
                                                           .align = CXUI_TEXT_Center,
                                                           .wrap  = true });
    cxuiWidgetSetNaturalSize(license, cxuiLen(LICENSE_WIDTH), cxuiLen(0));
    cxuiContainerAppend(box, license);
    addSpace(box);

    CxUiButton* ok = cxuiButtonCreate(&(CxUiButtonDesc){ .title = langGet(ss, _S"ok") });
    cxuiWidgetSetNaturalSize(ok, cxuiLen(90), cxuiLen(37));
    cxuiOnActivate(ok, onOk, stvar(ptr, win));
    cxuiContainerAppend(box, ok);

    cxuiContainerAppend(win, box);
    cxuiWindowSetDefaultEnter(win, ok);
    cxuiWindowSetDefaultEsc(win, ok);
    cxuiWindowSetStartFocus(win, ok);
    cxuiWindowPopup(win, ss->ui->mainw->win);

    cxuiDestroy(win);
    objRelease(&ok);
    objRelease(&license);
    objRelease(&box);
    objRelease(&win);
    strDestroy(&verstr);
}
