#include "ftl/settings.h"

INITWRAP(Settings_GetDlcEnabled);
Symbol SYM(Settings_GetDlcEnabled) = {
    SYMNAME("Settings::GetDlcEnabled"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8Settings13GetDlcEnabledEv" }, { 0 } }
};
FuncInfo FUNCINFO(Settings_GetDlcEnabled) = { .rettype = RET_BOOL };
