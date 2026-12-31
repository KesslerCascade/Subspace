#include "cmds.h"
#include "control/controlclient.h"
#include "test/testdriver.h"

#define DECLCMD(cmdname) void cmd##cmdname(ControlMsg* msg, hashtable fields)

DECLCMD(ClearToStart);
DECLCMD(EnableFeature);
DECLCMD(FeatureSettings);
DECLCMD(BindKey);
DECLCMD(SaveAndQuit);
DECLCMD(RunTrackerUpd);
DECLCMD(LoadPractice);
DECLCMD(Language);

#define REGCMD(cmdname) controlClientRegister(_S #cmdname, cmd##cmdname)

void registerCmds()
{
    REGCMD(ClearToStart);
    REGCMD(EnableFeature);
    REGCMD(FeatureSettings);
    REGCMD(BindKey);
    REGCMD(SaveAndQuit);
    REGCMD(RunTrackerUpd);
    REGCMD(LoadPractice);
    REGCMD(Language);

#ifdef SUBSPACE_TEST
    registerTestCmds();
#endif
}
