#include "ftl/graphics/csurface.h"

INITWRAP(CSurface_GL_SetColor);
Symbol SYM(CSurface_GL_SetColor) = {
    SYMNAME("CSurface::GL_SetColor"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8CSurface11GL_SetColorE8GL_Color" }, { 0 } }
};
FuncInfo FUNCINFO(CSurface_GL_SetColor) = { .rettype = RET_VOID, .args = { ARG_INT } };

Symbol SYM(CSurface_GL_BlitFrameBuffer) = {
    SYMNAME("CSurface::GL_BlitFrameBuffer"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN8CSurface18GL_BlitFrameBufferEPiffb" },
             { 0 } }
};
FuncInfo FUNCINFO(CSurface_GL_BlitFrameBuffer) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_FLOAT, ARG_FLOAT, ARG_INT }
};

Symbol SYM(CSurface_FinishFrame) = {
    SYMNAME("CSurface::FinishFrame"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8CSurface11FinishFrameEv" }, { 0 } }
};
FuncInfo FUNCINFO(CSurface_FinishFrame) = { .rettype = RET_VOID };
