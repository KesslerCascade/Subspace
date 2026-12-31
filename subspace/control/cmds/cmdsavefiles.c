#include "backup/backup.h"
#include "control/cmds.h"

void cmdSaveFiles(GameInst* inst, ControlClient* client, ControlMsg* msg, hashtable fields)
{
    backupSaveFiles(inst->ss->backup,
                    inst,
                    cfieldString(fields, _S"save"),
                    cfieldString(fields, _S"folder"),
                    cfieldValD(bool, fields, _S"menu", false));
}
