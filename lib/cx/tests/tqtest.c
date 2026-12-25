#include <stdio.h>
#include <cx/string.h>
#include <cx/string/strtest.h>
#include <cx/taskqueue.h>
#include <cx/log/logmembuf.h>
#include <cx/container/foreach.h>
#include <cx/taskqueue/requires/taskrequiresgate.h>
#include <cx/taskqueue/resource/trmutex.h>
#include <cx/taskqueue/resource/trfifo.h>
#include <cx/taskqueue/resource/trlifo.h>
#include "tqtestobj.h"
#if defined(_PLATFORM_WIN)
#include <cx/platform/win.h>
#endif

#define TEST_FILE tqtest
#define TEST_FUNCS tqtest_funcs
#include "common.h"

static atomic(intptr) accum1;
static atomic(intptr) accum2;
static Event notifyev;

#define NUM_TASK_TEST 50000

static int test_tqtest_task(void)
{
    int ret = 0;
    int total = 0, total2 = 0;
    sa_TQTest1 ttasks;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    conf.flags |= TQ_NoComplex;
    TaskQueue *q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    saInit(&ttasks, object, NUM_TASK_TEST);

    eventInit(&notifyev);

    // create tasks
    for(int i = 0; i < NUM_TASK_TEST; i++) {
        int n1 = rand(), n2 = rand();
        total += n1 + n2;
        TQTest1 *t = tqtest1Create(n1, n2, &notifyev);
        if(t) {
            saPushC(&ttasks, object, &t);
        } else {
            TEST_FAILV(ret, 1, _SL("tqtest1Create failed at i=${int}"), stvar(int32, i));
        }
    }

    // run tasks
    int ntasks = saSize(ttasks);
    for(int i = 0; i < ntasks; i++) {
        tqAdd(q, ttasks.a[i]);
    }

    // wait for tasks
    int64 timeStart = clockTimer();
    for(;;) {
        bool done = true;
        for(int i = 0; i < ntasks; i++) {
            switch(btaskState(ttasks.a[i])) {
            case TASK_Succeeded:
                break;
            case TASK_Failed:
                TEST_FAILV(ret, 1, _SL("task failed at i=${int}"), stvar(int32, i));
                break;
            default:
                done = false;
            }
        }

        if(done)
            break;

        eventWaitTimeout(&notifyev, timeS(3));
        if(clockTimer() - timeStart > timeS(60)) {
            TEST_FAILV(ret, 1, _SL("timed out waiting for tasks: elapsed=${uint}us > 60000000us"),
                       stvar(uint64, (uint64)(clockTimer() - timeStart)));
            break;
        }
    }

    eventDestroy(&notifyev);
    tqShutdown(q, timeS(60));
    tqRelease(&q);

    for(int i = 0; i < ntasks; i++) {
        if(btaskState(ttasks.a[i]) != TASK_Succeeded)
            TEST_FAILV(ret, 1, _SL("btaskState(ttasks.a[i]) != TASK_Succeeded"), stvNone);
        total2 += ttasks.a[i]->total;
    }

    if(total != total2)
        TEST_FAILV(ret, 1, _SL("total=${int} != total2=${int}"), stvar(int32, total), stvar(int32, total2));

    saDestroy(&ttasks);

    return ret;
}

static int test_tqtest_failure(void)
{
    int ret = 0;
    int nsuc = 0, nfail = 0;
    sa_TQTestFail ttasks;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    conf.flags |= TQ_NoComplex;
    TaskQueue *q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    saInit(&ttasks, object, NUM_TASK_TEST);

    eventInit(&notifyev);

    // create tasks
    for(int i = 0; i < NUM_TASK_TEST; i++) {
        TQTestFail *t = tqtestfailCreate(i, &notifyev);
        if(t) {
            saPushC(&ttasks, object, &t);
        } else {
            TEST_FAILV(ret, 1, _SL("tqtestfailCreate failed at i=${int}"), stvar(int32, i));
        }
    }

    // run tasks
    int ntasks = saSize(ttasks);
    for(int i = 0; i < ntasks; i++) {
        tqAdd(q, ttasks.a[i]);
    }

    // wait for tasks
    int64 timeStart = clockTimer();
    for(;;) {
        bool done = true;
        for(int i = 0; i < ntasks; i++) {
            switch(btaskState(ttasks.a[i])) {
            case TASK_Succeeded:
            case TASK_Failed:
                break;
            default:
                done = false;
            }
        }

        if(done)
            break;

        eventWaitTimeout(&notifyev, timeS(3));
        if(clockTimer() - timeStart > timeS(60)) {
            TEST_FAILV(ret, 1, _SL("timed out waiting for tasks: elapsed=${uint}us > 60000000us"),
                       stvar(uint64, (uint64)(clockTimer() - timeStart)));
            break;
        }
    }

    tqShutdown(q, timeS(60));
    tqRelease(&q);
    eventDestroy(&notifyev);

    for(int i = 0; i < ntasks; i++) {
        if(btaskState(ttasks.a[i]) == TASK_Succeeded)
            nsuc++;
        else if(btaskState(ttasks.a[i]) == TASK_Failed)
            nfail++;
    }

    if(nsuc != ntasks / 2 || nfail != ntasks / 2)
        TEST_FAILV(ret, 1, _SL("nsuc != ntasks / 2 || nfail != ntasks / 2"), stvNone);

    saDestroy(&ttasks);

    return ret;
}

static int test_tqtest_concurrency(bool dedicated)
{
    int ret = 0;
    int total = 0;
    int accum = 0;
    int count = 0;

    TaskQueueConfig conf = { 0 };
    conf.pool.wInitial = 8;
    conf.pool.wIdle      = 8;
    conf.pool.wBusy      = 16;
    conf.pool.wMax       = 64;
    conf.pool.tIdle      = timeS(1);
    conf.pool.tRampUp    = timeMS(2);
    conf.pool.tRampDown  = timeMS(50);
    conf.flags |= TQ_NoComplex | (dedicated ? TQ_ManagerThread : 0);
    TaskQueue* spmc = tqCreate(_S"SPMC Test", &conf);
    if(!spmc || !tqStart(spmc))
        TEST_FAIL(1, _SL("!spmc || !tqStart(spmc)"), stvNone);

    conf.pool.wInitial = 1;
    conf.pool.wIdle    = 1;
    conf.pool.wBusy    = 1;
    conf.pool.wMax     = 1;
    conf.pool.tIdle    = 0;
    conf.pool.tRampUp  = 0;
    conf.pool.tRampDown = 0;
    TaskQueue *mpsc = tqCreate(_S"MPSC Test", &conf);
    if(!mpsc || !tqStart(mpsc))
        TEST_FAIL(1, _SL("!mpsc || !tqStart(mpsc)"), stvNone);

    eventInit(&notifyev);

    // fire off some tasks into the input queue
    for(int i = 0; i < NUM_TASK_TEST; i++) {
        int n1 = rand(), n2 = rand();
        total += n1 + n2;
        TQTestCC1 *t = tqtestcc1Create(n1, n2, mpsc, &accum, &count, &notifyev);
        tqRun(spmc, &t);
    }

    // wait for tasks
    int64 timeStart = clockTimer();
    while(count < NUM_TASK_TEST) {
        eventWaitTimeout(&notifyev, timeS(3));
        if(clockTimer() - timeStart > timeS(60)) {
            TEST_FAILV(ret, 1, _SL("timed out waiting for tasks: elapsed=${uint}us > 60000000us"),
                       stvar(uint64, (uint64)(clockTimer() - timeStart)));
            break;
        }
    }

    eventDestroy(&notifyev);
    tqShutdown(spmc, timeS(60));
    tqRelease(&spmc);
    tqShutdown(mpsc, timeS(60));
    tqRelease(&mpsc);

    if(total != accum)
        TEST_FAILV(ret, 1, _SL("total=${int} != accum=${int}"), stvar(int32, total), stvar(int32, accum));

    return ret;
}

