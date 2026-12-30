#include "cx/sys/quit.h"
#include "cx/platform/win.h"
#include "cx/thread/atomic.h"
#include "cx/thread/mutex.h"
#include "cx/utils/lazyinit.h"

static LazyInitState quitInitState;
static Mutex quitLock;
static bool quitInstalled;   // guarded by quitLock

// Set while a kind of request is caught; cleared as one arrives, so the next gets the default
static atomic(bool) quitArmed[QUIT_Session + 1];

// The system calls this on a thread of its own
static BOOL WINAPI quitCtrlHandler(DWORD type)
{
    QuitReason reason;
    switch (type) {
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
        reason = QUIT_Interrupt;
        break;
    case CTRL_CLOSE_EVENT:
        reason = QUIT_Hangup;
        break;
    case CTRL_SHUTDOWN_EVENT:
        reason = QUIT_Session;
        break;
    default:
        // CTRL_LOGOFF_EVENT reaches only services, for any user's logoff, which isn't a request
        // to quit
        return FALSE;
    }

    if (!atomicExchange(bool, &quitArmed[reason], false, AcqRel))
        return FALSE;

    cchainCall(&quitRequestNotify, stvar(int32, reason));

    // The process is ended when the handler returns from these; waiting here gives the program
    // the time the system allows to finish and exit on its own
    if (reason != QUIT_Interrupt)
        Sleep(INFINITE);
    return TRUE;
}

static void quitInit(void* data)
{
    mutexInit(&quitLock);
}

_Success_(return) bool quitCatchRequests(void)
{
    lazyInit(&quitInitState, quitInit, NULL);

    bool ret = true;
    withMutex (&quitLock) {
        if (!quitInstalled)
            quitInstalled = SetConsoleCtrlHandler(quitCtrlHandler, TRUE);
        ret = quitInstalled;
        if (ret) {
            for (int i = QUIT_Interrupt; i <= QUIT_Session; i++)
                atomicStore(bool, &quitArmed[i], true, Release);
        }
    }
    return ret;
}

void quitReleaseRequests(void)
{
    lazyInit(&quitInitState, quitInit, NULL);

    withMutex (&quitLock) {
        for (int i = QUIT_Interrupt; i <= QUIT_Session; i++)
            atomicStore(bool, &quitArmed[i], false, Release);
        if (quitInstalled)
            SetConsoleCtrlHandler(quitCtrlHandler, FALSE);
        quitInstalled = false;
    }
}
