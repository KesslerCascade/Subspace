#include <cx/cx.h>
#include <cx/sys/entry.h>

#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>

#include "loader/loader.h"
#include "osdep.h"
#include "subspacegame.h"

// This library is preloaded into FTL's own process. FTL's startup code calls __libc_start_main, and
// finds this one instead of the C library's. At that point nothing of FTL's has run, not even the
// constructors of its global variables: the real __libc_start_main starts them. The libraries that
// FTL uses are ready.

typedef int (*mainfunc_t)(int, char**, char**);
typedef int (*startmain_t)(mainfunc_t main, int argc, char** argv, void (*init)(void),
                           void (*fini)(void), void (*rtld_fini)(void), void* stack_end);

#define STARTEXPORT __attribute__((visibility("default")))

static struct {
    mainfunc_t main;
    int argc;
    char** argv;
    void (*init)(void);
    void (*fini)(void);
    void (*rtld_fini)(void);
    void* stack_end;
} start;

static void startMain(void)
{
    startmain_t func = (startmain_t)dlvsym(RTLD_NEXT, "__libc_start_main", "GLIBC_2.2.5");
    if (!func)
        func = (startmain_t)dlsym(RTLD_NEXT, "__libc_start_main");
    if (!func) {
        osShowError("The C library's startup function was not found.");
        osExit(1);
    }
    osExit(func(start.main,
                start.argc,
                start.argv,
                start.init,
                start.fini,
                start.rtld_fini,
                start.stack_end));
}

entrypoint getProgramEntry(addr_t baseaddr)
{
    return (entrypoint)startMain;
}

// Takes this library out of the list to preload, so that programs that FTL starts don't get it
static void cleanEnvironment(void)
{
    unsetenv("SUBSPACE_PORT");
    unsetenv("SUBSPACE_COOKIE");

    const char* list = getenv("LD_PRELOAD");
    Dl_info info;
    if (!list || !dladdr((void*)cleanEnvironment, &info))
        return;

    char* left = xaAlloc(strlen(list) + 2);
    char* p    = left;
    while (*list) {
        size_t len = strcspn(list, ": ");
        if (len > 0 && !(strlen(info.dli_fname) == len && !memcmp(list, info.dli_fname, len))) {
            if (p != left)
                *p++ = ':';
            memcpy(p, list, len);
            p += len;
        }
        list += len;
        if (*list)
            list++;
    }
    *p = '\0';

    if (p != left)
        setenv("LD_PRELOAD", left, 1);
    else
        unsetenv("LD_PRELOAD");
    xaFree(left);
}

STARTEXPORT int __libc_start_main(mainfunc_t main, int argc, char** argv, void (*init)(void),
                                  void (*fini)(void), void (*rtld_fini)(void), void* stack_end)
{
    start.main      = main;
    start.argc      = argc;
    start.argv      = argv;
    start.init      = init;
    start.fini      = fini;
    start.rtld_fini = rtld_fini;
    start.stack_end = stack_end;

    // the main program says where to reach it
    const char* port   = getenv("SUBSPACE_PORT");
    const char* cookie = getenv("SUBSPACE_COOKIE");
    if (!port || !cookie)
        startMain();

    settings.port   = atoi(port);
    settings.cookie = (uint32_t)strtoul(cookie, NULL, 16);
    cleanEnvironment();

    // returns only if FTL isn't to be started
    osExit(entryPoint());
}
