#include "ftl/capp.h"
#include "ftl/cfps.h"
#include "ftl/globals.h"
#include "hook/module.h"

// All of the settings are in one structure
static Symbol SYM(Settings_settings) = {
    SYMNAME("Settings::settings"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8Settings8settingsE" }, { 0 } }
};

Symbol SYM(opt_framelimit) = {
    SYMNAME("opt_framelimit"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "SettingValues",
                .name = "frameLimit",
                .var = &SYM(Settings_settings) },
             { 0 } }
};

Symbol SYM(Globals_Library) = {
    SYMNAME("Globals::Library"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7Globals7LibraryE" }, { 0 } }
};

Symbol SYM(Globals_Library_currentLanguage) = {
    SYMNAME("Globals::Library.currentLanguage"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "TextLibrary",
                .name = "currentLanguage",
                .var = &SYM(Globals_Library) },
             { 0 } }
};

Symbol SYM(ResourceControl_GlobalResources) = {
    SYMNAME("ResourceControl::GlobalResources"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN15ResourceControl15GlobalResourcesE" },
             { 0 } }
};

Symbol SYM(Settings_difficulty) = {
    SYMNAME("Settings::difficulty"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "SettingValues",
                .name = "difficulty",
                .var = &SYM(Settings_settings) },
             { 0 } }
};

// The frame limiter in CApp::OnExecute compares the time that a frame took with it, twice:
//
//    call CFPS::GetTime()
//    subsd ..., %xmm0
//    movsd TargetFrameTimeMS(%rip), %xmmN
static void findTargetFrameTime(addr_t base, Symbol* sym, SymbolFind* find)
{
    addr_t func = symAddr(base, CApp_OnExecute);
    ModuleInfo* mi  = moduleInfo(base);
    AddrList* calls = addrListFindByPtr(mi->funccallhash, symAddr(base, CFPS_GetTime));
    int32 idx       = saFind(mi->funclist, uintptr, func);
    if (!func || !calls || idx < 0 || idx + 1 >= saSize(mi->funclist))
        return;

    addr_t last = 0;
    for (int i = 0; i < saSize(*calls); i++) {
        if (calls->a[i] < func || calls->a[i] >= mi->funclist.a[idx + 1])
            continue;

        const uint8_t* p = (const uint8_t*)calls->a[i] + 5;
        for (int j = 0; j < 16; j++, p++) {
            if (p[0] == 0xf2 && p[1] == 0x0f && p[2] == 0x10 && (p[3] & 0xc7) == 0x05) {
                int32 rel;
                memcpy(&rel, p + 4, sizeof(rel));
                addr_t addr = (addr_t)p + 8 + rel;
                if (addr == last) {
                    sym->addr     = addr;
                    sym->resolved = true;
                    return;
                }
                last = addr;
                break;
            }
        }
    }
}

Symbol SYM(TargetFrameTimeMS) = {
    SYMNAME("TargetFrameTimeMS"),
    .find = { { .type = SYMBOL_FIND_CUSTOM, .func = findTargetFrameTime }, { 0 } }
};
