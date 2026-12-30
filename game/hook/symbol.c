#include "hook/symbol.h"
#include "hook/disasmtrace.h"
#include "hook/function.h"
#include "hook/string.h"
#include "hook/vtable.h"

#ifdef SYMBOL_DEBUG
#include "log/gamelog.h"
#endif

static bool symFindOne(addr_t base, Symbol* sym, SymbolFind* find)
{
    addr_t addr;
    switch (find->type) {
    case SYMBOL_FIND_IMPORT:
        symFindLib(base, sym, find);
        break;
    case SYMBOL_FIND_EXPORT:
        addr = getExport(base, find->name);
        if (addr != 0) {
            sym->addr     = addr;
            sym->resolved = true;
        }
        break;
    case SYMBOL_FIND_STRING:
        addr = findString(base, (strref)find->str);
        if (addr != 0) {
            sym->addr     = addr;
            sym->resolved = true;
        }
        break;
#ifdef WIN32
    case SYMBOL_FIND_DISASM:
        disasmTrace(base, find->disasm);
        break;
#else
    case SYMBOL_FIND_MEMBER:
        symFindMember(base, sym, find);
        break;
#endif
    case SYMBOL_FIND_VIRTUAL:
        if (find->offset)
            addr = _symResolve(base, find->offset) ?
                vtableFunction(base, find->cls, find->offset->addr) :
                0;
        else
            addr = vtableOverride(base, find->cls, find->basecls, _symAddr(base, find->basefunc));
        if (addr != 0) {
            sym->addr     = addr;
            sym->resolved = true;
        }
        break;
    case SYMBOL_FIND_CUSTOM:
        find->func(base, sym, find);
        break;
    }

    return sym->resolved;
}

bool _symResolve(addr_t base, Symbol* sym)
{
    // go down the list of ways to find this symbol
    for (SymbolFind* find = sym->find; !sym->resolved && find->type != 0; ++find) {
        symFindOne(base, sym, find);
    }

#ifdef SYMBOL_DEBUG
    if (!sym->resolved && !sym->warned) {
        logFmt(Warn, _S"Failed to resolve symbol \"${string}\"", stvar(strref, (strref)sym->name));
        sym->warned = true;
    }
#endif

    return sym->resolved;
}
