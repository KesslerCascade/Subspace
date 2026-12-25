#include "cx/sys/quit.h"

// Nothing outside a browser program asks it to quit

_Success_(return) bool quitCatchRequests(void)
{
    return false;
}

void quitReleaseRequests(void)
{
}
