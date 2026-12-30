#include "updatefetch.h"
#include <cx/closure.h>
#include <cx/format.h>
#include <cx/log.h>
#include <cx/net.h>
#include <cx/time.h>
#include <cxhttp.h>
#include <cxtls.h>
#include <cxtls_mbed.h>

#define USER_AGENT    _S"Subspace"
#define STALL_TIMEOUT timeS(30)   // without a single byte
#define MAX_CERTS     16

typedef struct Fetch {
    Buffer body;
    size_t limit;
    bool toolarge;
    bool done;
    bool ok;
    HttpError err;
    NetErrorCode neterr;
    int64 last;   // when something last arrived
    UpdateProgress progress;
    void* ctx;
} Fetch;

static void onData(HttpEvent* ev)
{
    Fetch* f = ev->ctx;
    f->last  = clockTimer();
    if (f->toolarge)
        return;
    if (ev->len > f->limit - bufLen(f->body)) {
        f->toolarge = true;
        return;
    }
    bufAppendBytes(&f->body, ev->data, ev->len);
}

static void onStatus(HttpEvent* ev)
{
    Fetch* f = ev->ctx;
    f->last  = clockTimer();
}

static void onProgress(HttpEvent* ev)
{
    Fetch* f = ev->ctx;
    if (ev->dir == HTTPPROG_Recv && f->progress)
        f->progress(ev->done, ev->total, f->ctx);
}

static void onComplete(HttpEvent* ev)
{
    Fetch* f = ev->ctx;
    f->done  = true;
    f->ok    = true;
}

static void onError(HttpEvent* ev)
{
    Fetch* f  = ev->ctx;
    f->done   = true;
    f->err    = ev->err;
    f->neterr = ev->neterr;
}

static const HttpHandlers handlers = {
    .status   = onStatus,
    .data     = onData,
    .progress = onProgress,
    .complete = onComplete,
    .error    = onError,
};

#ifdef _PLATFORM_WIN
// Leaves the question of trust to the system. All else that is wrong with a certificate, such as
// being for another server, stays wrong.
static bool verifyCert(stvlist* cvars, void* crt, int32 depth, uint32* flags)
{
    *flags &= ~(uint32)MBEDTLS_X509_BADCERT_NOT_TRUSTED;
    if (depth != 0)
        return true;

    // the server's own is the first in the list of all that it sent
    const uint8* certs[MAX_CERTS];
    size_t lens[MAX_CERTS];
    int n = 0;
    for (mbedtls_x509_crt* c = crt; c && n < MAX_CERTS; c = c->next) {
        certs[n]  = c->raw.p;
        lens[n++] = c->raw.len;
    }
    if (!certTrusted(certs, lens, n))
        *flags |= MBEDTLS_X509_BADCERT_NOT_TRUSTED;
    return true;
}
#endif

static bool setTls(HttpClient* http)
{
    TlsCAStore* ca = tlscastoreCreate();
    TlsConfig* cfg = tlsconfigCreateClient();
    bool ret       = ca && cfg;

    if (ret) {
        tlscastoreAddSystem(ca);
        tlsconfigSetCA(cfg, ca);
#ifdef _PLATFORM_WIN
        tlsconfigSetVerifyCallback(cfg, closureCreateAs(TlsVerifyCB, verifyCert, stvNone));
#endif
        httpclientSetTlsConfig(http, cfg);
    }
    objRelease(&cfg);
    objRelease(&ca);
    return ret;
}

bool updateFetch(Buffer* out, strref url, size_t limit, atomic(bool)* cancel,
                 UpdateProgress progress, void* ctx)
{
    Fetch f          = { .limit = limit, .progress = progress, .ctx = ctx, .last = clockTimer() };
    HttpClient* http = NULL;
    bool ret = false, stopped = false;

    NetQueueConfig conf;
    netqueuePresetClient(&conf);
    NetQueue* queue  = netqueueCreate(&conf);
    HttpRequest* req = httprequestCreate(HTTP_Get, url);
    if (queue)
        http = httpclientCreate(queue);
    if (!http || !req || !setTls(http))
        goto out;

    http->responseTimeout = 0;   // however long a slow connection needs
    httpclientSetHeader(http, _S"User-Agent", USER_AGENT);
    if (!httpclientSend(http, req, &handlers, &f))
        goto out;

    while (!f.done) {
        netqueueTick(queue, timeMS(100));
        if (!stopped && !f.done &&
            (atomicLoad(bool, cancel, Relaxed) || f.toolarge ||
             clockTimer() - f.last > STALL_TIMEOUT)) {
            stopped = true;
            httprequestCancel(req);
            f.last = clockTimer();
        } else if (stopped && clockTimer() - f.last > timeS(5)) {
            break;   // shutting down the queue ends it
        }
    }

    ret = f.ok && !f.toolarge && req->status == HTTP_OK;
    if (!ret)
        logFmt(Warn,
               _S"Could not get ${string}: status ${uint}, error ${int1}, network error ${int2}${string2}",
               stvar(strref, url),
               stvar(uint32, req->status),
               stvar(int32, f.err),
               stvar(int32, f.neterr),
               stvar(strref, f.toolarge ? _S", too large" : stopped ? _S", stopped" : _S""));

out:
    if (http)
        httpclientCloseIdle(http);
    if (queue)
        netqueueShutdown(queue, timeS(5));
    objRelease(&req);
    objRelease(&http);
    objRelease(&queue);

    if (ret) {
        bufDestroy(out);
        *out = f.body;
    } else {
        bufDestroy(&f.body);
    }
    return ret;
}