static int test_tqtest_concurrency_inworker(void)
{
    return test_tqtest_concurrency(false);
}

static int test_tqtest_concurrency_dedicated(void)
{
    return test_tqtest_concurrency(true);
}

static bool tqtest_callcb(stvlist *cvars, stvlist *args)
{
    atomicFetchAdd(intptr, &accum1, stvlAt(cvars, 0, intptr), Relaxed);
    atomicFetchAdd(intptr, &accum2, 1, AcqRel);
    eventSignal(&notifyev);
    return true;
}

#define NUM_CALL_TEST 50000

static int test_tqtest_call(void)
{
    TaskQueueConfig conf;
    int ret = 0;
    intptr total = 0;

    eventInit(&notifyev);
    atomicStore(intptr, &accum1, 0, Relaxed);
    atomicStore(intptr, &accum2, 0, Relaxed);

    tqPresetBalanced(&conf);
    TaskQueue *q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    for(int i = 0; i < NUM_CALL_TEST; i++) {
        intptr rnum = rand() % 255;
        total += rnum;
        tqCall(q, closureCreate(tqtest_callcb, stvar(intptr, rnum)));
    }

    int64 timeStart = clockTimer();
    while(atomicLoad(intptr, &accum2, Acquire) < NUM_CALL_TEST) {
        eventWaitTimeout(&notifyev, timeS(3));
        if(clockTimer() - timeStart > timeS(60)) {
            TEST_FAILV(ret, 1, _SL("timed out waiting for tasks: elapsed=${uint}us > 60000000us"),
                       stvar(uint64, (uint64)(clockTimer() - timeStart)));
            break;
        }
    }

    tqShutdown(q, timeS(60));

    if(atomicLoad(intptr, &accum1, Acquire) != total)
        TEST_FAILV(ret, 1, _SL("atomicLoad(intptr, &accum1, Acquire) != total"), stvNone);

    tqRelease(&q);

    eventDestroy(&notifyev);

    return ret;
}

#define NUM_SCHED_STEPS 10

static int is_monitor_test = 0;
static LogChannel* monchan;
atomic(int32) tqtests_order;

static bool sched_oncomplete(stvlist *cvars, stvlist *args)
{
    atomic(int32) *nsucceed;
    Task *task;

    nsucceed = stvlNextPtr(cvars);
    task = stvlNextObj(args, Task);
    if(!(nsucceed && task))
        return false;

    if(btaskState(task) == TASK_Succeeded) {
        atomicFetchAdd(int32, nsucceed, 1, AcqRel);
    }

    return true;
}

static int test_tqtest_sched(void)
{
    int ret = 0;
    sa_TQTestSched dtasks;
    atomic(int32) nsucceed = atomicInit(0);

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    if(is_monitor_test) {
        conf.monitor.mInterval = timeMS(5);
        conf.monitor.mTaskStalled = timeMS(110);
        conf.monitor.mTaskRunning = timeMS(60);
        conf.monitor.mTaskWaiting = timeMS(20);
        conf.monitor.mSuppress    = timeMS(50);
        conf.monitor.mLogChan     = monchan;
        conf.flags |= TQ_Monitor | (is_monitor_test == 2 ? TQ_ManagerThread : 0);
    }
    conf.pool.wInitial = 4;
    conf.pool.wIdle    = 4;
    conf.pool.wBusy    = 4;
    conf.pool.wMax     = 4;
    TaskQueue *q = tqCreate(_S"Test", &conf);

    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    saInit(&dtasks, object, NUM_SCHED_STEPS);

    atomicStore(int32, &tqtests_order, 0, Relaxed);
    eventInit(&notifyev);

    // create tasks
    int64 dtime = timeMS(20);
    for(int i = 0; i < NUM_SCHED_STEPS; i++) {
        TQTestS1 *s1 = tqtests1Create(i, dtime, &notifyev);
        TQTestS2 *s2 = tqtests2Create(s1, &notifyev);

        // completion callbacks
        cchainAttach(&s1->oncomplete, sched_oncomplete, stvar(ptr, &nsucceed));
        cchainAttach(&s2->oncomplete, sched_oncomplete, stvar(ptr, &nsucceed));

        saPushC(&dtasks, object, &s2);           // run them in reverse order to test inversion
        saPushC(&dtasks, object, &s1);
        dtime += timeMS(20);
    }

    TQDelayTest *dlt = tqdelaytestCreate(timeMS(150));
    tqRun(q, &dlt);

    // run tasks
    int ntasks = saSize(dtasks);
    for(int i = 0; i < ntasks; i++) {
        tqAdd(q, dtasks.a[i]);
    }

    // wait for tasks
    int64 timeStart = clockTimer();
    for(;;) {
        bool done = true;
        for(int i = 0; i < ntasks; i++) {
            switch(btaskState(dtasks.a[i])) {
            case TASK_Succeeded:
                break;
            case TASK_Failed:
                TEST_FAILV(ret, 1, _SL("task failed at i=${int}"), stvar(int32, i));
                break;
            default:
                done = false;
            }
        }

        if(done)
            break;

        eventWaitTimeout(&notifyev, timeS(3));
        if(clockTimer() - timeStart > timeS(60)) {
            TEST_FAILV(ret, 1, _SL("timed out waiting for tasks: elapsed=${uint}us > 60000000us"),
                       stvar(uint64, (uint64)(clockTimer() - timeStart)));
            break;
        }
    }

    eventDestroy(&notifyev);
    tqShutdown(q, timeS(60));
    tqRelease(&q);

    for(int i = 0; i < ntasks; i++) {
        if(btaskState(dtasks.a[i]) != TASK_Succeeded)
            TEST_FAILV(ret, 1, _SL("btaskState(dtasks.a[i]) != TASK_Succeeded"), stvNone);
    }

    if(atomicLoad(int32, &nsucceed, Acquire) != NUM_SCHED_STEPS * 2)
        TEST_FAILV(ret, 1, _SL("atomicLoad(int32, &nsucceed, Acquire) != NUM_SCHED_STEPS * 2"), stvNone);

    saDestroy(&dtasks);

    return ret;
}

