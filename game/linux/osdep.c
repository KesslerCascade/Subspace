#include "osdep.h"

#include <cx/thread.h>
#include <cx/time.h>

#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int64_t curFrameTime;

#ifdef _DEBUG
void osWriteDbg(const char* str)
{
    fputs(str, stderr);
}
#endif

void osShowError(const char* str)
{
    fprintf(stderr, "Subspace: %s\n", str);
}

void osExit(int retcode)
{
    _exit(retcode);
}

int64_t osFrameTime()
{
    return curFrameTime;
}

void osNextFrame()
{
    curFrameTime = clockWall();
}

bool osAbsolutePathUTF8(const char* fname, char* buf, size_t bufsz)
{
    // the file doesn't have to exist
    size_t len = 0;
    if (fname[0] != '/') {
        if (!getcwd(buf, bufsz))
            return false;
        len = strlen(buf);
        if (len + 1 < bufsz)
            buf[len++] = '/';
    }
    if (strlen(fname) >= bufsz - len)
        return false;
    strcpy(buf + len, fname);
    return true;
}

bool osCanReadExclusive(const char* fn)
{
    // there are no locks that would keep FTL from reading a file
    return access(fn, R_OK) == 0;
}

bool osWriteFile(const char* fn, uint8_t* buf, size_t sz)
{
    int fd = open(fn, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0666);
    if (fd == -1)
        return false;

    while (sz > 0) {
        ssize_t n = write(fd, buf, sz);
        if (n <= 0)
            break;
        buf += n;
        sz -= n;
    }
    return close(fd) == 0 && sz == 0;
}

typedef struct ThreadStart {
    threadfunc_t func;
    void* data;
} ThreadStart;

static void* threadStart(void* arg)
{
    ThreadStart ts = *(ThreadStart*)arg;
    free(arg);
    ts.func(ts.data);
    return NULL;
}

bool osStartThread(threadfunc_t func, void* data)
{
    ThreadStart* ts = malloc(sizeof(ThreadStart));
    pthread_t thread;
    if (!ts)
        return false;
    *ts = (ThreadStart) { func, data };
    if (pthread_create(&thread, NULL, threadStart, ts) != 0) {
        free(ts);
        return false;
    }
    pthread_detach(thread);
    return true;
}

bool osIsUsingDirect3D()
{
    return false;
}
