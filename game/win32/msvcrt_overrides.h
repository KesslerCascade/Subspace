#include <stddef.h>

// FTL's memory comes from mimalloc, which is much faster than the heap of the old msvcrt.dll

void* __cdecl sc_malloc(size_t size);
void* __cdecl sc_calloc(size_t count, size_t size);
void* __cdecl sc_realloc(void* ptr, size_t size);
void __cdecl sc_free(void* ptr);

#ifdef SUBSPACE_TEST
// Test runs can compare the two: SUBSPACE_HEAP=msvcrt in the environment leaves FTL's functions alone
bool ftlHeapOverridden(void);
extern int foreignBlocks;   // how many blocks that aren't mimalloc's FTL has freed or resized
#endif
