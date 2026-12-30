#include "quitconfirm.h"
#include <cxui.h>
#include "control/controlserver.h"
#include "gamemgr/gameinst.h"
#include "ui/subspaceui.h"
#include "ui/win/mainwin.h"

enum QuitChoices {
    QUIT_Stay = 1,
    QUIT_Save,
    QUIT_Quit,
};

static bool saveAndQuit(Subspace* ss)
{
    GameInst* inst        = subspaceGame(ss);
    ControlClient* client = inst ? objAcquireFromWeak(ControlClient, inst->client) : NULL;
    bool ret              = client != NULL;
    if (client)
        cclientQueue(client, controlMsgCreate(_S"SaveAndQuit"));

    objRelease(&client);
    objRelease(&inst);
    return ret;
}

bool confirmQuit(Subspace* ss)
{
    int32 choice = cxuiMessageBox(&(CxUiMessageBoxDesc){
        .parent       = ss->ui->mainw->win,
        .title        = langGet(ss, _S"quitconfirm_title"),
        .text         = langGet(ss, _S"quitconfirm"),
        .kind         = CXUI_MB_Warning,
        .buttons      = CXUI_MB_Custom,
        .custom       = { langGet(ss, _S"quitconfirm_stay"),
                          langGet(ss, _S"quitconfirm_save"),
                          langGet(ss, _S"quitconfirm_quit") },
        .cancelButton = QUIT_Stay,
    });

    return choice == QUIT_Quit || (choice == QUIT_Save && saveAndQuit(ss));
}
