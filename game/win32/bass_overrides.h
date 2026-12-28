#pragma once

#include <cx/cx.h>

#include <windows.h>

DWORD __stdcall sc_BASS_StreamCreateFile(BOOL mem, const void* file, unsigned __int64 off,
                                         unsigned __int64 len, DWORD flags);
