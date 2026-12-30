#pragma once

#include "ftl/ftl.h"
#include "ftl/struct.h"
#include "hook/function.h"

// There are two forms of FTL's sound code. In one, SoundControl is a class with a static object. In
// the other it's an interface, ISoundControl, and FTL creates an object of one of the classes that
// implement it when it starts. The functions here work with both.

// Each finds what's needed for a part of it in the form that this version of FTL has
bool soundFindStartPlaylist(addr_t base);
bool soundFindPlaySoundMix(addr_t base);

// The object, or NULL if there is none yet
SoundControl* soundControl(void);

// takes a vector of basic_strings
void soundStartPlaylist(SoundControl* self, vector* newPlayList);
unsigned int soundPlaySoundMix(SoundControl* self, basic_string* name, float volume, bool loop);

// FTL functions & wrappers below

DECLSYM(SoundControl_Sounds);

typedef void (*FUNCTYPE(SoundControl_StartPlaylist))(SoundControl* self, vector* newPlayList);
DECLFUNC(SoundControl_StartPlaylist);

typedef unsigned int (*FUNCTYPE(SoundControl_PlaySoundMix))(SoundControl* this, basic_string* name,
                                                            float volume, bool loop);
DECLFUNC(SoundControl_PlaySoundMix);

typedef SoundControl* (*FUNCTYPE(ISoundControl_Ref))(void);
DECLFUNC(ISoundControl_Ref);
#define ISoundControl_Ref() FCALL(ftlbase, ISoundControl_Ref)

DECLSYM(ISoundControl_vtable_StartPlaylist_offset);
DECLSYM(ISoundControl_vtable_PlaySoundMix_offset);

DECLSYM(SoundControlBASS_StartPlaylist);
DECLINFO(SoundControlBASS_StartPlaylist);
DECLSYM(SoundControlSIL_StartPlaylist);
DECLINFO(SoundControlSIL_StartPlaylist);
