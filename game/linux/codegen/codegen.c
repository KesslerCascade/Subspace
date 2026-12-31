#include <cx/thread/mutex.h>
#include <cx/utils/lazyinit.h>

#include <sys/mman.h>

#include "codegen_private.h"

#define CODE_SIZE (1024 * 1024)
#define ALIGN     16

static Mutex cgLock;
static uint8_t* cgNext;
static uint8_t* cgEnd;
static LazyInitState cgIsInit;

static void cgInit(void* dummy)
{
    mutexInit(&cgLock);
    void* mem = mmap(NULL,
                     CODE_SIZE,
                     PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT,
                     -1,
                     0);
    if (mem == MAP_FAILED)
        return;
    cgNext = mem;
    cgEnd  = cgNext + CODE_SIZE;
}

uint8_t* cgReserve(size_t maxsize)
{
    lazyInit(&cgIsInit, cgInit, NULL);

    mutexAcquire(&cgLock);
    if ((size_t)(cgEnd - cgNext) < maxsize) {
        mutexRelease(&cgLock);
        return NULL;
    }
    return cgNext;
}

bool cgComplete(size_t actualsize)
{
    cgNext += (actualsize + ALIGN - 1) / ALIGN * ALIGN;
    return mutexRelease(&cgLock);
}

void* cgAllocData(size_t size)
{
    void* ret = cgReserve(size);
    if (ret)
        cgComplete(size);
    return ret;
}
