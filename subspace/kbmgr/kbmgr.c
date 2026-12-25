// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "kbmgr/kbmgr.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "gamemgr/gamemgr.h"
#include "keymap.h"

_objfactory_guaranteed KBMgr* KBMgr_create(Subspace* subspace)
{
    KBMgr* self;
    self = objInstCreate(KBMgr);

    self->ss = subspace;

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool KBMgr_init(_In_ KBMgr* self)
{
    // Autogen begins -----
    rwlockInit(&self->kbmgrlock);
    htInit(&self->binds, string, object, 16);
    return true;
    // Autogen ends -------
}

static int32 loadKeyBind(Subspace* ss, strref name, int32 default_key)
{
    int32 ret = default_key;

    string kpath = 0, kname = 0;
    strConcat(&kpath, _S"keybinds/", name);
    if (ssdStringOut(ss->settings, kpath, &kname))
        ret = keymapParse(kname);   // empty if it's unbound
    strDestroy(&kname);
    strDestroy(&kpath);

    return ret;
}

static void saveKeyBind(Subspace* ss, strref name, int32 key)
{
    string kpath = 0, kname = 0;
    strConcat(&kpath, _S"keybinds/", name);
    if (key == CXUI_KEY_None || !cxuiKeyFormat(&kname, key, 0))
        strDup(&kname, _S"");
    ssdSet(ss->settings, kpath, true, stvar(string, kname));
    strDestroy(&kname);
    strDestroy(&kpath);
}

void KBMgr_reg(_In_ KBMgr* self, SubspaceFeature* owner, _In_opt_ strref name, int default_key)
{
    KeyBind* kb = keybindCreate(owner, name);

    kb->key    = loadKeyBind(self->ss, name, default_key);
    kb->ftlkey = keymapFTL(kb->key);

    withWriteLock (&self->kbmgrlock) {
        htInsertC(&self->binds, string, kb->name, object, &kb);
    }
}

bool KBMgr_bind(_In_ KBMgr* self, _In_opt_ strref name, int key)
{
    bool ret = false;
    KeyBind* bind;

    // ensure that this is a valid key we know how to map to FTL
    if (key != CXUI_KEY_None && keymapFTL(key) == 0)
        return false;

    rwlockAcquireWrite(&self->kbmgrlock);
    if (htFind(self->binds, strref, name, object, &bind)) {
        bind->key    = key;
        bind->ftlkey = keymapFTL(key);
        rwlockReleaseWrite(&self->kbmgrlock);
        ret = true;

        saveKeyBind(self->ss, name, key);

        ControlClient* client = NULL;
        GameInst* ginst       = subspaceGame(self->ss);
        if (ginst)
            client = objAcquireFromWeak(ControlClient, ginst->client);

        // if a client is connected, send an update
        if (client) {
            withReadLock (&self->kbmgrlock) {
                keybindSend(bind, client);
            }
        }

        objRelease(&client);
        objRelease(&ginst);
        objRelease(&bind);
    } else {
        rwlockReleaseWrite(&self->kbmgrlock);
    }

    return ret;
}

int KBMgr_get(_In_ KBMgr* self, _In_opt_ strref name)
{
    int ret = 0;

    withReadLock (&self->kbmgrlock) {
        KeyBind* bind;
        if (htFind(self->binds, strref, name, object, &bind, HT_Borrow)) {
            ret = bind->key;
        }
    }

    return ret;
}

void KBMgr_sendAll(_In_ KBMgr* self, ControlClient* client)
{
    withReadLock (&self->kbmgrlock) {
        foreach (hashtable, hti, self->binds) {
            KeyBind* bind = (KeyBind*)htiVal(object, hti);
            keybindSend(bind, client);
        }
    }
}

void KBMgr_destroy(_In_ KBMgr* self)
{
    // Autogen begins -----
    rwlockDestroy(&self->kbmgrlock);
    htDestroy(&self->binds);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "kbmgr/kbmgr.auto.inc"
// clang-format on
// Autogen ends -------
