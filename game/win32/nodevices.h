#pragma once

#include <cx/cx.h>

#include <windows.h>

#include <mmsystem.h>

// A disconnected remote desktop session has neither display nor sound devices, and FTL refuses to
// start without them. These replace the functions that FTL looks for devices with, so that debug
// builds can be tested there. Wherever there is a real device, they use it.

#ifdef SUBSPACE_TEST
BOOL __stdcall sc_EnumDisplayDevicesA(LPCSTR device, DWORD num, PDISPLAY_DEVICEA info, DWORD flags);
BOOL __stdcall sc_SwapBuffers(HDC dc);

BOOL __stdcall sc_BASS_Init(int device, DWORD freq, DWORD flags, HWND win, const GUID* dsguid);

UINT __stdcall sc_waveOutGetNumDevs(void);
MMRESULT __stdcall sc_waveOutGetDevCapsA(UINT_PTR device, LPWAVEOUTCAPSA caps, UINT size);
MMRESULT __stdcall sc_waveOutOpen(LPHWAVEOUT out, UINT device, LPCWAVEFORMATEX format,
                                  DWORD_PTR callback, DWORD_PTR instance, DWORD flags);
MMRESULT __stdcall sc_waveOutPrepareHeader(HWAVEOUT out, LPWAVEHDR hdr, UINT size);
MMRESULT __stdcall sc_waveOutUnprepareHeader(HWAVEOUT out, LPWAVEHDR hdr, UINT size);
MMRESULT __stdcall sc_waveOutWrite(HWAVEOUT out, LPWAVEHDR hdr, UINT size);
MMRESULT __stdcall sc_waveOutReset(HWAVEOUT out);
MMRESULT __stdcall sc_waveOutClose(HWAVEOUT out);
#endif
