#include "hook/symbol.h"

#include <dlfcn.h>

#include "hook/dwarf.h"

// FTL's own calls go to the same functions, so memory can be handed from one side to the other
void symFindLib(addr_t base, Symbol* sym, SymbolFind* find)
{
    void* addr = dlsym(RTLD_DEFAULT, find->name);
    if (addr) {
        sym->addr     = (addr_t)addr;
        sym->resolved = true;
    }
}

void symFindMember(addr_t base, Symbol* sym, SymbolFind* find)
{
    addr_t start = 0;
    uintptr_t offset;
    if (find->var && !(start = _symAddr(base, find->var)))
        return;
    if (dwarfMember(find->cls, find->name, &offset)) {
        sym->addr     = start + offset;
        sym->resolved = true;
    }
}
