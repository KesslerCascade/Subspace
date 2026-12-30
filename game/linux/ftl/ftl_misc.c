#include "ftl/mainmenu.h"
#include "ftl/misc.h"
#include "hook/module.h"

// The main menu writes the three numbers of the version to string streams, the last one first:
//
//    mov $n, %esi
//    ...
//    call std::ostream::operator<<(int)
//
// The calls of it are the only ones of one function with n, 6, and 1 as the second argument.
static void findVersion(addr_t base, Symbol* sym, SymbolFind* find)
{
    addr_t start = symAddr(base, MainMenu_OnRender);
    if (!start)
        return;

    ModuleInfo* mi = moduleInfo(base);
    int32 idx      = saFind(mi->funclist, uintptr, start);
    if (idx < 0 || idx + 1 >= saSize(mi->funclist))
        return;

    struct {
        addr_t target;
        uint32 num;
    } calls[3]           = { 0 };
    const uint8_t* p     = (const uint8_t*)start;
    const uint8_t* end   = (const uint8_t*)mi->funclist.a[idx + 1] - 32;
    for (; p < end; p++) {
        uint32 num;
        memcpy(&num, p + 1, sizeof(num));
        if (*p != 0xbe || num > 255)   // mov imm32, esi
            continue;

        const uint8_t* q = p + 5;
        while (q < p + 21 && *q != 0xe8) q++;   // call
        if (*q != 0xe8)
            continue;

        int32 rel;
        memcpy(&rel, q + 1, sizeof(rel));
        calls[0]        = calls[1];
        calls[1]        = calls[2];
        calls[2].target = (addr_t)q + 5 + rel;
        calls[2].num    = num;
        if (calls[0].target == calls[2].target && calls[1].target == calls[2].target &&
            calls[1].num == 6 && calls[2].num == 1) {
            SYM(version_rev).addr       = calls[0].num;
            SYM(version_minor).addr     = calls[1].num;
            SYM(version_major).addr     = calls[2].num;
            SYM(version_rev).resolved   = true;
            SYM(version_minor).resolved = true;
            SYM(version_major).resolved = true;
            return;
        }
    }
}

INITWRAP(srandom32);
Symbol SYM(srandom32) = {
    SYMNAME("srandom32"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "srandom32" }, { 0 } }
};
FuncInfo FUNCINFO(srandom32) = { .rettype = RET_VOID, .args = { ARG_INT } };

Symbol SYM(version_major) = {
    SYMNAME("version_major"),
    .find = { { .type = SYMBOL_FIND_CUSTOM, .func = findVersion }, { 0 } }
};

Symbol SYM(version_minor) = {
    SYMNAME("version_minor"),
    .find = { { .type = SYMBOL_FIND_CUSTOM, .func = findVersion }, { 0 } }
};

Symbol SYM(version_rev) = {
    SYMNAME("version_rev"),
    .find = { { .type = SYMBOL_FIND_CUSTOM, .func = findVersion }, { 0 } }
};

INITWRAP(random32);
Symbol SYM(random32) = {
    SYMNAME("random32"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "random32" }, { 0 } }
};
FuncInfo FUNCINFO(random32) = { .rettype = RET_INT };
