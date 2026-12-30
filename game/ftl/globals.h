#pragma once

#include "ftl/ftl.h"
#include "hook/function.h"

DECLSYM(opt_framelimit);
#define g_opt_framelimit (*(char*)symAddr(ftlbase, opt_framelimit))

DECLSYM(Globals_Library);
#define g_Library ((TextLibrary*)symAddr(ftlbase, Globals_Library))
DECLSYM(Globals_Library_currentLanguage);
#define g_Library_currentLanguage ((basic_string*)symAddr(ftlbase, Globals_Library_currentLanguage))

DECLSYM(TargetFrameTimeMS);
// relocated out of read-only memory
#ifdef WIN32
extern double g_TargetFrameTimeMS;
#else
extern double* p_TargetFrameTimeMS;   // FTL can only reach the low 2 GB
#define g_TargetFrameTimeMS (*p_TargetFrameTimeMS)
#endif
extern double g_DefaultFrameTimeMS;   // saved copy of the default frame time

DECLSYM(ResourceControl_GlobalResources);
#define g_ResourceControl_GlobalResources \
    ((basic_sResourceControltring*)symAddr(ftlbase, ResourceControl_GlobalResources))

DECLSYM(Settings_difficulty);
#define g_Settings_difficulty (*(int*)symAddr(ftlbase, Settings_difficulty))

// This will always be set to 0, no need to define a macro to access it.
// But it's useful to have the address because a lot of FTL code references it.
DECLSYM(RNG_useSysRand);