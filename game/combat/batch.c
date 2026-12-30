#include "combat.h"
#include <stdarg.h>
#include "control.h"
#include "control/controlclient.h"
#include "ftl/capp.h"
#include "ftl/scorekeeper.h"
#include "ftl/worldmanager.h"

// The entries of a frame, taken apart. The receiver puts the parameters back together from the specs of
// the entries.
static struct {
    bool init;
    int sector;
    int beacons;
    sa_string ids;
    sa_float64 times;
    sa_int32 ints;       // all parameters that aren't strings
    sa_string strings;   // and those that are
} batch;

void combatAdd(LogEntSpec* spec, ...)
{
    int sector  = WorldManager_worldLevel(CApp_world(theApp)) + 1;
    int beacons = max(ScoreKeeper_stats(SKeeper)[1].current, 1);

    if (!batch.init) {
        saInit(&batch.ids, string, 16);
        saInit(&batch.times, float64, 16);
        saInit(&batch.ints, int32, 64);
        saInit(&batch.strings, string, 16);
        batch.init = true;
    }

    // everything in a batch is from the same beacon
    if (sector != batch.sector || beacons != batch.beacons)
        combatFlush();
    batch.sector  = sector;
    batch.beacons = beacons;

    saPush(&batch.ids, strref, (strref)spec->id);
    saPush(&batch.times, float64, gs.gameTime);

    va_list args;
    va_start(args, spec);
    for (int i = 0; i < spec->numParams; i++) {
        if (spec->paramTypes[i] == LP_STRING) {
            strref str = va_arg(args, strref);
            saPush(&batch.strings, strref, str ? str : _S"");
        } else {
            saPush(&batch.ints, int32, va_arg(args, int));
        }
    }
    va_end(args);
}

void combatFlush(void)
{
    if (saSize(batch.ids) == 0)
        return;

    ControlMsg* msg = controlMsgCreate(_S"CombatLog");
    cfieldSet(msg, _S"sector", int32, batch.sector);
    cfieldSet(msg, _S"beacons", int32, batch.beacons);
    htInsert(&msg->fields, strref, _S"ids", stvar, stvar(sarray, batch.ids));
    htInsert(&msg->fields, strref, _S"times", stvar, stvar(sarray, batch.times));
    // an empty array can't be sent
    if (saSize(batch.ints) > 0)
        htInsert(&msg->fields, strref, _S"ints", stvar, stvar(sarray, batch.ints));
    if (saSize(batch.strings) > 0)
        htInsert(&msg->fields, strref, _S"strings", stvar, stvar(sarray, batch.strings));

    // after what the run log has about this frame, but before the end of the run
    msg->priority = 18;
    controlClientQueue(msg);

    saClear(&batch.ids);
    saClear(&batch.times);
    saClear(&batch.ints);
    saClear(&batch.strings);
}
