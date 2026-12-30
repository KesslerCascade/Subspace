#include <cx/container.h>
#include "control/controlclient.h"
#include "feature/featureregistry.h"
#include "gamemgr/gameinst.h"
#include "ui/subspaceui.h"
#include "ui/widget/uimenu.h"
#include "ui/win/about.h"
#include "ui/win/mainwin.h"
#include "ui/win/runhistory.h"
#include "ui/win/seeddialog.h"

enum MainMenuItems {
    MENU_RunHistory = 1,
    MENU_LoadPractice,
    MENU_Seed,
    MENU_About,
    MENU_Exit,
};

enum LayoutMenuItems {
    LAYOUT_RemoveTab = 1,
    LAYOUT_SplitHoriz,
    LAYOUT_SplitVert,
    LAYOUT_Remove,
    LAYOUT_AddTab,   // the first of one for each page
};

static void showRunHistory(MainWin* self)
{
    SubspaceUI* ui = self->ui;
    objRelease(&ui->runhistw);
    ui->runhistw = runhistorywinCreate(ui);
    runhistorywinShow(ui->runhistw);
}

static void loadPractice(MainWin* self)
{
    Subspace* ss    = self->ss;
    string savepath = 0, platpath = 0;

    if (strEmpty(self->lastPracticeSaveDir))
        vfsGetFSPath(&self->lastPracticeSaveDir, ss->fs, RUNDIR_FILENAME);

    CxUiFileFilter filter = { langGet(ss, _S"sav_files"), _S"*.sav" };
    uint32 res = cxuiFileDialog(&(CxUiFileDialogDesc){ .parent = self->win,
                                                       .title = langGet(ss, _S"practice_browse_title"),
                                                       .mode       = CXUI_FILE_Open,
                                                       .filters    = &filter,
                                                       .nfilters   = 1,
                                                       .initialDir = self->lastPracticeSaveDir },
                                &savepath);

    if (res != CXUI_FILE_Cancelled) {
        pathParent(&self->lastPracticeSaveDir, savepath);

        GameInst* inst        = subspaceGame(ss);
        ControlClient* client = inst ? objAcquireFromWeak(ControlClient, inst->client) : NULL;

        if (client && vfsExist(ss->rootfs, savepath)) {
            pathToPlatform(&platpath, savepath);
            ControlMsg* msg = controlMsgCreate(_S"LoadPractice");
            cfieldSet(msg, _S"savepath", strref, platpath);
            cclientQueue(client, msg);
        }

        objRelease(&client);
        objRelease(&inst);
    }

    strDestroy(&platpath);
    strDestroy(&savepath);
}

void MainWin_showMenu(_In_ MainWin* self)
{
    Subspace* ss = self->ss;
    UiMenu* menu = uiMenuCreate();

    uiMenuAdd(menu, MENU_RunHistory, langGet(ss, _S"menu_runhistory"), true);
    uiMenuAddSeparator(menu);
    bool practice = fregIsEnabled(ss->freg, _S"PracticeMode");
    bool seeds    = fregIsEnabled(ss->freg, _S"SeededRuns");
    if (practice) {
        GameInst* inst      = subspaceGame(ss);
        GameInstState state = inst ? ginstGetState(inst) : GI_Init;
        objRelease(&inst);

        uiMenuAdd(menu,
                  MENU_LoadPractice,
                  langGet(ss, _S"practicemode_load"),
                  state == GI_Menu || state == GI_Practice);
    }
    if (seeds)
        uiMenuAdd(menu, MENU_Seed, langGet(ss, _S"seededruns_menu"), true);
    if (practice || seeds)
        uiMenuAddSeparator(menu);
    uiMenuAdd(menu, MENU_About, langGet(ss, _S"menu_about"), true);
    uiMenuAdd(menu, MENU_Exit, langGet(ss, _S"menu_exit"), true);

    CxUiPoint at = self->menubtn->at;
    switch (uiMenuPopup(menu, CxUiWidget(self->menubtn->canvas), at.x, at.y)) {
    case MENU_RunHistory:
        showRunHistory(self);
        break;
    case MENU_LoadPractice:
        loadPractice(self);
        break;
    case MENU_Seed:
        changeSeed(ss, self->win);
        break;
    case MENU_About:
        showAbout(ss);
        break;
    case MENU_Exit:
        cxuiWindowClose(self->win);
        break;
    }
}

// The menu of a tab, or if page is NULL, of a placeholder
void showLayoutMenu(void* ctx, DockNode* node, DockPage* page, CxUiWidget* w, int32 x, int32 y)
{
    MainWin* self = (MainWin*)ctx;
    Subspace* ss  = self->ss;
    Dock* dock    = self->dock;
    UiMenu* menu  = uiMenuCreate();
    UiMenu* add   = uiMenuCreate();
    int32 count   = 0;

    foreach (sarray, idx, DockPage*, p, dock->pages) {
        if (!p->node) {
            uiMenuAdd(add, LAYOUT_AddTab + idx, p->title, true);
            count++;
        }
    }
    if (count > 0)
        uiMenuAddSub(menu, langGet(ss, _S"layoutmenu_addtab"), add);
    else
        uiMenuDestroy(add);

    if (page)
        uiMenuAdd(menu, LAYOUT_RemoveTab, langGet(ss, _S"layoutmenu_removetab"), true);
    uiMenuAdd(menu, LAYOUT_SplitHoriz, langGet(ss, _S"layoutmenu_split_horiz"), true);
    uiMenuAdd(menu, LAYOUT_SplitVert, langGet(ss, _S"layoutmenu_split_vert"), true);
    if (!page)
        uiMenuAdd(menu, LAYOUT_Remove, langGet(ss, _S"layoutmenu_remove"), true);

    int32 choice = uiMenuPopup(menu, w, x, y);
    if (choice == 0)
        return;

    if (choice == LAYOUT_RemoveTab) {
        dockRemovePage(dock, page);
    } else if (choice == LAYOUT_SplitHoriz || choice == LAYOUT_SplitVert) {
        // splitting horizontally makes a vertical bar
        dockSplit(dock, node, choice == LAYOUT_SplitHoriz);
    } else if (choice == LAYOUT_Remove) {
        dockRemoveEmpty(dock, node);
    } else if (choice - LAYOUT_AddTab < saSize(dock->pages)) {
        // before the tab the menu is for
        int32 at = page ? saFind(node->pages, object, page) : -1;
        dockPlace(dock, node, at, dock->pages.a[choice - LAYOUT_AddTab]);
    }
    mainwinSetLayoutDirty(self);
}
