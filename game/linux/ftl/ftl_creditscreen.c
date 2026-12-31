#include "ftl/creditscreen.h"

Symbol SYM(CreditScreen_pausing_offset) = {
    SYMNAME("CreditScreen->pausing"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CreditScreen", .name = "pausing" }, { 0 } }
};
