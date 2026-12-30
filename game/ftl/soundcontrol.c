#include "ftl/soundcontrol.h"
#include "hook/vtable.h"

#include <string.h>

static bool isInterface;

typedef struct VirtualCall {
    addr_t addr;
    void* wrap;
} VirtualCall;

static bool findObject(addr_t base)
{
    if (symResolve(base, SoundControl_Sounds))
        return true;
    isInterface = symResolve(base, ISoundControl_Ref);
    return isInterface;
}

bool soundFindStartPlaylist(addr_t base)
{
    if (!findObject(base))
        return false;
    if (!isInterface)
        return symResolve(base, SoundControl_StartPlaylist);

    // a version may be without one of them
    bool bass = symResolve(base, SoundControlBASS_StartPlaylist);
    bool sil  = symResolve(base, SoundControlSIL_StartPlaylist);
    return bass || sil;
}

bool soundFindPlaySoundMix(addr_t base)
{
    if (!findObject(base))
        return false;
    return isInterface ? symResolve(base, ISoundControl_vtable_PlaySoundMix_offset) :
                         symResolve(base, SoundControl_PlaySoundMix);
}

SoundControl* soundControl(void)
{
    return isInterface ? ISoundControl_Ref() : symPtr(SoundControl, ftlbase, SoundControl_Sounds);
}

// The function at an offset in the virtual table of an object
static addr_t virtualFunc(SoundControl* self, addr_t offset)
{
    return *(addr_t*)(*(addr_t*)self + offset);
}

static void* virtualWrap(VirtualCall* call, addr_t addr, const FuncInfo* fi)
{
    if (call->addr != addr) {
        call->addr = addr;
        call->wrap = wrapCreate(addr, fi);
    }
    return call->wrap;
}

void soundStartPlaylist(SoundControl* self, vector* newPlayList)
{
    static VirtualCall call;

    if (!isInterface) {
        FCALL(ftlbase, SoundControl_StartPlaylist, self, newPlayList);
        return;
    }

    // it's hooked in these, so the virtual table no longer has the original
    const char* cls = objClassName(self);
    Symbol* sym     = !strcmp(cls, "16SoundControlBASS") ? &SYM(SoundControlBASS_StartPlaylist) :
            !strcmp(cls, "15SoundControlSIL")            ? &SYM(SoundControlSIL_StartPlaylist) :
                                                           NULL;
    addr_t addr     = sym && sym->resolved ?
            sym->addr :
            virtualFunc(self, symAddr(ftlbase, ISoundControl_vtable_StartPlaylist_offset));
    FUNCTYPE(SoundControl_StartPlaylist)
    func = virtualWrap(&call, addr, &FUNCINFO(SoundControl_StartPlaylist));
    func(self, newPlayList);
}

unsigned int soundPlaySoundMix(SoundControl* self, basic_string* name, float volume, bool loop)
{
    static VirtualCall call;

    if (!isInterface)
        return FCALL(ftlbase, SoundControl_PlaySoundMix, self, name, volume, loop);

    addr_t addr = virtualFunc(self, symAddr(ftlbase, ISoundControl_vtable_PlaySoundMix_offset));
    FUNCTYPE(SoundControl_PlaySoundMix)
    func = virtualWrap(&call, addr, &FUNCINFO(SoundControl_PlaySoundMix));
    return func(self, name, volume, loop);
}
