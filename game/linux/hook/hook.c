#include "hook/hook.h"
#include "hook/module.h"

// Every place that refers to a function is changed: pointers to it in the data, such as in virtual
// tables, and the calls and jumps in the code.
static int replaceReferences(addr_t base, addr_t oldfunc, addr_t newfunc)
{
    ModuleInfo* mi  = moduleInfo(base);
    AddrList* ptrs  = addrListFindByPtr(mi->ptrhash, oldfunc);
    AddrList* calls = addrListFindByPtr(mi->relcallhash, oldfunc);
    int count       = 0;

    for (int i = 0; ptrs && i < saSize(*ptrs); i++) {
        *(addr_t*)ptrs->a[i] = newfunc;
        ++count;
    }
    for (int i = 0; calls && i < saSize(*calls); i++) {
        int32_t rel = (int32_t)(newfunc - (calls->a[i] + 4));
        memcpy((void*)calls->a[i], &rel, sizeof(rel));
        ++count;
    }
    return count;
}

#ifdef _DEBUG
bool _hookFunction(addr_t base, addr_t addr, const FuncInfo* fi, void* pre, void* post,
                   const char* funcname)
#else
bool _hookFunction(addr_t base, addr_t addr, const FuncInfo* fi, void* pre, void* post)
#endif
{
    void* hookfunc = hookCreate(addr, fi, pre, post);
    return hookfunc && replaceReferences(base, addr, (addr_t)hookfunc) > 0;
}

#ifdef _DEBUG
bool _replaceFunction(addr_t base, addr_t addr, const FuncInfo* fi, void* replacement,
                      const char* funcname)
#else
bool _replaceFunction(addr_t base, addr_t addr, const FuncInfo* fi, void* replacement)
#endif
{
    void* replfunc = replacementCreate(fi, replacement);
    return replfunc && replaceReferences(base, addr, (addr_t)replfunc) > 0;
}

// Code refers to a variable by its distance from the next instruction. This finds only the
// instructions that end with it, which are those without an immediate operand.
int replaceVariable(addr_t base, addr_t from, const void* to)
{
    SegInfo code;
    int count = 0;
    if (!getCodeSeg(base, &code))
        return 0;

    for (addr_t p = code.start + 1; p + 4 <= code.end; p++) {
        int32_t rel;
        memcpy(&rel, (void*)p, sizeof(rel));
        if (p + 4 + rel == from && (*(uint8_t*)(p - 1) & 0xc7) == 0x05) {   // disp32(%rip)
            rel = (int32_t)((addr_t)to - (p + 4));
            memcpy((void*)p, &rel, sizeof(rel));
            ++count;
        }
    }
    return count;
}
