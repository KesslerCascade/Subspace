#include <cx/container.h>
#include "control/controlclient.h"
#include "feature/featureregistry.h"
#include "gamemgr/gameinst.h"
#include "ui/panel/welcome/welcomepanel.h"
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
    MENU_DataFolder,
    MENU_About,
    MENU_Exit,
    MENU_ResetLayout,
    MENU_Panel,   // the first of one for each page of the dock
};

enum LayoutMenuItems {
    LAYOUT_RemoveTab = 1,
    LAYOUT_Remove,
    LAYOUT_BesideNode,                              // plus a DockSide
    LAYOUT_BesideDock = LAYOUT_BesideNode + 0x10,   // the same
    LAYOUT_AddTab     = LAYOUT_BesideDock + 0x10,   // the first of one for each page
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

static void addPanelMenu(MainWin* self, UiMenu* menu)
{
    Subspace* ss          = self->ss;
    WelcomePanel* welcome = objDynCast(WelcomePanel, self->welcomepanel);
    UiMenu* panels        = uiMenuCreate();

    foreach (sarray, idx, DockPage*, page, self->dock->pages) {
        uiMenuAddCheck(panels, MENU_Panel + idx, page->title, page->node != NULL);
    }
    uiMenuAddSeparator(panels);
    uiMenuAdd(panels, MENU_ResetLayout, langGet(ss, _S"menu_resetlayout"), true);

    // the welcome page takes the place of the panels
    uiMenuAddSub(menu, langGet(ss, _S"menu_panels"), panels, !welcomepanelActive(welcome));
}

static void togglePanel(MainWin* self, int32 idx)
{
    if (idx < 0 || idx >= saSize(self->dock->pages))
        return;

    DockPage* page = self->dock->pages.a[idx];
    if (page->node)
        dockRemovePage(self->dock, page);
    else
        dockShowPage(self->dock, page);
    mainwinSetLayoutDirty(self);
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
    addPanelMenu(self, menu);
    uiMenuAddSeparator(menu);
    if (!strEq(ss->basedir, ss->installdir))
        uiMenuAdd(menu, MENU_DataFolder, langGet(ss, _S"menu_datafolder"), true);
    uiMenuAdd(menu, MENU_About, langGet(ss, _S"menu_about"), true);
    uiMenuAdd(menu, MENU_Exit, langGet(ss, _S"menu_exit"), true);

    CxUiPoint at = self->menubtn->at;
    int32 choice = uiMenuPopup(menu, CxUiWidget(self->menubtn->canvas), at.x, at.y);
    switch (choice) {
    case MENU_RunHistory:
        showRunHistory(self);
        break;
    case MENU_LoadPractice:
        loadPractice(self);
        break;
    case MENU_Seed:
        changeSeed(ss, self->win);
        break;
    case MENU_DataFolder:
        openFolder(ss->basedir);
        break;
    case MENU_About:
        showAbout(ss);
        break;
    case MENU_Exit:
        cxuiWindowClose(self->win);
        break;
    case MENU_ResetLayout:
        mainwinResetLayout(self);
        break;
    default:
        togglePanel(self, choice - MENU_Panel);
        break;
    }
}

static void addMoveMenu(Subspace* ss, UiMenu* menu, Dock* dock, DockNode* node, DockPage* page)
{
    static const struct {
        DockSide side;
        strref bynode;
        strref bydock;
    } sides[] = {
        { DOCK_Left,  _S"layoutmenu_pane_left",  _S"layoutmenu_window_left"   },
        { DOCK_Right, _S"layoutmenu_pane_right", _S"layoutmenu_window_right"  },
        { DOCK_Above, _S"layoutmenu_pane_above", _S"layoutmenu_window_top"    },
        { DOCK_Below, _S"layoutmenu_pane_below", _S"layoutmenu_window_bottom" },
    };
    UiMenu* move = uiMenuCreate();
    bool bynode  = dockCanPlaceBeside(dock, node, page);
    bool bydock  = dockCanPlaceBeside(dock, DockNodeNone, page);

    for (int32 i = 0; i < 4; i++) {
        uiMenuAdd(move, LAYOUT_BesideNode + sides[i].side, langGet(ss, sides[i].bynode), bynode);
    }
    uiMenuAddSeparator(move);
    for (int32 i = 0; i < 4; i++) {
        uiMenuAdd(move, LAYOUT_BesideDock + sides[i].side, langGet(ss, sides[i].bydock), bydock);
    }

    uiMenuAddSub(menu, langGet(ss, _S"layoutmenu_move"), move, bynode || bydock);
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
        uiMenuAddSub(menu, langGet(ss, _S"layoutmenu_addtab"), add, true);
    else
        uiMenuDestroy(add);

    if (page) {
        addMoveMenu(ss, menu, dock, node, page);
        uiMenuAdd(menu, LAYOUT_RemoveTab, langGet(ss, _S"layoutmenu_removetab"), true);
    } else {
        uiMenuAdd(menu, LAYOUT_Remove, langGet(ss, _S"layoutmenu_remove"), node->parent != NULL);
    }

    int32 choice = uiMenuPopup(menu, w, x, y);
    if (choice == 0)
        return;

    if (choice == LAYOUT_RemoveTab) {
        dockRemovePage(dock, page);
    } else if (choice == LAYOUT_Remove) {
        dockRemoveNode(dock, node);
    } else if (choice < LAYOUT_BesideDock) {
        dockPlaceBeside(dock, node, (DockSide)(choice - LAYOUT_BesideNode), page);
    } else if (choice < LAYOUT_AddTab) {
        dockPlaceBeside(dock, DockNodeNone, (DockSide)(choice - LAYOUT_BesideDock), page);
    } else if (choice - LAYOUT_AddTab < saSize(dock->pages)) {
        // before the tab the menu is for
        int32 at = page ? saFind(node->pages, object, page) : -1;
        dockPlace(dock, node, at, dock->pages.a[choice - LAYOUT_AddTab]);
    }
    mainwinSetLayoutDirty(self);
}
