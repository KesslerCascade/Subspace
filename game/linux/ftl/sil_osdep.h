#pragma once

#include "ftl/struct.h"
#include "hook/function.h"

typedef struct SysTexture SysTexture;

DECLSYM(SysTexture_empty_offset);
#define SysTexture_empty(texture) MEMBER(ftlbase, SysTexture, texture, uint8_t, empty)

// Width, height, and pixels as ARGB, for _NET_WM_ICON
DECLSYM(window_icon);
#define FTL_window_icon (*symPtr(long*, ftlbase, window_icon))
DECLSYM(window_icon_len);
#define FTL_window_icon_len (*symPtr(int, ftlbase, window_icon_len))
