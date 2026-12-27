#include "control/cmds.h"
#include "run/logspec.h"
#include "run/runinfo.h"

// Gets an array field without copying it; it belongs to the message
static bool findArray(_Out_ stvar* out, hashtable fields, _In_opt_ strref name, stype elemtype)
{
    return htFind(fields, strref, name, stvar, out, HT_Borrow) && stvarIs(out, sarray) &&
        stEq(saElemType(out->data.st_sarray), elemtype);
}

// The entries of one frame. Their parameters come in two arrays, one of numbers and one of strings, in
// the order of the entries.
void cmdCombatLog(GameInst* inst, ControlClient* client, ControlMsg* msg, hashtable fields)
{
    RunInfo* run = ginstRun(inst);
    // can't do anything without a run in progress
    if (!run)
        return;

    int32 sector    = cfieldValD(int32, fields, _S"sector", 0);
    int32 beacons   = cfieldValD(int32, fields, _S"beacons", 0);
    CombatEnt* ents = NULL;

    stvar idvar, timevar, intvar, strvar;
    if (sector == 0 || beacons == 0 || !findArray(&idvar, fields, _S"ids", stType(string)) ||
        !findArray(&timevar, fields, _S"times", stType(float64)))
        goto out;

    sa_string* ids    = (sa_string*)&idvar.data.st_sarray;
    sa_float64* times = (sa_float64*)&timevar.data.st_sarray;
    int32 count       = saSize(*ids);

    // either is left out if there is nothing in it
    int32* ints    = NULL;
    string* strs   = NULL;
    int32 intsleft = 0, strsleft = 0;
    if (findArray(&intvar, fields, _S"ints", stType(int32))) {
        ints     = ((sa_int32*)&intvar.data.st_sarray)->a;
        intsleft = saSize(intvar.data.st_sarray);
    }
    if (findArray(&strvar, fields, _S"strings", stType(string))) {
        strs     = ((sa_string*)&strvar.data.st_sarray)->a;
        strsleft = saSize(strvar.data.st_sarray);
    }

    if (count == 0 || saSize(*times) != count)
        goto bad;

    ents = xaAlloc(count * sizeof(CombatEnt), XA_Zero);
    for (int i = 0; i < count; i++) {
        LogEntSpec* spec = logSpecFind(ids->a[i]);
        if (!spec || !spec->combat)
            goto bad;

        ents[i].spec     = spec;
        ents[i].gametime = times->a[i];
        for (int j = 0; j < spec->numParams; j++) {
            if (spec->paramTypes[j] == LP_STRING) {
                if (strsleft-- <= 0)
                    goto bad;
                ents[i].params[j] = stvar(strref, *strs++);
            } else {
                if (intsleft-- <= 0)
                    goto bad;
                ents[i].params[j] = stvar(int32, *ints++);
            }
        }
    }
    if (intsleft != 0 || strsleft != 0)
        goto bad;

    runinfoCombatLog(run, sector, beacons, msg->hdr.timestamp, ents, count);
    goto out;

bad:
    // the entries can't be told apart if one of them isn't known
    logFmt(Warn, _S"Dropped ${int} combat log entries that don't make sense", stvar(int32, count));

out:
    xaFree(ents);
    objRelease(&run);
}
