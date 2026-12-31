// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/win/updatebar.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/format.h>
#include "menuentry.h"
#include "ui/page/pageform.h"
#include "ui/panel/welcome/welcomepanel.h"
#include "ui/subspaceui.h"
#include "ui/widget/colors.h"
#include "ui/win/mainwin.h"
#include "update/updater.h"

static CxUiResult onLink(stvlist* cvars, CxUiActivateEvent* ev)
{
    UpdateBar* self = stvlNextPtr(cvars);
    openURL(cxuiLinkUrl(self->link));
    return CXUI_Handled;
}

static void answerMenu(UpdateBar* self, bool show)
{
    menuEntrySet(self->mainw->ss, show);
    subspaceUpdateUI(self->mainw->ss);
}

static CxUiResult onYes(stvlist* cvars, CxUiActivateEvent* ev)
{
    UpdateBar* self  = stvlNextPtr(cvars);
    Updater* updater = self->mainw->ss->updater;

    if (self->ask)
        updaterAllow(updater, true);
    else if (self->askmenu)
        answerMenu(self, true);
    else if (self->install)
        updaterInstall(updater);
    else
        openURL(cxuiLinkUrl(self->link));
    return CXUI_Handled;
}

static CxUiResult onNo(stvlist* cvars, CxUiActivateEvent* ev)
{
    UpdateBar* self  = stvlNextPtr(cvars);
    Updater* updater = self->mainw->ss->updater;

    if (self->ask)
        updaterAllow(updater, false);
    else if (self->askmenu)
        answerMenu(self, false);
    else if (self->state == UPDATE_Downloading || self->state == UPDATE_Waiting)
        updaterCancelInstall(updater);
    else
        updaterSkip(updater);
    return CXUI_Handled;
}

_objfactory_guaranteed UpdateBar* UpdateBar_create(MainWin* mainw)
{
    UpdateBar* self;
    self = objInstCreate(UpdateBar);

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

    CxUiLink* link = cxuiLinkCreate(&(CxUiLinkDesc){ .text  = langGet(mainw->ss, _S"update_whatsnew"),
                                                     .color = colorTabText,
                                                     .hoverColor = colorText });
    cxuiOnActivate(link, onLink, stvar(ptr, self));
    cxuiContainerAppend(self->h, link);
    self->link = link;
    objRelease(&link);

    self->yes = pageButton(self->h, _S"", onYes, self);
    self->no  = pageButton(self->h, _S"", onNo, self);
    return self;
}

static void setButton(UpdateBar* self, CxUiButton* button, strref title)
{
    cxuiWidgetSetVisible(button, title != NULL);
    if (title)
        cxuiButtonSetTitle(button, langGet(self->mainw->ss, title));
}

void UpdateBar_update(_In_ UpdateBar* self)
{
    Subspace* ss          = self->mainw->ss;
    WelcomePanel* welcome = objDynCast(WelcomePanel, self->mainw->welcomepanel);
    strref text = NULL, yes = NULL, no = NULL;
    UpdateStatus st;

    // the first run asks the question itself
    if (!ss->updater || welcomepanelActive(welcome)) {
        cxuiWidgetSetVisible(self->h, false);
        return;
    }

    updaterGetStatus(ss->updater, &st);
    self->state   = st.state;
    self->ask     = st.state == UPDATE_None && st.ask;
    self->askmenu = st.state == UPDATE_None && !st.ask && menuEntryAsk(ss);
    self->install = st.canInstall;

    switch (st.state) {
    case UPDATE_None:
        if (st.ask) {
            text = _S"update_ask";
            yes  = _S"update_yes";
            no   = _S"update_no";
        } else if (self->askmenu) {
            text = _S"menu_ask";
            yes  = _S"update_yes";
            no   = _S"update_no";
        }
        break;
    case UPDATE_Available:
        text = _S"update_available";
        yes  = st.canInstall ? _S"update_install" : _S"update_download";
        no   = _S"update_skip";
        break;
    case UPDATE_Downloading:
        text = _S"update_downloading";
        no   = _S"cancel";
        break;
    case UPDATE_Waiting:
        text = _S"update_waiting";
        no   = _S"cancel";
        break;
    case UPDATE_Installing:
        text = _S"update_installing";
        break;
    case UPDATE_Failed:
        text = _S"update_failed";
        yes  = _S"update_again";
        no   = _S"update_skip";
        break;
    }

    if (text) {
        string str = 0;
        strFormat(&str,
                  langGet(ss, text),
                  stvar(string, st.version),
                  stvar(int32, st.percent));
        cxuiLabelSetText(self->text, str);
        strDestroy(&str);

        cxuiLinkSetUrl(self->link, st.page);
        cxuiWidgetSetVisible(self->link, st.state != UPDATE_None && st.state != UPDATE_Installing);
        setButton(self, self->yes, yes);
        setButton(self, self->no, no);
    }
    cxuiWidgetSetVisible(self->h, text != NULL);
    updateStatusDestroy(&st);
}

void UpdateBar_destroy(_In_ UpdateBar* self)
{
    // Autogen begins -----
    objRelease(&self->h);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/win/updatebar.auto.inc"
// clang-format on
// Autogen ends -------
