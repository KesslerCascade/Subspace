#include "ftl/achievementtracker.h"
#include "ftl/gameover.h"
#include "ftl/soundcontrol.h"
#include "ftl/storebox.h"
#include "hook/disasmtrace.h"

Symbol SYM(SoundControl_Sounds) = {
    SYMNAME("SoundControl::Sounds"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12SoundControl6SoundsE" },
             { 0 } }
};

INITWRAP(SoundControl_StartPlaylist);
Symbol SYM(SoundControl_StartPlaylist) = {
    SYMNAME("SoundControl::StartPlaylist"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_OnLoop_trace },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN12SoundControl13StartPlaylistERKSt6vectorINSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEESaIS6_EE" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControl_StartPlaylist) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

INITWRAP(SoundControl_PlaySoundMix);
Symbol SYM(SoundControl_PlaySoundMix) = {
    SYMNAME("SoundControl::PlaySoundMix"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &AchievementTracker_OnLoop_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &AchievementTracker_OnLoop_trace_2 },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "FTLGame._ZN12SoundControl12PlaySoundMixERKNSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEEfb" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControl_PlaySoundMix) = {
    .nargs   = 4,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false },
                { 4, ARG_PTR, 0, true },
                { 4, ARG_FLOAT, 0, true },
                { 4, ARG_INT, 0, true } },
    .rettype = RET_INT
};

INITWRAP(ISoundControl_Ref);
Symbol SYM(ISoundControl_Ref) = {
    SYMNAME("ISoundControl::Ref"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_OnLoop_sound_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_OnLoop_sound_trace_2 },
             { .type = SYMBOL_FIND_EXPORT, .name = "_ZN13ISoundControl3RefEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ISoundControl_Ref) = { .nargs = 0, .purecdecl = true, .rettype = RET_PTR };

Symbol SYM(ISoundControl_vtable_StartPlaylist_offset) = {
    SYMNAME("ISoundControl->StartPlaylist"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_OnLoop_sound_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &GameOver_OnLoop_sound_trace_2 },
             { 0 } }
};

Symbol SYM(ISoundControl_vtable_PlaySoundMix_offset) = {
    SYMNAME("ISoundControl->PlaySoundMix"),
    .find = { { .type = SYMBOL_FIND_DISASM, .disasm = &StoreBox_Purchase_sound_trace },
             { .type = SYMBOL_FIND_DISASM, .disasm = &StoreBox_Purchase_sound_trace_2 },
             { 0 } }
};

Symbol SYM(SoundControlBASS_StartPlaylist) = {
    SYMNAME("SoundControlBASS::StartPlaylist"),
    .find = { { .type   = SYMBOL_FIND_VIRTUAL,
                .cls    = "16SoundControlBASS",
                .offset = &SYM(ISoundControl_vtable_StartPlaylist_offset) },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN16SoundControlBASS13StartPlaylistERKSt6vectorINSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEESaIS6_EE" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControlBASS_StartPlaylist) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};

Symbol SYM(SoundControlSIL_StartPlaylist) = {
    SYMNAME("SoundControlSIL::StartPlaylist"),
    .find = { { .type   = SYMBOL_FIND_VIRTUAL,
                .cls    = "15SoundControlSIL",
                .offset = &SYM(ISoundControl_vtable_StartPlaylist_offset) },
             { .type = SYMBOL_FIND_EXPORT,
                .name =
                    "_ZN15SoundControlSIL13StartPlaylistERKSt6vectorINSt7__cxx1112basic_stringIcSt11char_traitsIcESaIcEEESaIS6_EE" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControlSIL_StartPlaylist) = {
    .nargs   = 2,
    .stdcall = true,
    .args    = { { 4, ARG_PTR, REG_ECX, false }, { 4, ARG_PTR, 0, true } },
    .rettype = RET_VOID
};