static int test_tqtest_monitor(bool dedicated)
{
    monchan = logDeclareChan(_S"MonitorTest", 0);
    LogMembufData *mbuf = logmembufData(logmembufRegister(LOG_Diag, _S"MonitorTest", 65536, NULL));

    // reuse the sched test, but with the monitor enabled
    is_monitor_test = dedicated ? 2 : 1;
    int ret = test_tqtest_sched();
    is_monitor_test = false;

    logFlush();

    if(mbuf->buf[0] == 0)
        TEST_FAILV(ret, 1, _SL("mbuf->buf[0] == 0"), stvNone);

    logShutdown();

    return ret;
}

static int test_tqtest_monitor_inworker(void)
{
    return test_tqtest_monitor(false);
}

static int test_tqtest_monitor_dedicated(void)
{
    return test_tqtest_monitor(true);
}

static bool signal_oncomplete(stvlist* cvars, stvlist* args)
{
    Event *ev;

    ev = stvlNextPtr(cvars);
    if (!ev)
        return false;

    eventSignal(ev);
    return true;
}

#define NUM_DEPEND_TASKS 50000
#define NUM_DEPEND_TASKS2 250

// This also tests deferred tasks
static int test_tqtest_depend(void)
{
    Event notifyev;
    Event dummy;
    int ret = 0;

    atomicStore(int32, &tqtests_order, 0, Relaxed);
    eventInit(&notifyev);
    eventInit(&dummy);

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    conf.pool.wInitial = 2;
    conf.pool.wIdle    = 2;
    conf.pool.wBusy    = 3;
    conf.pool.wMax     = 16;
    TaskQueue* q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    TQMTest *tqmtest = tqmtestCreate(&notifyev);

    // create tasks
    int64 dtime = timeMS(20);
    for (int i = 0; i < NUM_SCHED_STEPS; i++) {
        TQTestS1 *d1 = tqtests1Create(i, dtime, &dummy);
        TQTestS2 *d2 = tqtests2Create(d1, &dummy);

        ctaskDependOn(tqmtest, d2);
        ctaskDependOn(tqmtest, d1);
        ctaskDependOn(d2, d1);
        tqAdd(q, d1);
        tqAdd(q, d2);
        objRelease(&d1);
        objRelease(&d2);

        dtime += timeMS(20);
    }

    // start half now, half after tqmtest
    sa_TQTest1 later;
    saInit(&later, object, NUM_DEPEND_TASKS / 2);
    for (int i = 0; i < NUM_DEPEND_TASKS; i++) {
        TQTest1 *t = tqtest1Create(1, 1, &dummy);
        ctaskDependOn(tqmtest, t);
        if ((i & 1) == 0)
            tqAdd(q, t);
        else
            saPush(&later, object, t);
        objRelease(&t);
    }

    tqAdd(q, tqmtest);

    foreach(sarray, idx, TQTest1*, lt, later)
    {
        tqAdd(q, lt);
    }
    saDestroy(&later);

    if(!eventWaitTimeout(&notifyev, timeS(60)))
        TEST_FAILV(ret, 1, _SL("!eventWaitTimeout(&notifyev, timeS(60))"), stvNone);

    if(saSize(tqmtest->_requires) != 0)
        TEST_FAILV(ret, 1, _SL("saSize(tqmtest->_requires) != 0"), stvNone);

    if(!taskSucceeded(tqmtest))
        TEST_FAILV(ret, 1, _SL("!taskSucceeded(tqmtest)"), stvNone);

    objRelease(&tqmtest);

    // Test depending on a failed task
    tqmtest = tqmtestCreate(&dummy);
    cchainAttach(&tqmtest->oncomplete, signal_oncomplete, stvar(ptr, &notifyev));

    saInit(&later, object, NUM_DEPEND_TASKS * 2);
    for (int i = 0; i < NUM_DEPEND_TASKS2; i++) {
        TQTest1* t = tqtest1Create(1, 1, &dummy);
        ctaskDependOn(tqmtest, t);
        saPushC(&later, object, &t);
    }
    for (int i = 0; i < NUM_DEPEND_TASKS2; i++) {
        TQTestFail* t = tqtestfailCreate(i, &dummy);
        ctaskDependOn(tqmtest, t);
        saPushC(&later, object, &t);
    }

    tqAdd(q, tqmtest);

    foreach (sarray, idx, TQTest1*, lt, later) {
        tqAdd(q, lt);
    }
    saDestroy(&later);

    if (!eventWaitTimeout(&notifyev, timeS(60)))
        TEST_FAILV(ret, 1, _SL("!eventWaitTimeout(&notifyev, timeS(60))"), stvNone);
    if (!taskFailed(tqmtest))
        TEST_FAILV(ret, 1, _SL("!taskFailed(tqmtest)"), stvNone);

    objRelease(&tqmtest);

    eventDestroy(&dummy);
    eventDestroy(&notifyev);

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    return ret;
}

#define NUM_REQUIRES_TASKS 10000
static ReqTestState rts;
static ReqTestState2 rts2;

static int test_tqtest_reqmutex(void)
{
    int ret = 0;

    memset(&rts, 0, sizeof(rts));
    rts.target_count = NUM_REQUIRES_TASKS;
    eventInit(&rts.notify);

    int sum = 0, xor = 0;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    TaskQueue* q       = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    TRMutex* trmtx = trmutexCreate();
    srand((unsigned int)time(NULL));

    for (int i = 0; i < NUM_REQUIRES_TASKS; i++) {
        int randval      = rand() % 256 + 1;
        sum += randval;
        xor ^= randval;
        TQRTestMtx* task = tqrtestmtxCreate(&rts, randval);
        ctaskRequireResource(task, trmtx);
        tqRun(q, &task);
    }

    if (!eventWaitTimeout(&rts.notify, timeS(60)))
        TEST_FAILV(ret, 1, _SL("!eventWaitTimeout(&rts.notify, timeS(60))"), stvNone);

    if (atomicLoad(bool, &rts.fail, Relaxed) || rts.count != NUM_REQUIRES_TASKS || rts.sum != sum ||
        rts.xor != xor)
        TEST_FAILV(ret, 1,
                   _SL("rts: fail=${int} count=${int} sum=${int} xor=${int} (want count=${int} sum=${int} xor=${int})"),
                   stvar(int32, (int32)atomicLoad(bool, &rts.fail, Relaxed)), stvar(int32, rts.count),
                   stvar(int32, rts.sum), stvar(int32, rts.xor), stvar(int32, NUM_REQUIRES_TASKS),
                   stvar(int32, sum), stvar(int32, xor));

    objRelease(&trmtx);
    eventDestroy(&rts.notify);

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    return ret;
}

