#include "hook/vtable.h"
#include "hook/string.h"

// Value of a pointer in the image when it was analyzed. Hooks replace the pointers in virtual
// tables, so what is there now may not be the original function.
static addr_t origPointer(ModuleInfo* mi, addr_t loc)
{
    uintptr ret = 0;
    htFind(mi->relochash, uintptr, loc, uintptr, &ret);
    return ret;
}

static bool isCode(SegInfo* code, addr_t addr)
{
    return addr >= code->start && addr < code->end;
}

// A virtual table is the offset to the top of the object, a pointer to the type information, and
// the functions. The type information is a pointer to its own virtual table, the name of the class,
// and the type information of the base classes.
static addr_t findVTable(addr_t base, ModuleInfo* mi, SegInfo* code, const char* classname)
{
    AddrList* names = findAllStrings(base, (strref)classname);
    for (int i = 0; names && i < saSize(*names); i++) {
        AddrList* namerefs = addrListFindByPtr(mi->ptrhash, names->a[i]);
        for (int j = 0; namerefs && j < saSize(*namerefs); j++) {
            addr_t typeinfo    = namerefs->a[j] - sizeof(addr_t);
            AddrList* typerefs = addrListFindByPtr(mi->ptrhash, typeinfo);
            for (int k = 0; typerefs && k < saSize(*typerefs); k++) {
                // it's also referenced in code, and by the type information of derived classes
                addr_t ref   = typerefs->a[k];
                addr_t funcs = ref + sizeof(addr_t);
                if (!isCode(code, ref) && *(addr_t*)(ref - sizeof(addr_t)) == 0 &&
                    isCode(code, origPointer(mi, funcs)))
                    return funcs;
            }
        }
    }
    return 0;
}

bool vtableFunctions(addr_t base, const char* classname, sa_uintptr* out)
{
    ModuleInfo* mi = moduleInfo(base);
    SegInfo code;
    if (!mi || !getCodeSeg(base, &code))
        return false;

    addr_t slot = findVTable(base, mi, &code, classname);
    if (!slot)
        return false;

    // whatever comes after the table doesn't start with a pointer to code
    addr_t func;
    while (isCode(&code, func = origPointer(mi, slot))) {
        saPush(out, uintptr, func);
        slot += sizeof(addr_t);
    }
    return true;
}

addr_t vtableFunction(addr_t base, const char* classname, addr_t offset)
{
    addr_t ret = 0;
    sa_uintptr funcs;
    saInit(&funcs, uintptr, 16);

    if (offset % sizeof(addr_t) == 0 && vtableFunctions(base, classname, &funcs) &&
        offset / sizeof(addr_t) < (addr_t)saSize(funcs))
        ret = funcs.a[offset / sizeof(addr_t)];

    saDestroy(&funcs);
    return ret;
}

addr_t vtableOverride(addr_t base, const char* classname, const char* basename, addr_t basefunc)
{
    addr_t ret = 0;
    sa_uintptr basefuncs, funcs;
    saInit(&basefuncs, uintptr, 16);
    saInit(&funcs, uintptr, 16);

    if (basefunc && vtableFunctions(base, basename, &basefuncs) &&
        vtableFunctions(base, classname, &funcs)) {
        int slot  = -1;
        int found = 0;
        for (int i = 0; i < saSize(basefuncs) && i < saSize(funcs); i++) {
            if (basefuncs.a[i] == basefunc) {
                slot = i;
                found++;
            }
        }
        if (found == 1 && funcs.a[slot] != basefunc)
            ret = funcs.a[slot];
    }

    saDestroy(&funcs);
    saDestroy(&basefuncs);
    return ret;
}

const char* objClassName(const void* obj)
{
    addr_t* vtable   = *(addr_t**)obj;
    addr_t* typeinfo = (addr_t*)vtable[-1];
    return (const char*)typeinfo[1];
}
