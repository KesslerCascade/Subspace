#include "ftl/cfps.h"

Symbol SYM(CFPS_FPSControl) = {
    SYMNAME("CFPS::FPSControl"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CFPS10FPSControlE" }, { 0 } }
};

INITWRAP(CFPS_GetTime);
Symbol SYM(CFPS_GetTime) = {
    SYMNAME("CFPS::GetTime"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CFPS7GetTimeEv" }, { 0 } }
};
FuncInfo FUNCINFO(CFPS_GetTime) = { .rettype = RET_FLOAT, .args = { ARG_PTR } };

Symbol SYM(CFPS_OnLoop) = {
    SYMNAME("CFPS::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN4CFPS6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(CFPS_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(CFPS_SpeedFactor_offset) = {
    SYMNAME("CFPS->SpeedFactor"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CFPS", .name = "SpeedFactor" }, { 0 } }
};

Symbol SYM(CFPS_fps_offset) = {
    SYMNAME("CFPS->fps"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "CFPS", .name = "NumFrames" }, { 0 } }
};
