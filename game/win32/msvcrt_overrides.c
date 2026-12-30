#include <cx/cx.h>

#include "msvcrt_overrides.h"

#include <mimalloc.h>
#include <windows.h>

// None of the functions FTL imports hands over a block that FTL has to free, but if one ever turns
// up, it goes back to the heap it came from.

typedef void*(__cdecl* realloc_t)(void* ptr, size_t size);
typedef void(__cdecl* free_t)(void* ptr);

#ifdef SUBSPACE_TEST
int foreignBlocks;

bool ftlHeapOverridden(void)
{
    char heap[16];
    DWORD len = GetEnvironmentVariableA("SUBSPACE_HEAP", heap, sizeof(heap));
    return !(len > 0 && len < sizeof(heap) && !strcmp(heap, "msvcrt"));
}
#endif

static void* msvcrtProc(const char* name)
{
#ifdef SUBSPACE_TEST
    InterlockedIncrement((LONG*)&foreignBlocks);
#endif
    return (void*)GetProcAddress(GetModuleHandleA("msvcrt.dll"), name);
}

void* __cdecl sc_malloc(size_t size)
{
    return mi_malloc(size);
}

void* __cdecl sc_calloc(size_t count, size_t size)
{
    return mi_calloc(count, size);
}

void* __cdecl sc_realloc(void* ptr, size_t size)
{
    if (ptr && !mi_any_heap_contains(ptr))
        return ((realloc_t)msvcrtProc("realloc"))(ptr, size);

    // unlike mimalloc, msvcrt frees the block and returns NULL
    if (ptr && size == 0) {
        mi_free(ptr);
        return NULL;
    }
    return mi_realloc(ptr, size);
}

void __cdecl sc_free(void* ptr)
{
    if (!ptr)
        return;
    if (mi_any_heap_contains(ptr))
        mi_free(ptr);
    else
        ((free_t)msvcrtProc("free"))(ptr);
}
