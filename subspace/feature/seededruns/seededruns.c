// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/seededruns/seededruns.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/subspaceui.h"

_objfactory_guaranteed SeededRuns* SeededRuns_create(Subspace* ss)
{
    SeededRuns* self;
    self = objInstCreate(SeededRuns);

    self->ss = ss;
    strDup(&self->name, _S"SeededRuns");

    objInstInit(self);
    return self;
}

extern void SubspaceFeature_applyDefaultSettings(_In_ SubspaceFeature* self);   // parent
#define parent_applyDefaultSettings() SubspaceFeature_applyDefaultSettings((SubspaceFeature*)(self))
void SeededRuns_applyDefaultSettings(_In_ SeededRuns* self)
{
    ssdLockedTransaction(self->settings)
    {
        // a seed lasts only until the program ends
        ssdSet(self->settings, _S"seed", true, stvar(int32, 0));
        if (!ssdPtr(self->settings, _S"stable"))
            ssdSet(self->settings, _S"stable", true, stvar(bool, false));
    }
}

void SeededRuns_getNext(_In_ SeededRuns* self, _Out_ int32* seed, _Out_ bool* stable)
{
    *seed   = ssdVal(int32, self->settings, _S"seed", 0);
    *stable = ssdVal(bool, self->settings, _S"stable", false);
}

void SeededRuns_setNext(_In_ SeededRuns* self, int32 seed, bool stable)
{
    ssdSet(self->settings, _S"seed", true, stvar(int32, seed));
    ssdSet(self->settings, _S"stable", true, stvar(bool, stable));
    featureSendSettingCur(self, _S"seed");
    featureSendSettingCur(self, _S"stable");
    ssuiUpdateMain(self->ss->ui, _S"gameinfo");
}

// Autogen begins -----
// clang-format off
#include "feature/seededruns/seededruns.auto.inc"
// clang-format on
// Autogen ends -------
