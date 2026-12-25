#include "subspace.h"
#include <cx/log.h>

#define LOG_SEGMENT_SIZE (1024*1024)
#define LOG_SEGMENTS 5
static LogDest *dest;
LogChannel* gamechan;

bool logOpen(VFS *vfs, string filename)
{
    string pdir = 0;
    pathParent(&pdir, filename);
    vfsCreateAll(vfs, pdir);
    strDestroy(&pdir);

    gamechan             = logChan(_SL("Game"));
    LogTextConfig format = {
        .dateFormat = LOG_DateISOCompact,
        .flags      = LOG_LocalTime | LOG_ShortLevel | LOG_BracketLevel,
    };
    LogFileConfig config = {
        .flags           = LOG_LocalTime,
        .rotateMode      = LOG_RotateSize,
        .rotateSize      = LOG_SEGMENT_SIZE,
        .rotateKeepFiles = LOG_SEGMENTS,
        .rotateKeepTime  = timeS(86400 * 14)
    };
    dest = logfileRegister(LOG_Debug, NULL, vfs, filename, &config, logTextSerializer(&format));
    return dest;
}

bool logClose(void)
{
    logFlush();
    logUnregisterDest(dest);
    dest = NULL;
    return true;
}