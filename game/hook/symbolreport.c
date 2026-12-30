#include <cx/stype/stvar.h>

#include "hook/disasmtrace.h"
#include "hook/symbol.h"
#include "hook/symbolreport.h"
#include "control.h"

typedef struct SymbolState {
    addr_t addr;
    bool resolved;
} SymbolState;

#ifdef WIN32
static bool traceOutputs(DisasmTrace* trace, Symbol* sym)
{
    for (int i = 0; i < 16; i++) {
        if (trace->out[i] == sym)
            return true;
    }
    return false;
}
#endif

static void reportSymbol(ControlState* cs, addr_t base, SymbolListEntry* ent, SymbolState* saved,
                         int count)
{
    Symbol* sym     = ent->sym;
    ControlMsg* msg = controlMsgCreate(_S"Symbol");
    sa_uint32 traces;
    saInit(&traces, uint32, 4);

    cfieldSet(msg, _S"id", strref, (strref)ent->id);
#ifdef SYMBOL_DEBUG
    cfieldSet(msg, _S"name", strref, (strref)sym->name);
#endif
    if (sym->resolved)
        cfieldSet(msg, _S"addr", uint64, (uint64)sym->addr);

    for (SymbolFind* find = sym->find; find->type != 0; ++find) {
        if (find->type == SYMBOL_FIND_EXPORT) {
            cfieldSet(msg, _S"export", strref, (strref)find->name);
#ifdef WIN32
        } else if (find->type == SYMBOL_FIND_DISASM) {
            uint32 result = SYMREPORT_NOMATCH;
            if (!traceOutputs(find->disasm, sym))
                result = SYMREPORT_NOOUTPUT;
            else if (disasmTrace(base, find->disasm))
                result = (uint32)sym->addr;
            saPush(&traces, uint32, result);

            // a trace overwrites all of its outputs, don't let it affect the other symbols
            for (int i = 0; i < count; i++) {
                symbolList[i].sym->addr     = saved[i].addr;
                symbolList[i].sym->resolved = saved[i].resolved;
            }
#endif
        }
    }

    if (saSize(traces) > 0)
        htInsert(&msg->fields, strref, _S"traces", stvar, stvar(sarray, traces));
    saDestroy(&traces);

    controlSendMsg(cs, msg);
    controlMsgDestroy(msg);
}

int symbolResolveAll(addr_t base)
{
    int count = 0;
    while (symbolList[count].sym) {
        _symResolve(base, symbolList[count].sym);
        ++count;
    }
    return count;
}

void symbolReport(ControlState* cs, addr_t base)
{
    int count = symbolResolveAll(base);

    SymbolState* saved = xaAlloc(sizeof(SymbolState) * count);
    for (int i = 0; i < count; i++) {
        saved[i].addr     = symbolList[i].sym->addr;
        saved[i].resolved = symbolList[i].sym->resolved;
    }

    ControlMsg* msg = controlMsgCreate(_S"Symbols");
    cfieldSet(msg, _S"base", uint32, (uint32)base);
    cfieldSet(msg, _S"count", int32, count);
    controlSendMsg(cs, msg);
    controlMsgDestroy(msg);

    for (int i = 0; i < count; i++) {
        reportSymbol(cs, base, &symbolList[i], saved, count);
    }
    controlFlush(cs);

    xaFree(saved);
}