static int test_tqtest_reqfifo(void)
{
    int ret = 0;

    memset(&rts, 0, sizeof(rts));
    rts.target_count = NUM_REQUIRES_TASKS;
    rts.product      = 1;
    rts.seq          = -1;
    eventInit(&rts.notify);

    int sum = 0, product = 1;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    TaskQueue* q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    TRFifo* trfifo = trfifoCreate();
    srand((unsigned int)time(NULL));

    sa_TQRTestFifo tasks;
    saInit(&tasks, object, NUM_REQUIRES_TASKS);
    for (int i = 0; i < NUM_REQUIRES_TASKS; i++) {
        int randval      = rand() % 256 + 1;
        sum += randval;
        product = (product * randval) % 0xfffffffe + 1;
        TQRTestFifo* task = tqrtestfifoCreate(&rts, i, randval);
        ctaskRequireResource(task, trfifo);

        // start a few tasks now
        if (i < NUM_REQUIRES_TASKS / 2 || i % 3 == 0) {
            tqRun(q, &task);
        } else {
            saPushC(&tasks, object, &task);
        }
    }

    // start the rest of the tasks
    foreach(sarray, idx, TQRTestFifo*, task, tasks) {
        tqAdd(q, task);
    }
    saDestroy(&tasks);

    if (!eventWaitTimeout(&rts.notify, timeS(60)))
        TEST_FAILV(ret, 1, _SL("!eventWaitTimeout(&rts.notify, timeS(60))"), stvNone);

    if (atomicLoad(bool, &rts.fail, Relaxed) || rts.count != NUM_REQUIRES_TASKS || rts.sum != sum ||
        rts.product != product || rts.seq != NUM_REQUIRES_TASKS - 1)
        TEST_FAILV(ret, 1,
                   _SL("rts: fail=${int} count=${int} sum=${int} product=${int} seq=${int} (want count=${int} sum=${int} product=${int} seq=${int})"),
                   stvar(int32, (int32)atomicLoad(bool, &rts.fail, Relaxed)), stvar(int32, rts.count),
                   stvar(int32, rts.sum), stvar(int32, rts.product), stvar(int32, rts.seq),
                   stvar(int32, NUM_REQUIRES_TASKS), stvar(int32, sum), stvar(int32, product),
                   stvar(int32, NUM_REQUIRES_TASKS - 1));

    objRelease(&trfifo);
    eventDestroy(&rts.notify);

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    return ret;
}

static int test_tqtest_reqlifo(void)
{
    int ret = 0;

    memset(&rts, 0, sizeof(rts));
    rts.target_count = NUM_REQUIRES_TASKS;
    rts.seq          = NUM_REQUIRES_TASKS;
    eventInit(&rts.notify);

    int sum = 0, xor = 0;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    TaskQueue *q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    TRLifo* trlifo = trlifoCreate();
    srand((unsigned int)time(NULL));

    sa_TQRTestLifo earlytasks;
    sa_TQRTestLifo tasks;
    saInit(&earlytasks, object, NUM_REQUIRES_TASKS);
    saInit(&tasks, object, NUM_REQUIRES_TASKS);
    for (int i = 0; i < NUM_REQUIRES_TASKS; i++) {
        int randval      = rand() % 256 + 1;
        sum += randval;
        xor ^= randval;
        TQRTestLifo* task = tqrtestlifoCreate(&rts, i, randval);
        ctaskRequireResource(task, trlifo);

        if (i % 7 == 0) {
            saPushC(&earlytasks, object, &task);
        } else {
            saPushC(&tasks, object, &task);
        }
    }

   // start a few tasks (that can't run yet) early
    foreach(sarray, idx, TQRTestLifo*, task, earlytasks) {
        tqAdd(q, task);
    }

    // start the rest of the tasks in the "correct" order
    for (int i = saSize(tasks) - 1; i >= 0; --i) {
        tqAdd(q, tasks.a[i]);
    }

    saDestroy(&earlytasks);
    saDestroy(&tasks);

    if (!eventWaitTimeout(&rts.notify, timeS(60)))
        TEST_FAILV(ret, 1, _SL("!eventWaitTimeout(&rts.notify, timeS(60))"), stvNone);

    if (atomicLoad(bool, &rts.fail, Relaxed) || rts.count != NUM_REQUIRES_TASKS || rts.sum != sum ||
        rts.xor != xor || rts.seq != 0)
        TEST_FAILV(ret, 1,
                   _SL("rts: fail=${int} count=${int} sum=${int} xor=${int} seq=${int} (want count=${int} sum=${int} xor=${int} seq=0)"),
                   stvar(int32, (int32)atomicLoad(bool, &rts.fail, Relaxed)), stvar(int32, rts.count),
                   stvar(int32, rts.sum), stvar(int32, rts.xor), stvar(int32, rts.seq),
                   stvar(int32, NUM_REQUIRES_TASKS), stvar(int32, sum), stvar(int32, xor));

    objRelease(&trlifo);
    eventDestroy(&rts.notify);

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    return ret;
}

static int test_tqtest_reqgate(void)
{
    int ret = 0;

    memset(&rts2, 0, sizeof(rts2));
    rts2.target_count = NUM_REQUIRES_TASKS;
    eventInit(&rts2.notify);

    int sum = 0;

    TaskQueueConfig conf;
    tqPresetHeavy(&conf);
    TaskQueue *q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    TRGate* trgate = trgateCreate(_S"Test Gate");
    srand((unsigned int)time(NULL));

    // start first half of tasks with gate closed
    for (int i = 0; i < NUM_REQUIRES_TASKS / 2; i++) {
        int randval = rand() % 256 + 1;
        sum += randval;
        TQRTestGate* task = tqrtestgateCreate(&rts2, randval);
        ctaskRequireGate(task, trgate);
        tqRun(q, &task);
    }

    osSleep(timeMS(50));
    // nothing should have gone through yet
    if (atomicLoad(int32, &rts2.count, Relaxed) > 0 || atomicLoad(int32, &rts2.sum, Relaxed) > 0)
        TEST_FAILV(ret, 1, _SL("atomicLoad(int32, &rts2.count, Relaxed) > 0 || atomicLoad(int32, &rts2.sum, Relaxed) > 0"), stvNone);

    trgateOpen(trgate);

    // start rest of tasks with gate open
    for (int i = 0; i < NUM_REQUIRES_TASKS / 2; i++) {
        int randval = rand() % 256 + 1;
        sum += randval;
        TQRTestGate* task = tqrtestgateCreate(&rts2, randval);
        ctaskRequireGate(task, trgate);
        tqRun(q, &task);
    }

    if (!eventWaitTimeout(&rts2.notify, timeS(60)))
        TEST_FAILV(ret, 1, _SL("!eventWaitTimeout(&rts2.notify, timeS(60))"), stvNone);

    if (atomicLoad(bool, &rts2.fail, Relaxed) ||
        atomicLoad(int32, &rts2.count, Relaxed) != NUM_REQUIRES_TASKS ||
        atomicLoad(int32, &rts2.sum, Relaxed) != sum)
        TEST_FAILV(ret, 1,
                   _SL("rts2: fail=${int} count=${int} sum=${int} (want count=${int} sum=${int})"),
                   stvar(int32, (int32)atomicLoad(bool, &rts2.fail, Relaxed)),
                   stvar(int32, atomicLoad(int32, &rts2.count, Relaxed)),
                   stvar(int32, atomicLoad(int32, &rts2.sum, Relaxed)),
                   stvar(int32, NUM_REQUIRES_TASKS), stvar(int32, sum));

    objRelease(&trgate);
    eventDestroy(&rts2.notify);

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    return ret;
}

