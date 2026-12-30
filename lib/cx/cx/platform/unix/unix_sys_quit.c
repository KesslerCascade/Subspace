#include "cx/sys/quit.h"
#include "cx/thread/atomic.h"
#include "cx/thread/mutex.h"
#include "cx/thread/thread.h"
#include "cx/utils/lazyinit.h"

#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <unistd.h>

STR_CONST(kQuitThreadName, "cx quit requests");

static const int quitSignals[]        = { SIGINT, SIGTERM, SIGHUP };
static const QuitReason quitReasons[] = { QUIT_Interrupt, QUIT_Terminate, QUIT_Hangup };
#define NQUITSIGNALS (sizeof(quitSignals) / sizeof(quitSignals[0]))

static LazyInitState quitInitState;
static Mutex quitLock;
static bool quitInitOk;

// The handler only writes the signal number here; the thread reads it and calls the chain.
static int quitPipe[2] = { -1, -1 };
static Thread* quitThread;

// Guarded by quitLock. The handling before the first catch, put back on release.
static bool quitCaught;
static struct sigaction quitPrev[NQUITSIGNALS];
static bool quitIgnored[NQUITSIGNALS];

// A signal that arrived just before a release is dropped rather than reported late.
static atomic(bool) quitActive;

static void quitHandler(int sig)
{
    int saved = errno;
    uint8 b   = (uint8)sig;
    ssize_t r = write(quitPipe[1], &b, 1);
    (void)r;
    errno = saved;
}

static int quitThreadFunc(Thread* self)
{
    struct pollfd pfd = { .fd = quitPipe[0], .events = POLLIN };

    while (!atomicLoad(bool, &self->requestExit, Relaxed)) {
        if (poll(&pfd, 1, 250) <= 0)
            continue;

        uint8 buf[16];
        ssize_t n = read(quitPipe[0], buf, sizeof(buf));
        for (ssize_t i = 0; i < n; i++) {
            for (size_t s = 0; s < NQUITSIGNALS; s++) {
                if (buf[i] == quitSignals[s] && atomicLoad(bool, &quitActive, Acquire))
                    cchainCall(&quitRequestNotify, stvar(int32, quitReasons[s]));
            }
        }
    }
    return 0;
}

static bool setFdFlags(int fd, int fdflags, int flflags)
{
    return fcntl(fd, F_SETFD, fcntl(fd, F_GETFD) | fdflags) == 0 &&
           fcntl(fd, F_SETFL, fcntl(fd, F_GETFL) | flflags) == 0;
}

static void quitInit(void* data)
{
    mutexInit(&quitLock);

    // Not pipe2(), which macOS doesn't have; nothing can fork before this returns anyway
    if (pipe(quitPipe) != 0)
        return;
    // Non-blocking, so the handler can never block on a full pipe
    if (!setFdFlags(quitPipe[0], FD_CLOEXEC, O_NONBLOCK) ||
        !setFdFlags(quitPipe[1], FD_CLOEXEC, O_NONBLOCK)) {
        close(quitPipe[0]);
        close(quitPipe[1]);
        quitPipe[0] = quitPipe[1] = -1;
        return;
    }

    // A system thread, so cx's exit hook stops it with the others
    quitThread = thrCreate(quitThreadFunc, kQuitThreadName, stvNone);
    if (!quitThread)
        return;
    thrRegisterSysThread(quitThread);
    quitInitOk = true;
}

_Success_(return) bool quitCatchRequests(void)
{
    lazyInit(&quitInitState, quitInit, NULL);
    if (!quitInitOk)
        return false;

    bool ret = true;
    withMutex (&quitLock) {
        for (size_t i = 0; i < NQUITSIGNALS; i++) {
            if (!quitCaught) {
                sigaction(quitSignals[i], NULL, &quitPrev[i]);
                quitIgnored[i] = (quitPrev[i].sa_handler == SIG_IGN);
            }
            if (quitIgnored[i])
                continue;

            struct sigaction sa = { 0 };
            sa.sa_handler       = quitHandler;
            sa.sa_flags         = SA_RESTART | SA_RESETHAND;
            sigemptyset(&sa.sa_mask);
            if (sigaction(quitSignals[i], &sa, NULL) != 0)
                ret = false;
        }
        quitCaught = true;
        atomicStore(bool, &quitActive, true, Release);
    }
    return ret;
}

void quitReleaseRequests(void)
{
    if (!quitInitOk)
        return;

    withMutex (&quitLock) {
        if (quitCaught) {
            atomicStore(bool, &quitActive, false, Release);
            for (size_t i = 0; i < NQUITSIGNALS; i++) {
                if (!quitIgnored[i])
                    sigaction(quitSignals[i], &quitPrev[i], NULL);
            }
            quitCaught = false;
        }
    }
}
