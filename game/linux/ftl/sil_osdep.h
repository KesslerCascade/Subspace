#pragma once

#include "ftl/struct.h"
#include "hook/function.h"

typedef struct SysTexture SysTexture;

DECLSYM(SysTexture_empty_offset);
#define SysTexture_empty(texture) MEMBER(ftlbase, SysTexture, texture, uint8_t, empty)
