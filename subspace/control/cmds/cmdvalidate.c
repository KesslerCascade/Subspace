#include "control/cmds.h"
#include "ui/subspaceui.h"

void cmdValidate(GameInst* inst, ControlClient* client, ControlMsg* msg, hashtable fields)
{
    bool result;
    if (!cfieldVal(bool, fields, _S"result", &result))
        return;

    withWriteLock (&inst->lock) {
        if (result) {
            ginstSetVersion(inst, fields);

            stvar val;
            if (htFind(fields, strref, _S"features", stvar, &val, HT_Borrow)) {
                if (stvarIs(&val, sarray)) {
                    sa_string* arr = (sa_string*)&val.data.st_sarray;
                    if (saElemType(*arr) == stType(string)) {
                        string* feats = (string*)arr->a;
                        for (int i = 0; i < saSize(*arr); i++) {
                            ClientFeature* nf = clientfeatureCreate(feats[i]);
                            nf->available     = true;
                            htInsertC(&inst->features, strref, nf->name, object, &nf);
                        }
                    }
                }
            }

            ginstSetStateLocked(inst, GI_Validated);
        } else {
            cfieldVal(int32, fields, _S"reason", &inst->failReason);
            ginstSetStateLocked(inst, GI_Failed);
        }
    }

    ginstOnValidate(inst, client);
}
