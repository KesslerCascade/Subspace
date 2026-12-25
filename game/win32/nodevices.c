#include "nodevices.h"

#ifdef SUBSPACE_TEST

#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")

#include <GL/gl.h>
#pragma comment(lib, "opengl32.lib")

// ---- Display ----------------

static bool haveDisplay(void)
{
    DISPLAY_DEVICEA first = { .cb = sizeof(first) };
    return EnumDisplayDevicesA(NULL, 0, &first, 0);
}

BOOL __stdcall sc_EnumDisplayDevicesA(LPCSTR device, DWORD num, PDISPLAY_DEVICEA info, DWORD flags)
{
    if (EnumDisplayDevicesA(device, num, info, flags))
        return TRUE;
    if (device || num != 0 || haveDisplay())
        return FALSE;

    // what the monitor of a disconnected session is called; it does have display modes
    lstrcpynA(info->DeviceName, "WinDisc", sizeof(info->DeviceName));
    info->StateFlags = DISPLAY_DEVICE_ATTACHED_TO_DESKTOP | DISPLAY_DEVICE_PRIMARY_DEVICE;
    return TRUE;
}

BOOL __stdcall sc_SwapBuffers(HDC dc)
{
    if (haveDisplay())
        return SwapBuffers(dc);

    // the driver would wait forever for the display to take the picture
    glFinish();
    return TRUE;
}

// ---- BASS, for sound in FTL 1.6.7 and later ----------------

typedef BOOL(__stdcall* BASS_Init_t)(int device, DWORD freq, DWORD flags, HWND win, const GUID* dsguid);

BOOL __stdcall sc_BASS_Init(int device, DWORD freq, DWORD flags, HWND win, const GUID* dsguid)
{
    BASS_Init_t init = (BASS_Init_t)GetProcAddress(GetModuleHandleA("bass.dll"), "BASS_Init");
    if (!init)
        return FALSE;

    // device 0 is BASS's own "no sound" device
    return init(device, freq, flags, win, dsguid) || init(0, freq, flags, win, dsguid);
}

// ---- waveOut, for sound in earlier versions ----------------

// A device that takes as long as a real one to play a buffer, but plays nothing. FTL opens only one
// and has it signal an event when a buffer is done.
static struct {
    CRITICAL_SECTION lock;
    HANDLE thread;
    HANDLE event;
    WAVEHDR* first;   // the buffer that is playing, and the ones after it
    WAVEHDR* last;
    double started;   // when the first one began, in ms
    double rate;      // bytes per ms
    volatile bool stop;
} silent;

#define SILENT_HANDLE ((HWAVEOUT)&silent)

// with the lock held
static void silentFinishFirst(void)
{
    WAVEHDR* hdr = silent.first;
    silent.first = hdr->lpNext;
    hdr->lpNext  = NULL;
    hdr->dwFlags = (hdr->dwFlags & ~WHDR_INQUEUE) | WHDR_DONE;
    SetEvent(silent.event);
}

static DWORD __stdcall silentThread(void* unused)
{
    while (!silent.stop) {
        Sleep(2);

        EnterCriticalSection(&silent.lock);
        while (silent.first) {
            double end = silent.started + silent.first->dwBufferLength / silent.rate;
            if (timeGetTime() < end)
                break;
            silent.started = end;
            silentFinishFirst();
        }
        LeaveCriticalSection(&silent.lock);
    }
    return 0;
}

UINT __stdcall sc_waveOutGetNumDevs(void)
{
    UINT num = waveOutGetNumDevs();
    return num > 0 ? num : 1;
}

MMRESULT __stdcall sc_waveOutGetDevCapsA(UINT_PTR device, LPWAVEOUTCAPSA caps, UINT size)
{
    if (waveOutGetNumDevs() > 0)
        return waveOutGetDevCapsA(device, caps, size);

    WAVEOUTCAPSA silentcaps = { .szPname   = "No sound",
                                .dwFormats = WAVE_FORMAT_48S16 | WAVE_FORMAT_4S16,
                                .wChannels = 2 };
    memcpy(caps, &silentcaps, min(size, sizeof(silentcaps)));
    return MMSYSERR_NOERROR;
}

MMRESULT __stdcall sc_waveOutOpen(LPHWAVEOUT out, UINT device, LPCWAVEFORMATEX format,
                                  DWORD_PTR callback, DWORD_PTR instance, DWORD flags)
{
    if (waveOutGetNumDevs() > 0)
        return waveOutOpen(out, device, format, callback, instance, flags);
    if (silent.thread || (flags & CALLBACK_TYPEMASK) != CALLBACK_EVENT)
        return MMSYSERR_ALLOCATED;

    InitializeCriticalSection(&silent.lock);
    silent.event  = (HANDLE)callback;
    silent.rate   = format->nAvgBytesPerSec / 1000.0;
    silent.stop   = false;
    silent.thread = CreateThread(NULL, 0, silentThread, NULL, 0, NULL);
    *out          = SILENT_HANDLE;
    SetEvent(silent.event);   // as for WOM_OPEN
    return MMSYSERR_NOERROR;
}

MMRESULT __stdcall sc_waveOutPrepareHeader(HWAVEOUT out, LPWAVEHDR hdr, UINT size)
{
    if (out != SILENT_HANDLE)
        return waveOutPrepareHeader(out, hdr, size);

    hdr->dwFlags |= WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}

MMRESULT __stdcall sc_waveOutUnprepareHeader(HWAVEOUT out, LPWAVEHDR hdr, UINT size)
{
    if (out != SILENT_HANDLE)
        return waveOutUnprepareHeader(out, hdr, size);
    if (hdr->dwFlags & WHDR_INQUEUE)
        return WAVERR_STILLPLAYING;

    hdr->dwFlags &= ~WHDR_PREPARED;
    return MMSYSERR_NOERROR;
}

MMRESULT __stdcall sc_waveOutWrite(HWAVEOUT out, LPWAVEHDR hdr, UINT size)
{
    if (out != SILENT_HANDLE)
        return waveOutWrite(out, hdr, size);

    EnterCriticalSection(&silent.lock);
    hdr->lpNext  = NULL;
    hdr->dwFlags = (hdr->dwFlags & ~WHDR_DONE) | WHDR_INQUEUE;
    if (silent.first) {
        silent.last->lpNext = hdr;
    } else {
        silent.first   = hdr;
        silent.started = timeGetTime();
    }
    silent.last = hdr;
    LeaveCriticalSection(&silent.lock);
    return MMSYSERR_NOERROR;
}

MMRESULT __stdcall sc_waveOutReset(HWAVEOUT out)
{
    if (out != SILENT_HANDLE)
        return waveOutReset(out);

    EnterCriticalSection(&silent.lock);
    while (silent.first)
        silentFinishFirst();
    LeaveCriticalSection(&silent.lock);
    return MMSYSERR_NOERROR;
}

MMRESULT __stdcall sc_waveOutClose(HWAVEOUT out)
{
    if (out != SILENT_HANDLE)
        return waveOutClose(out);
    if (silent.first)
        return WAVERR_STILLPLAYING;

    silent.stop = true;
    WaitForSingleObject(silent.thread, INFINITE);
    CloseHandle(silent.thread);
    silent.thread = NULL;
    DeleteCriticalSection(&silent.lock);
    return MMSYSERR_NOERROR;
}

#endif
