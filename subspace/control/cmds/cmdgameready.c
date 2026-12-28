#include "control/cmds.h"

void cmdGameReady(GameInst* inst, ControlClient* client, ControlMsg* msg, hashtable fields)
{
    withWriteLock (&inst->lock) {
        ginstSetVersion(inst, fields);
    }
    ginstOnGameReady(inst, client);
}