static int test_tqtest_manual(void)
{
    int ret   = 0;
    int total = 0, total2 = 0;
    sa_TQTest1 ttasks;

    TaskQueueConfig conf = { 0 };
    conf.flags           = TQ_Manual;
    TaskQueue* q         = tqCreate(_S"Test", &conf);
    if (!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    saInit(&ttasks, object, NUM_TASK_TEST);

    eventInit(&notifyev);

    // create tasks
    for (int i = 0; i < NUM_TASK_TEST; i++) {
        int n1 = rand(), n2 = rand();
        total += n1 + n2;
        TQTest1* t = tqtest1Create(n1, n2, &notifyev);
        if (t) {
            saPushC(&ttasks, object, &t);
        } else {
            TEST_FAILV(ret, 1, _SL("tqtest1Create failed at i=${int}"), stvar(int32, i));
        }
    }

    // run tasks
    int ntasks = saSize(ttasks);
    for (int i = 0; i < ntasks; i++) {
        tqAdd(q, ttasks.a[i]);
    }

    // in non-oneshot mode, a single tick should process all pending tasks
    tqTick(q);

    // check tasks
    bool done = true;
    for (int i = 0; i < ntasks; i++) {
        switch (btaskState(ttasks.a[i])) {
        case TASK_Succeeded:
            total2 += ttasks.a[i]->total;
            break;
        case TASK_Failed:
            TEST_FAILV(ret, 1, _SL("task failed at i=${int}"), stvar(int32, i));
            break;
        default:
            done = false;
        }
    }

    if (!done)
        TEST_FAILV(ret, 1, _SL("!done"), stvNone);

    eventDestroy(&notifyev);
    tqShutdown(q, timeS(60));
    tqRelease(&q);

    if (total != total2)
        TEST_FAILV(ret, 1, _SL("total=${int} != total2=${int}"), stvar(int32, total), stvar(int32, total2));

    saDestroy(&ttasks);

    return ret;
}

static int test_tqtest_oneshot(void)
{
    int ret   = 0;
    int total = 0, total2 = 0;
    sa_TQTest1 ttasks;

    TaskQueueConfig conf = { 0 };
    conf.flags           = TQ_Manual | TQ_Oneshot;
    TaskQueue* q         = tqCreate(_S"Test", &conf);
    if (!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    saInit(&ttasks, object, NUM_TASK_TEST);

    eventInit(&notifyev);

    // create tasks
    for (int i = 0; i < NUM_TASK_TEST; i++) {
        int n1 = rand(), n2 = rand();
        total += n1 + n2;
        TQTest1* t = tqtest1Create(n1, n2, &notifyev);
        if (t) {
            saPushC(&ttasks, object, &t);
        } else {
            TEST_FAILV(ret, 1, _SL("tqtest1Create failed at i=${int}"), stvar(int32, i));
        }
    }

    // run tasks
    int ntasks = saSize(ttasks);
    for (int i = 0; i < ntasks; i++) {
        tqAdd(q, ttasks.a[i]);
    }

    // in oneshot mode, this should only process a single task
    tqTick(q);

    // check tasks
    int ndone = 0;
    for (int i = 0; i < ntasks; i++) {
        switch (btaskState(ttasks.a[i])) {
        case TASK_Succeeded:
            ndone++;
            break;
        case TASK_Failed:
            ndone++;
            TEST_FAILV(ret, 1, _SL("task failed at i=${int}"), stvar(int32, i));
            break;
        }
    }

    // There should only be 1 task done so far
    if (ndone != 1)
        TEST_FAILV(ret, 1, _SL("ndone=${int} != 1"), stvar(int32, ndone));

    for(int i = 0; i < NUM_TASK_TEST / 2; i++) {
        tqTick(q);
    }

    // check tasks
    ndone = 0;
    for (int i = 0; i < ntasks; i++) {
        switch (btaskState(ttasks.a[i])) {
        case TASK_Succeeded:
            ndone++;
            break;
        case TASK_Failed:
            ndone++;
            TEST_FAILV(ret, 1, _SL("task failed at i=${int}"), stvar(int32, i));
            break;
        }
    }

    if (ndone != NUM_TASK_TEST / 2 + 1)
        TEST_FAILV(ret, 1, _SL("ndone != NUM_TASK_TEST / 2 + 1"), stvNone);

    for (int i = 0; i < NUM_TASK_TEST / 2 - 1; i++) {
        tqTick(q);
    }

    eventDestroy(&notifyev);
    tqShutdown(q, timeS(60));
    tqRelease(&q);

    for (int i = 0; i < ntasks; i++) {
        if (btaskState(ttasks.a[i]) != TASK_Succeeded)
            TEST_FAILV(ret, 1, _SL("btaskState(ttasks.a[i]) != TASK_Succeeded"), stvNone);
        total2 += ttasks.a[i]->total;
    }

    if (total != total2)
        TEST_FAILV(ret, 1, _SL("total=${int} != total2=${int}"), stvar(int32, total), stvar(int32, total2));

    saDestroy(&ttasks);

    return ret;
}

static void tqtestWake(TaskQueue* tq, void* ctx)
{
    WakeTestState* wts = (WakeTestState*)ctx;
    atomicFetchAdd(int32, &wts->wakes, 1, Relaxed);
    eventSignal(&wts->wakeev);
}

// Drives a manual queue the way a native event loop would: tick, then sleep until the wake
// callback fires or the time tqTick asked for passes. A lost wake leaves it asleep until limit.
static bool tqtestWakeLoop(TaskQueue* q, WakeTestState* wts, int64 limit)
{
    int64 deadline = clockTimer() + limit;
    for (;;) {
        int64 next = tqTick(q);
        if (atomicLoad(bool, &wts->done, Acquire))
            return true;

        int64 left = deadline - clockTimer();
        if (left <= 0)
            return false;
        if (next > 0)
            eventWaitTimeout(&wts->wakeev, min(next, left));
    }
}

static bool tqtestWakeDone(stvlist* cvars, stvlist* args)
{
    WakeTestState* wts = stvlAtPtr(cvars, 0);
    atomicStore(bool, &wts->done, true, Release);
    return true;
}

enum { WAKE_Add, WAKE_Schedule, WAKE_Advance, WAKE_Reschedule, WAKE_Count };

static int tqtestWakeThread(Thread* thr)
{
    TaskQueue* q       = stvlAtPtr(&thr->args, 0);
    WakeTestState* wts = stvlAtPtr(&thr->args, 1);
    int32 kind         = stvlAt(&thr->args, 2, int32);
    ComplexTask* task  = stvlAtPtr(&thr->args, 3);

    osSleep(timeMS(50));   // let the loop go to sleep first
    switch (kind) {
    case WAKE_Add:
        tqCall(q, closureCreate(tqtestWakeDone, stvar(ptr, wts)));
        break;
    case WAKE_Schedule:
        tqSchedule(q, task, timeMS(20));
        break;
    case WAKE_Advance:
        ctaskAdvance(task);
        break;
    }
    return 0;
}

// A manual queue's wake callback fires for work queued from another thread, and a loop that only
// ticks on a wake or after the time tqTick returns keeps every kind of work moving.
static int test_tqtest_manualwake(void)
{
    static const char* kindNames[WAKE_Count] = { "add", "schedule", "advance", "reschedule" };
    int ret           = 0;
    WakeTestState wts = { 0 };
    eventInit(&wts.wakeev);

    TaskQueueConfig conf;
    tqPresetManual(&conf);
    conf.manual.wake    = tqtestWake;
    conf.manual.wakeCtx = &wts;
    TaskQueue* q        = tqCreate(_S"Wake", &conf);
    if (!q || !tqStart(q))
        TEST_FAIL(1, _SL("couldn't start the manual queue"), stvNone);

    for (int32 kind = 0; kind < WAKE_Count; kind++) {
        atomicStore(bool, &wts.done, false, Release);
        atomicStore(int32, &wts.wakes, 0, Relaxed);
        eventReset(&wts.wakeev);   // a wake left over from the last case could hide a lost one

        TQWakeResched* task = tqwakereschedCreate(&wts, kind == WAKE_Reschedule ? 5 : 1, timeMS(10));
        Thread* thr         = NULL;
        if (kind == WAKE_Reschedule)
            tqAdd(q, task);
        else {
            if (kind == WAKE_Advance)
                tqDefer(q, task);
            thr = thrCreate(tqtestWakeThread, _S"Wake producer", stvar(ptr, q), stvar(ptr, &wts),
                            stvar(int32, kind), stvar(ptr, task));
        }

        if (!tqtestWakeLoop(q, &wts, timeS(5)))
            TEST_FAILV(ret, 1, _SL("${string}: work never ran (wakes=${int})"),
                       stvar(strref, (strref)kindNames[kind]), stvar(int32, atomicLoad(int32, &wts.wakes, Relaxed)));
        else if (atomicLoad(int32, &wts.wakes, Relaxed) == 0)
            TEST_FAILV(ret, 1, _SL("${string}: wake callback never fired"),
                       stvar(strref, (strref)kindNames[kind]));

        if (thr) {
            thrWait(thr, timeS(5));
            thrRelease(&thr);
        }
        objRelease(&task);

        // work a failed case left queued would set done for the next one
        if (ret)
            break;
    }

    tqShutdown(q, timeS(5));
    tqRelease(&q);
    eventDestroy(&wts.wakeev);
    return ret;
}

typedef struct NestTestState {
    TaskQueue* q;
    WakeTestState wts;
    int count;
    bool finished[3];
} NestTestState;

static bool tqtestNestCount(stvlist* cvars, stvlist* args)
{
    NestTestState* nts = stvlAtPtr(cvars, 0);
    nts->count++;
    return true;
}

// A task that ticks its own queue until the work it queued has run, like a nested modal loop.
// Levels 0 and 1 nest another level inside themselves; level 1 also waits on a scheduled task.
static bool tqtestNestTick(stvlist* cvars, stvlist* args)
{
    NestTestState* nts = stvlAtPtr(cvars, 0);
    int32 level        = stvlAt(cvars, 1, int32);

    if (level < 2) {
        tqCall(nts->q, closureCreate(tqtestNestTick, stvar(ptr, nts), stvar(int32, level + 1)));
        tqCall(nts->q, closureCreate(tqtestNestCount, stvar(ptr, nts)));
        if (level == 1) {
            TQWakeResched* sched = tqwakereschedCreate(&nts->wts, 3, timeMS(5));
            tqRun(nts->q, &sched);
        }

        int64 deadline = clockTimer() + timeS(5);
        while (!nts->finished[level + 1] ||
               (level == 1 && !atomicLoad(bool, &nts->wts.done, Acquire))) {
            if (clockTimer() > deadline)
                return false;
            int64 next = tqTick(nts->q);
            if (next > 0)
                osSleep(min(next, timeMS(1)));
        }
    }

    nts->finished[level] = true;
    return true;
}

static int test_tqtest_nestedtick(void)
{
    int ret           = 0;
    NestTestState nts = { 0 };

    TaskQueueConfig conf;
    tqPresetManual(&conf);
    nts.q = tqCreate(_S"Nested", &conf);
    if (!nts.q || !tqStart(nts.q))
        TEST_FAIL(1, _SL("couldn't start the manual queue"), stvNone);

    tqCall(nts.q, closureCreate(tqtestNestTick, stvar(ptr, &nts), stvar(int32, 0)));
    int64 deadline = clockTimer() + timeS(10);
    while (!nts.finished[0] && clockTimer() < deadline) {
        int64 next = tqTick(nts.q);
        if (next > 0)
            osSleep(min(next, timeMS(1)));
    }

    if (!nts.finished[0] || !nts.finished[1] || !nts.finished[2] ||
        !atomicLoad(bool, &nts.wts.done, Acquire))
        TEST_FAILV(ret, 1, _SL("finished=${int},${int},${int} scheduled done=${int} (want all 1)"),
                   stvar(int32, nts.finished[0]), stvar(int32, nts.finished[1]),
                   stvar(int32, nts.finished[2]),
                   stvar(int32, atomicLoad(bool, &nts.wts.done, Acquire)));
    if (nts.count != 2)
        TEST_FAILV(ret, 1, _SL("count=${int} after nested ticks (want 2)"), stvar(int32, nts.count));

    // the queue still works normally afterwards, and goes idle
    tqCall(nts.q, closureCreate(tqtestNestCount, stvar(ptr, &nts)));
    tqTick(nts.q);
    if (nts.count != 3)
        TEST_FAILV(ret, 1, _SL("count=${int} after a plain tick (want 3)"), stvar(int32, nts.count));
    int64 next = tqTick(nts.q);
    if (next != timeForever)
        TEST_FAILV(ret, 1, _SL("idle tqTick returned ${int} (want timeForever)"), stvar(int64, next));

    tqShutdown(nts.q, timeS(5));
    tqRelease(&nts.q);
    return ret;
}

// Without a wake callback, tqTick's return value alone must bring the loop back to a scheduled
// task once it's due.
static int test_tqtest_tickdue(void)
{
    int ret           = 0;
    WakeTestState wts = { 0 };

    TaskQueueConfig conf;
    tqPresetManual(&conf);
    TaskQueue* q = tqCreate(_S"Due", &conf);
    if (!q || !tqStart(q))
        TEST_FAIL(1, _SL("couldn't start the manual queue"), stvNone);

    TQWakeResched* task = tqwakereschedCreate(&wts, 1, 0);
    tqSchedule(q, task, timeMS(2));

    int64 deadline = clockTimer() + timeS(5);
    while (!atomicLoad(bool, &wts.done, Acquire) && clockTimer() < deadline) {
        int64 next = tqTick(q);
        if (atomicLoad(bool, &wts.done, Acquire))
            break;
        if (next == timeForever) {
            TEST_FAILV(ret, 1, _SL("tqTick returned timeForever while a task was scheduled"), stvNone);
            break;
        }
        if (next > 0)
            osSleep(min(next, timeMS(100)));
    }
    if (!ret && !atomicLoad(bool, &wts.done, Acquire))
        TEST_FAILV(ret, 1, _SL("scheduled task never ran"), stvNone);

    objRelease(&task);
    tqShutdown(q, timeS(5));
    tqRelease(&q);
    return ret;
}

#if defined(_PLATFORM_WIN)
static atomic(int32) uiwakeMsgs;
static atomic(uint32) uiwakeThread;

// Handles one message per call and reports the queue as drained, like a pump that steps once.
static bool tqtestUIStep(TaskQueue* tq)
{
    MSG msg;
    if (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE) && msg.message == WM_APP)
        atomicFetchAdd(int32, &uiwakeMsgs, 1, Relaxed);
    return true;
}

static bool tqtestUIThreadId(stvlist* cvars, stvlist* args)
{
    atomicStore(uint32, &uiwakeThread, GetCurrentThreadId(), Release);
    return true;
}

// A UI worker wakes for a message its callback already saw but left in the queue.
static int test_tqtest_uiwake(void)
{
    int ret = 0;
    TaskQueueConfig conf;
    tqPresetSingle(&conf);
    conf.pool.ui = tqtestUIStep;
    TaskQueue* q = tqCreate(_S"UI", &conf);
    if (!q || !tqStart(q))
        TEST_FAIL(1, _SL("couldn't start the UI queue"), stvNone);

    atomicStore(int32, &uiwakeMsgs, 0, Relaxed);
    atomicStore(uint32, &uiwakeThread, 0, Relaxed);
    tqCall(q, closureCreate(tqtestUIThreadId, stvNone));
    int64 deadline = clockTimer() + timeS(2);
    while (atomicLoad(uint32, &uiwakeThread, Acquire) == 0 && clockTimer() < deadline)
        osSleep(timeMS(5));
    osSleep(timeMS(100));   // let the worker go idle in its wait

    // the first message wakes the worker, whose callback takes it and leaves the second
    DWORD tid = atomicLoad(uint32, &uiwakeThread, Acquire);
    PostThreadMessageW(tid, WM_APP, 0, 0);
    PostThreadMessageW(tid, WM_APP, 0, 0);

    deadline = clockTimer() + timeS(2);
    while (atomicLoad(int32, &uiwakeMsgs, Relaxed) < 2 && clockTimer() < deadline)
        osSleep(timeMS(5));
    if (atomicLoad(int32, &uiwakeMsgs, Relaxed) != 2)
        TEST_FAILV(ret, 1, _SL("UI callback handled ${int} messages (want 2)"),
                   stvar(int32, atomicLoad(int32, &uiwakeMsgs, Relaxed)));

    tqShutdown(q, timeS(5));
    tqRelease(&q);
    return ret;
}
#endif

static int test_tqtest_grp_manual(void)
{
    TEST_CHAIN(test_tqtest_manual,
               test_tqtest_oneshot,
               test_tqtest_manualwake,
               test_tqtest_nestedtick,
               test_tqtest_tickdue);
}

static MPTestState mps;

#define NUM_MP_TASKS 20000

static int test_tqtest_multiphase(void) {
    int ret = 0;
    int sum = 0;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    TaskQueue *q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    mps.target_count = NUM_MP_TASKS;
    eventInit(&mps.notify);
    srand((unsigned int)time(NULL));

    for (int i = 1; i <= NUM_MP_TASKS; i++) {
        int v = rand() % 9 + 1;

        TQMPTest* task = tqmptestCreate(v, i, &mps);
        switch (v) {
        case 1:
            sum += i;
            break;
        case 2:
            sum += i * 3;
            break;
        case 3:
            sum += i * 6;
            break;
        case 4:
            sum += i * 10;
            break;
        case 5:
            sum -= i * 6;
            break;
        case 6:
            sum -= i * 5;
            break;
        case 7:
            sum += i * 3;
            break;
        case 8:
            sum += i * 9;
            break;
        case 9:
            sum += i * 3;
            break;
        }
        tqRun(q, &task);
    }

    if (!eventWaitTimeout(&mps.notify, timeS(60)))
        TEST_FAILV(ret, 1, _SL("!eventWaitTimeout(&mps.notify, timeS(60))"), stvNone);

    if (atomicLoad(bool, &mps.fail, Relaxed))
        TEST_FAILV(ret, 1, _SL("atomicLoad(bool, &mps.fail, Relaxed)"), stvNone);

    if (atomicLoad(int32, &mps.sum, Relaxed) != sum)
        TEST_FAILV(ret, 1, _SL("atomicLoad(int32, &mps.sum, Relaxed) != sum"), stvNone);

    eventDestroy(&mps.notify);

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    return ret;       
}

static int test_tqtest_timeout(void) {
    int ret = 0;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    TaskQueue* q = tqCreate(_S"Test", &conf);
    if(!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    memset(&rts, 0, sizeof(rts));
    TQTimeoutTest1* tt1 = tqtimeouttest1Create();
    TQTimeoutTest2* tt2 = tqtimeouttest2Create(&rts);
    tt2->flags |= TASK_Cancel_Expired;
    ctaskDependOnTimeout(tt2, tt1, timeMS(250));

    tqAdd(q, tt2);
    tqAdd(q, tt1);

    if (!taskWait(tt2, timeS(5)))
        TEST_FAILV(ret, 1, _SL("!taskWait(tt2, timeS(5))"), stvNone);

    if (!taskIsComplete(tt2) || taskSucceeded(tt2))
        TEST_FAILV(ret, 1, _SL("!taskIsComplete(tt2) || taskSucceeded(tt2)"), stvNone);

    if (rts.count != 0)
        TEST_FAILV(ret, 1, _SL("rts.count=${int} != 0"), stvar(int32, rts.count));

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    objRelease(&tt1);
    objRelease(&tt2);

    return ret;
}

// A task that finished before anyone waited on it, and had no completion callbacks, must not
// leave taskWait waiting for a completion that has already happened.
static int tqtest_waitdone(bool complex)
{
    int ret = 0;

    TaskQueueConfig conf;
    tqPresetBalanced(&conf);
    if (!complex)
        conf.flags |= TQ_NoComplex;
    TaskQueue* q = tqCreate(_S"Test", &conf);
    if (!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    TQTest1* t = tqtest1Create(1, 2, NULL);
    tqAdd(q, t);
    int64 deadline = clockTimer() + timeS(5);
    while (!taskIsComplete(t) && clockTimer() < deadline)
        osSleep(timeMS(1));
    if (!taskIsComplete(t))
        TEST_FAILV(ret, 1, _SL("the task didn't finish"), stvNone);

    int64 start = clockTimer();
    if (!taskWait(t, timeS(5)))
        TEST_FAILV(ret, 1, _SL("!taskWait(t, timeS(5))"), stvNone);
    if (clockTimer() - start > timeS(1))
        TEST_FAILV(ret, 1, _SL("taskWait on a finished task waited ${int} ms"),
                   stvar(int64, timeToMsec(clockTimer() - start)));

    tqShutdown(q, timeS(60));
    tqRelease(&q);
    objRelease(&t);

    return ret;
}

static int test_tqtest_waitdone(void)
{
    return tqtest_waitdone(false);
}

static int test_tqtest_waitdone_complex(void)
{
    return tqtest_waitdone(true);
}

static bool tqtest_capturecb(stvlist *cvars, stvlist *args)
{
    unused_noeval(args);
    atomicFetchAdd(intptr, &accum2, 1, AcqRel);
    return !strEmpty(stvlAt(cvars, 0, strref));
}

// A closure handed to tqCall is owned by the queue from that moment, whether or not the task ever
// runs. The refcount on a captured string is the visible proof: it goes back to 1 after the task
// runs, and equally after a queue is torn down with the task still sitting in it. That second case
// is the one with no other way out -- tqCall has already returned by then, so nothing else is in a
// position to free what the callback would have carried.
static int test_tqtest_capture(void)
{
    int ret = 0;

    string captured = 0;
    strCopy(&captured, _S"tqCall capture");

    TaskQueueConfig conf = { 0 };
    conf.flags           = TQ_Manual;
    TaskQueue* q         = tqCreate(_S"Test", &conf);
    if (!q || !tqStart(q))
        TEST_FAIL(1, _SL("!q || !tqStart(q)"), stvNone);

    atomicStore(intptr, &accum2, 0, Relaxed);

    // ran to completion: the queue releases the closure once the task is done with it
    if (!tqCall(q, closureCreate(tqtest_capturecb, stvar(string, captured))))
        TEST_FAILV(ret, 1, _SL("tqCall failed"), stvNone);
    if (strTestRefCount(captured) != 2)
        TEST_FAILV(ret, 1, _SL("captured refcount=${int} after tqCall (want 2)"),
                   stvar(int32, strTestRefCount(captured)));

    tqTick(q);
    if (atomicLoad(intptr, &accum2, Acquire) != 1)
        TEST_FAILV(ret, 1, _SL("callback ran ${int} times (want 1)"),
                   stvar(int32, (int32)atomicLoad(intptr, &accum2, Acquire)));
    if (strTestRefCount(captured) != 1)
        TEST_FAILV(ret, 1, _SL("captured refcount=${int} after the task ran (want 1)"),
                   stvar(int32, strTestRefCount(captured)));

    // never ticked: torn down with the task still queued, and the capture still comes back
    if (!tqCall(q, closureCreate(tqtest_capturecb, stvar(string, captured))))
        TEST_FAILV(ret, 1, _SL("second tqCall failed"), stvNone);
    if (strTestRefCount(captured) != 2)
        TEST_FAILV(ret, 1, _SL("captured refcount=${int} after second tqCall (want 2)"),
                   stvar(int32, strTestRefCount(captured)));

    tqShutdown(q, timeS(60));
    tqRelease(&q);

    if (atomicLoad(intptr, &accum2, Acquire) != 1)
        TEST_FAILV(ret, 1, _SL("callback ran ${int} times after shutdown (want 1)"),
                   stvar(int32, (int32)atomicLoad(intptr, &accum2, Acquire)));
    if (strTestRefCount(captured) != 1)
        TEST_FAILV(ret, 1, _SL("captured refcount=${int} after queue teardown (want 1)"),
                   stvar(int32, strTestRefCount(captured)));

    strDestroy(&captured);
    return ret;
}

testfunc tqtest_funcs[] = {
    {"task",                   test_tqtest_task                 },
    { "failure",               test_tqtest_failure              },
    { "concurrency_inworker",  test_tqtest_concurrency_inworker },
    { "concurrency_dedicated", test_tqtest_concurrency_dedicated},
    { "call",                  test_tqtest_call                 },
    { "capture",               test_tqtest_capture              },
    { "sched",                 test_tqtest_sched                },
    { "monitor_inworker",      test_tqtest_monitor_inworker     },
    { "monitor_dedicated",     test_tqtest_monitor_dedicated    },
    { "depend",                test_tqtest_depend               },
    { "reqmutex",              test_tqtest_reqmutex             },
    { "reqfifo",               test_tqtest_reqfifo              },
    { "reqlifo",               test_tqtest_reqlifo              },
    { "reqgate",               test_tqtest_reqgate              },
    { "timeout",               test_tqtest_timeout              },
    { "waitdone",              test_tqtest_waitdone             },
    { "waitdone_complex",      test_tqtest_waitdone_complex     },
    { "manual",                test_tqtest_manual               },
    { "oneshot",               test_tqtest_oneshot              },
    { "manualwake",            test_tqtest_manualwake           },
    { "nestedtick",            test_tqtest_nestedtick           },
    { "tickdue",               test_tqtest_tickdue              },
#if defined(_PLATFORM_WIN)
    { "uiwake",                test_tqtest_uiwake               },
#endif
    { "grp_manual",            test_tqtest_grp_manual           },
    { "multiphase",            test_tqtest_multiphase           },
    { 0,                       0                                }
};
