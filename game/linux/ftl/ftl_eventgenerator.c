#include "ftl/eventgenerator.h"

Symbol SYM(EventGenerator_GetBaseEvent) = {
    SYMNAME("EventGenerator::GetBaseEvent"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN14EventGenerator12GetBaseEventERKSsibi" },
             { 0 } }
};
FuncInfo FUNCINFO(EventGenerator_GetBaseEvent) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_PTR, ARG_INT, ARG_INT, ARG_INT }
};

Symbol SYM(EventGenerator_textLists_offset) = {
    SYMNAME("EventGenerator->textLists"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "EventGenerator", .name = "textLists" }, { 0 } }
};

Symbol SYM(EventGenerator_Clear) = {
    SYMNAME("EventGenerator::Clear"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN14EventGenerator5ClearEv" }, { 0 } }
};
FuncInfo FUNCINFO(EventGenerator_Clear) = { .rettype = RET_VOID, .args = { ARG_PTR } };
