#include <cx/cx.h>
#include <cx/sys.h>
#include <cx/thread.h>
#include <cx/time.h>

#ifdef _PLATFORM_UNIX
#include <signal.h>
#include <unistd.h>
#endif

#define TEST_FILE quittest
#define TEST_FUNCS quittest_funcs
#include "common.h"

#ifdef _PLATFORM_UNIX
typedef struct QuitSeen {
    Event ev;
    atomic(int32) reason;
    atomic(int32) count;
} QuitSeen;

static bool onQuit(stvlist* cvars, stvlist* args)
{
    QuitSeen* seen = (QuitSeen*)stvlNextPtr(cvars);
    int32 reason   = 0;
    stvlNext(args, int32, &reason);
    atomicStore(int32, &seen->reason, reason, Release);
    atomicFetchAdd(int32, &seen->count, 1, AcqRel);
    eventSignal(&seen->ev);
    return true;
}

static void (*handlerOf(int sig))(int)
{
    struct sigaction sa;
    sigaction(sig, NULL, &sa);
    return sa.sa_handler;
}

static int expectRequest(QuitSeen* seen, int sig, QuitReason want)
{
    atomicStore(int32, &seen->count, 0, Release);
    kill(getpid(), sig);
    if (!eventWaitTimeout(&seen->ev, timeS(5)))
        TEST_FAIL(1, _SL("no request reported for signal ${int}"), stvar(int32, sig));
    int32 got = atomicLoad(int32, &seen->reason, Acquire);
    if (got != (int32)want)
        TEST_FAIL(2, _SL("signal ${int} reported as ${int}, expected ${int}"), stvar(int32, sig),
                  stvar(int32, got), stvar(int32, want));
    if (atomicLoad(int32, &seen->count, Acquire) != 1)
        TEST_FAIL(3, _SL("signal ${int} reported more than once"), stvar(int32, sig));
    // caught once: the default is back
    if (handlerOf(sig) != SIG_DFL)
        TEST_FAIL(4, _SL("signal ${int} not back at its default after a request"),
                  stvar(int32, sig));
    return 0;
}

static int test_quit_catch(void)
{
    QuitSeen seen = { 0 };
    int ret       = 0;
    eventInit(&seen.ev);
    cchainAttach(&quitRequestNotify, onQuit, stvar(ptr, &seen));

    if (!quitCatchRequests()) {
        TEST_FAILV(ret, 1, _SL("quitCatchRequests failed"), stvNone);
        goto out;
    }
    if (handlerOf(SIGINT) == SIG_DFL || handlerOf(SIGTERM) == SIG_DFL ||
        handlerOf(SIGHUP) == SIG_DFL) {
        TEST_FAILV(ret, 2, _SL("a signal isn't caught"), stvNone);
        goto out;
    }

    if ((ret = expectRequest(&seen, SIGTERM, QUIT_Terminate)) ||
        (ret = expectRequest(&seen, SIGINT, QUIT_Interrupt)) ||
        (ret = expectRequest(&seen, SIGHUP, QUIT_Hangup)))
        goto out;

    // catching again re-arms
    quitCatchRequests();
    if ((ret = expectRequest(&seen, SIGTERM, QUIT_Terminate)))
        goto out;

    quitCatchRequests();
    quitReleaseRequests();
    if (handlerOf(SIGINT) != SIG_DFL || handlerOf(SIGTERM) != SIG_DFL ||
        handlerOf(SIGHUP) != SIG_DFL)
        TEST_FAILV(ret, 5, _SL("release didn't put the defaults back"), stvNone);

out:
    quitReleaseRequests();
    cchainDetach(&quitRequestNotify, onQuit, 0);
    eventDestroy(&seen.ev);
    return ret;
}

static int test_quit_ignored(void)
{
    QuitSeen seen = { 0 };
    int ret       = 0;
    eventInit(&seen.ev);
    cchainAttach(&quitRequestNotify, onQuit, stvar(ptr, &seen));

    signal(SIGHUP, SIG_IGN);
    quitCatchRequests();
    if (handlerOf(SIGHUP) != SIG_IGN) {
        TEST_FAILV(ret, 1, _SL("an ignored signal was caught"), stvNone);
        goto out;
    }
    kill(getpid(), SIGHUP);
    if (eventWaitTimeout(&seen.ev, timeMS(500)))
        TEST_FAILV(ret, 2, _SL("an ignored signal was reported"), stvNone);

    // the others are still caught
    if (!ret && handlerOf(SIGTERM) == SIG_DFL)
        TEST_FAILV(ret, 3, _SL("SIGTERM not caught beside an ignored SIGHUP"), stvNone);

    quitReleaseRequests();
    if (!ret && (handlerOf(SIGHUP) != SIG_IGN || handlerOf(SIGTERM) != SIG_DFL))
        TEST_FAILV(ret, 4, _SL("release didn't put the previous handling back"), stvNone);

out:
    quitReleaseRequests();
    signal(SIGHUP, SIG_DFL);
    cchainDetach(&quitRequestNotify, onQuit, 0);
    eventDestroy(&seen.ev);
    return ret;
}

static int test_quit_grp(void)
{
    TEST_CHAIN(test_quit_catch, test_quit_ignored);
}

#else

// Console control events would reach every process on the console, ctest included, so only
// catching and releasing are checked here
static int test_quit_grp(void)
{
#ifdef _PLATFORM_WASM
    if (quitCatchRequests())
        TEST_FAIL(1, _SL("quitCatchRequests succeeded on a platform without requests"), stvNone);
#else
    if (!quitCatchRequests())
        TEST_FAIL(1, _SL("quitCatchRequests failed"), stvNone);
    if (!quitCatchRequests())
        TEST_FAIL(2, _SL("quitCatchRequests failed the second time"), stvNone);
    quitReleaseRequests();
#endif
    quitReleaseRequests();
    return 0;
}

#endif

testfunc quittest_funcs[] = {
    { "grp", test_quit_grp },
    { 0,     0             }
};
