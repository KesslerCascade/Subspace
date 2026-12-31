#include "ftl/resourcecontrol.h"

Symbol SYM(ResourceControl_RenderLoadingBar) = {
    SYMNAME("ResourceControl::RenderLoadingBar"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN15ResourceControl16RenderLoadingBarEff" },
             { 0 } }
};
FuncInfo FUNCINFO(ResourceControl_RenderLoadingBar) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_FLOAT, ARG_FLOAT }
};

Symbol SYM(ResourceControl_preLoadProgress1_offset) = {
    SYMNAME("ResourceControl->preLoadProgress[0]"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ResourceControl",
                .name = "preLoadProgress.first" },
             { 0 } }
};

Symbol SYM(ResourceControl_preLoadProgress2_offset) = {
    SYMNAME("ResourceControl->preLoadProgress[1]"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ResourceControl",
                .name = "preLoadProgress.second" },
             { 0 } }
};
