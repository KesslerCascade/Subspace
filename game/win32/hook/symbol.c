#include "hook/symbol.h"
#include "loader/rtld.h"

#include <windows.h>

void symFindLib(addr_t base, Symbol* sym, SymbolFind* find)
{
    HMODULE lib = getLib(find->str);
    if (lib) {
        // what FTL's own import of it goes to, so that both use the same heap
        addr_t addr = overrideProcAddress(overrideModule(find->str), find->name);
        if (!addr)
            addr = (addr_t)GetProcAddress(lib, find->name);
        if (addr) {
            sym->addr     = addr;
            sym->resolved = true;
        }
    }
}
