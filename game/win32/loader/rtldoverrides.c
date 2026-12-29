#include <cx/cx.h>

#include "win32/bass_overrides.h"
#include "win32/kernel32_overrides.h"
#include "win32/msvcrt_overrides.h"
#include "win32/nodevices.h"
#include "rtld.h"

#include <windows.h>

enum {
    OVERRIDE_NONE     = 0,
    OVERRIDE_KERNEL32 = 1,
    OVERRIDE_DEVICES  = 2,
    OVERRIDE_BASS     = 3,
    OVERRIDE_MSVCRT   = 4,
};

int overrideModule(const char* name)
{
    if (!stricmp(name, "Kernel32.dll"))
        return OVERRIDE_KERNEL32;
    if (!stricmp(name, "User32.dll") || !stricmp(name, "Gdi32.dll") ||
        !stricmp(name, "Winmm.dll"))
        return OVERRIDE_DEVICES;
    if (!stricmp(name, "Bass.dll"))
        return OVERRIDE_BASS;
    if (!stricmp(name, "Msvcrt.dll"))
        return OVERRIDE_MSVCRT;

    return 0;
}

#define OVR(x)             \
    if (!strcmp(name, #x)) \
    return (DWORD)x
#define SCOVR(x)           \
    if (!strcmp(name, #x)) \
    return (DWORD)sc_##x

static DWORD overrideKernel32(const char* name)
{
    SCOVR(GetModuleFileNameA);
    SCOVR(GetModuleFileNameW);
#ifdef SUBSPACE_TEST
    SCOVR(CreateMutexA);
#endif
    return 0;
}

static DWORD overrideDevices(const char* name)
{
#ifdef SUBSPACE_TEST
    SCOVR(EnumDisplayDevicesA);
    SCOVR(SwapBuffers);
    SCOVR(waveOutGetNumDevs);
    SCOVR(waveOutGetDevCapsA);
    SCOVR(waveOutOpen);
    SCOVR(waveOutPrepareHeader);
    SCOVR(waveOutUnprepareHeader);
    SCOVR(waveOutWrite);
    SCOVR(waveOutReset);
    SCOVR(waveOutClose);
#endif
    return 0;
}

static DWORD overrideBass(const char* name)
{
    SCOVR(BASS_StreamCreateFile);
#ifdef SUBSPACE_TEST
    SCOVR(BASS_Init);
#endif
    return 0;
}

static DWORD overrideMsvcrt(const char* name)
{
#ifdef SUBSPACE_TEST
    if (!ftlHeapOverridden())
        return 0;
#endif
    SCOVR(malloc);
    SCOVR(calloc);
    SCOVR(realloc);
    SCOVR(free);
    return 0;
}

DWORD overrideProcAddress(int module, const char* name)
{
    switch (module & OVERRIDE_ALL_MASK) {
    case OVERRIDE_KERNEL32:
        return overrideKernel32(name);
    case OVERRIDE_DEVICES:
        return overrideDevices(name);
    case OVERRIDE_BASS:
        return overrideBass(name);
    case OVERRIDE_MSVCRT:
        return overrideMsvcrt(name);
    }
    return 0;
}

DWORD overrideProcAddressOrdinal(int module, DWORD ordinal)
{
    /*    switch (module & OVERRIDE_ALL_MASK) {
        case OVERRIDE_WINSOCK2:
            return overrideWS2Ordinal(ordinal);
        } */
    return 0;
}
