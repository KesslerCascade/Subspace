#include "subspacegame.h"

#include <cx/string.h>
#include <windows.h>

void osShowError(const char* str)
{
    MessageBoxW(NULL, strToUTF16S((strref)str), L"Subspace", MB_ICONERROR | MB_OK);
}