#include "ftl/textlibrary.h"

INITWRAP(TextLibrary_GetText);
Symbol* SYMP(TextLibrary_GetText);
FuncInfo* FUNCINFOP(TextLibrary_GetText);

// only in versions that don't have the other one
Symbol SYM(TextLibrary_GetText_2arg) = {
    SYMNAME("TextLibrary::GetText(2)"),
    .find = { { 0 } }
};
FuncInfo FUNCINFO(TextLibrary_GetText_2arg) = { 0 };

Symbol SYM(TextLibrary_GetText_3arg) = {
    SYMNAME("TextLibrary::GetText(3)"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11TextLibrary7GetTextERKSsS1_" }, { 0 } }
};
FuncInfo FUNCINFO(TextLibrary_GetText_3arg) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_PTR, ARG_RET, ARG_PTR }
};
