#include "ftl/stdlib.h"

INITWRAP(crt_malloc);
Symbol SYM(crt_malloc) = {
    SYMNAME("malloc"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "malloc" }, { 0 } }
};
FuncInfo FUNCINFO(crt_malloc) = { .rettype = RET_PTR };

INITWRAP(crt_free);
Symbol SYM(crt_free) = {
    SYMNAME("free"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "free" }, { 0 } }
};
FuncInfo FUNCINFO(crt_free) = { .rettype = RET_VOID };

Symbol SYM(crt_realloc) = {
    SYMNAME("realloc"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "realloc" }, { 0 } }
};
FuncInfo FUNCINFO(crt_realloc) = { .rettype = RET_PTR };

Symbol SYM(crt_strdup) = {
    SYMNAME("strdup"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "strdup" }, { 0 } }
};
FuncInfo FUNCINFO(crt_strdup) = { .rettype = RET_PTR };

INITWRAP(crt_snprintf);
Symbol SYM(crt_snprintf) = {
    SYMNAME("snprintf"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "snprintf" }, { 0 } }
};
FuncInfo FUNCINFO(crt_snprintf) = { .rettype = RET_INT };

INITWRAP(crt_sin);
Symbol SYM(crt_sin) = {
    SYMNAME("sin"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "sin" }, { 0 } }
};
FuncInfo FUNCINFO(crt_sin) = { .rettype = RET_FLOAT };

Symbol SYM(crt_rand) = {
    SYMNAME("rand"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "rand" }, { 0 } }
};
FuncInfo FUNCINFO(crt_rand) = { .rettype = RET_INT };

INITWRAP(crt_srand);
Symbol SYM(crt_srand) = {
    SYMNAME("srand"),
    .find = { { .type = SYMBOL_FIND_IMPORT, .name = "srand" }, { 0 } }
};
FuncInfo FUNCINFO(crt_srand) = { .rettype = RET_VOID, .args = { ARG_INT } };
