#include "ftl/soundcontrol.h"

Symbol SYM(SoundControl_Sounds) = {
    SYMNAME("SoundControl::Sounds"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12SoundControl6SoundsE" }, { 0 } }
};

INITWRAP(SoundControl_StartPlaylist);
Symbol SYM(SoundControl_StartPlaylist) = {
    SYMNAME("SoundControl::StartPlaylist"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12SoundControl13StartPlaylistERKSt6vectorISsSaISsEE" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControl_StartPlaylist) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

INITWRAP(SoundControl_PlaySoundMix);
Symbol SYM(SoundControl_PlaySoundMix) = {
    SYMNAME("SoundControl::PlaySoundMix"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12SoundControl12PlaySoundMixERKSsfb" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControl_PlaySoundMix) = {
    .rettype = RET_INT,
    .args    = { ARG_PTR, ARG_PTR, ARG_FLOAT, ARG_INT }
};

// The other form of the sound code. No Linux version has had it yet.

INITWRAP(ISoundControl_Ref);
Symbol SYM(ISoundControl_Ref) = {
    SYMNAME("ISoundControl::Ref"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN13ISoundControl3RefEv" }, { 0 } }
};
FuncInfo FUNCINFO(ISoundControl_Ref) = { .rettype = RET_PTR };

Symbol SYM(ISoundControl_vtable_StartPlaylist_offset) = {
    SYMNAME("ISoundControl->StartPlaylist"),
    .find = { { 0 } }
};

Symbol SYM(ISoundControl_vtable_PlaySoundMix_offset) = {
    SYMNAME("ISoundControl->PlaySoundMix"),
    .find = { { 0 } }
};

Symbol SYM(SoundControlBASS_StartPlaylist) = {
    SYMNAME("SoundControlBASS::StartPlaylist"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN16SoundControlBASS13StartPlaylistERKSt6vectorISsSaISsEE" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControlBASS_StartPlaylist) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(SoundControlSIL_StartPlaylist) = {
    SYMNAME("SoundControlSIL::StartPlaylist"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN15SoundControlSIL13StartPlaylistERKSt6vectorISsSaISsEE" },
             { 0 } }
};
FuncInfo FUNCINFO(SoundControlSIL_StartPlaylist) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};
