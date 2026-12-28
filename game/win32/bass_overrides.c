#include "bass_overrides.h"

#include <cx/string.h>

#include "feature/quantumslipstream.h"
#include "log/gamelog.h"

#define BASS_UNICODE 0x80000000

typedef DWORD(__stdcall* BASS_StreamCreateFile_t)(BOOL mem, const void* file, unsigned __int64 off,
                                                  unsigned __int64 len, DWORD flags);

typedef int(__stdcall* BASS_ErrorGetCode_t)(void);

// FTL has BASS play music right from ftl.dat, without its own functions
DWORD __stdcall sc_BASS_StreamCreateFile(BOOL mem, const void* file, unsigned __int64 off,
                                         unsigned __int64 len, DWORD flags)
{
    BASS_StreamCreateFile_t create = (BASS_StreamCreateFile_t)
        GetProcAddress(GetModuleHandleA("bass.dll"), "BASS_StreamCreateFile");
    BASS_ErrorGetCode_t error = (BASS_ErrorGetCode_t)
        GetProcAddress(GetModuleHandleA("bass.dll"), "BASS_ErrorGetCode");
    if (!create)
        return 0;

    if (mem || !quantumSlipstreamIsOverlay(off, len))
        return create(mem, file, off, len, flags);

    DWORD ret = create(FALSE, strToUTF16S(settings.overlay), off, len, flags | BASS_UNICODE);
    if (ret)
        logFmt(Verbose, _S"Streaming music from overlay: ${uint}", stvar(uint64, off));
    else
        logFmt(
            Warn,
            _S"BASS error streaming music from overlay at ${uint}, flags ${uint(hex)}: error ${int}",
            stvar(uint64, off),
            stvar(uint32, flags),
            stvar(int32, error ? error() : -1));
    return ret;
}
