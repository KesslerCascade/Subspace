#include "gamemgr/gamestart.h"
#include <cx/container.h>

ProcessHandle gameStart(strref gamepath, strref ftlexe, int32 port, uint32 cookie)
{
    // The control server tells it which FTL to load
    unused_noeval(ftlexe);

    sa_string args;
    string tmp = 0;
    saInit(&args, string, 8);

    saPush(&args, string, _S"-port");
    strFromInt32(&tmp, port, 10);
    saPushC(&args, string, &tmp);

    saPush(&args, string, _S"-cookie");
    strFromInt32(&tmp, cookie >> 16, 16);
    saPushC(&args, string, &tmp);
    strFromInt32(&tmp, cookie & 0xffff, 16);
    saPushC(&args, string, &tmp);

    ProcessHandle ret = procRun((string)gamepath, args);

    strDestroy(&tmp);
    saDestroy(&args);
    return ret;
}
