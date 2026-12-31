#include "ftl/graphics/freetype.h"

INITWRAP(freetype_easy_print);
Symbol SYM(freetype_easy_print) = {
    SYMNAME("freetype::easy_print"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8freetype10easy_printEiffRKSs" }, { 0 } }
};
FuncInfo FUNCINFO(freetype_easy_print) = {
    .rettype = RET_FLOAT,
    .args    = { ARG_INT, ARG_FLOAT, ARG_FLOAT, ARG_PTR }
};

INITWRAP(freetype_easy_printRightAlign);
Symbol SYM(freetype_easy_printRightAlign) = {
    SYMNAME("freetype::easy_printRightAlign"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN8freetype20easy_printRightAlignEiffRKSs" },
             { 0 } }
};
FuncInfo FUNCINFO(freetype_easy_printRightAlign) = {
    .rettype = RET_FLOAT,
    .args    = { ARG_INT, ARG_FLOAT, ARG_FLOAT, ARG_PTR }
};

INITWRAP(freetype_easy_printCenter);
Symbol SYM(freetype_easy_printCenter) = {
    SYMNAME("freetype::easy_printCenter"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN8freetype16easy_printCenterEiffRKSs" },
             { 0 } }
};
FuncInfo FUNCINFO(freetype_easy_printCenter) = {
    .rettype = RET_FLOAT,
    .args    = { ARG_INT, ARG_FLOAT, ARG_FLOAT, ARG_PTR }
};

INITWRAP(freetype_easy_measurePrintLines);
Symbol SYM(freetype_easy_measurePrintLines) = {
    SYMNAME("freetype::easy_measurePrintLines"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN8freetype22easy_measurePrintLinesEiffiRKSs" },
             { 0 } }
};
FuncInfo FUNCINFO(freetype_easy_measurePrintLines) = {
    .rettype = RET_FLOAT,
    .args    = { ARG_INT, ARG_FLOAT, ARG_FLOAT, ARG_INT, ARG_PTR }
};
