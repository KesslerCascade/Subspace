#include "control/cmds.h"
#include "feature/featureregistry.h"
#include "feature/quantumslipstream/quantumslipstream.h"
#include "gamemgr/gamemgr.h"

void cmdGameStart(GameInst* inst, ControlClient* client, ControlMsg* msg, hashtable fields)
{
    if (inst)
        return;   // why is an already registered instance sending GameStart??

    Subspace* ss = client->ss;

    uint32 cookie = cfieldValD(uint32, fields, _S"cookie", 0);

    // link up the game instance and the cookie
    inst = cookie != 0 ? gmgrAcquireByCookie(ss->gmgr, cookie) : NULL;
    if (!inst && ss->devmode && cookie == 0xDEADBEEF) {
        // special cookie for manually running a client in dev mode.
        // in this case we create one when it connects
        inst = ginstCreateForClient(ss->gmgr, client, cookie);
        // use the default FTL executable for it
        ssdStringOut(ss->settings, _S"ftl/exe", &inst->exepath);
        gmgrReg(ss->gmgr, inst);

        QuantumSlipstream* qs = fregGet(QuantumSlipstream, ss->freg);
        string ftldat         = 0;
        pathParent(&ftldat, inst->exepath);
        pathJoin(&ftldat, ftldat, FTLDAT_FILENAME);
        if (qs)
            quantumslipstreamOverlayFor(qs, &inst->overlay, ftldat);
        strDestroy(&ftldat);

        // set this client as the focused instance
        subspaceSetGame(ss, inst);
    }

    if (inst) {
        // link the instance and client together
        objDestroyWeak(&client->inst);
        objDestroyWeak(&inst->client);
        client->inst = objGetWeak(GameInst, inst);
        inst->client = objGetWeak(ControlClient, client);
    }

    if (inst && !strEmpty(inst->exepath)) {
        string saveovr = 0;
        ssdStringOut(ss->settings, _S"ftl/saveoverride", &saveovr);
        int nargs = strEmpty(saveovr) ? 4 : 5;

        ControlMsg* rmsg  = controlMsgCreate(_S"Launch");
        string tmpstr     = 0;
        rmsg->hdr.replyid = msg->hdr.msgid;
        cfieldSet(rmsg, _S"launchmode", int32, inst->mode);

        pathParent(&tmpstr, inst->exepath);
        pathToPlatform(&tmpstr, tmpstr);
        cfieldSet(rmsg, _S"gamedir", string, tmpstr);

        pathFilename(&tmpstr, inst->exepath);
        pathToPlatform(&tmpstr, tmpstr);
        cfieldSet(rmsg, _S"gameprogram", string, tmpstr);

        pathToPlatform(&tmpstr, inst->exepath);
        cfieldSet(rmsg, _S"gamepath", string, tmpstr);

        if (!strEmpty(inst->overlay)) {
            pathToPlatform(&tmpstr, inst->overlay);
            cfieldSet(rmsg, _S"overlay", string, tmpstr);
        }

        if (!strEmpty(saveovr)) {
            if (strEq(saveovr, SAVEOVERRIDE_USER)) {
                strDup(&tmpstr, _S"user/");
            } else if (strEq(saveovr, SAVEOVERRIDE_SUBSPACE)) {
                strConcat(&tmpstr, ss->basedir, SAVEDIR_FILENAME);
                pathToPlatform(&tmpstr, tmpstr);
            } else {
                pathMakeAbsolute(&saveovr, saveovr);
                pathToPlatform(&tmpstr, saveovr);
            }
            cfieldSet(rmsg, _S"saveoverride", string, tmpstr);
        }

        strDestroy(&saveovr);
        strDestroy(&tmpstr);
        cclientQueue(client, rmsg);
    } else {
        if (!inst) {
            logFmt(Warn,
                   _S"Game connected with invalid cookie ${uint(hex,min:8)}",
                   stvar(uint32, cookie));
        }

        // Something wrong with this client, tell it to exit
        ControlMsg* rmsg  = controlMsgCreate(_S"Exit");
        rmsg->hdr.replyid = msg->hdr.msgid;
        cclientQueue(client, rmsg);
    }
}
