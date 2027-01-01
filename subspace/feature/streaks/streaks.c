// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "feature/streaks/streaks.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "feature/streaks/streaks.h"
#include "feature/streaks/streakspage.h"
#include "feature/publish/publish.h"
#include "ui/subspaceui.h"
#include <cx/format.h>
#include "run/streak.h"

_objfactory_guaranteed Streaks* Streaks_create(Subspace* ss)
{
    Streaks* self;
    self = objInstCreate(Streaks);

    self->ss = ss;
    strDup(&self->name, _S"Streaks");
    self->publisher = publisherCreate(ss);

    objInstInit(self);
    return self;
}

extern SettingsPage* SubspaceFeature_createSettingsPage(_In_ SubspaceFeature* self, SubspaceUI* ui);   // parent
#define parent_createSettingsPage(ui) SubspaceFeature_createSettingsPage((SubspaceFeature*)(self), ui)
SettingsPage* Streaks_createSettingsPage(_In_ Streaks* self, SubspaceUI* ui)
{
    return SettingsPage(streakspageCreate(self, ui));
}

extern void SubspaceFeature_applyDefaultSettings(_In_ SubspaceFeature* self);   // parent
#define parent_applyDefaultSettings() SubspaceFeature_applyDefaultSettings((SubspaceFeature*)(self))
void Streaks_applyDefaultSettings(_In_ Streaks* self)
{
    ssdLockedTransaction(self->settings)
    {
        if (!ssdPtr(self->settings, _S"category"))
            ssdSet(self->settings, _S"category", true, stvar(strref, _S"Streak"));
        if (!ssdPtr(self->settings, _S"fair"))
            ssdSet(self->settings, _S"fair", true, stvar(bool, true));
    }

    // The same as for the combat log. The feature registry isn't available yet.
    bool tracking = ssdVal(bool, self->ss->settings, _S"feature/RunTracker/enabled", false);
    if (tracking && ssdVal(bool, self->ss->settings, _S"feature/RunTracker/available", false))
        return;
    if (!tracking && self->enabled)
        ssdSet(self->ss->settings, _S"feature/Streaks/enabled", true, stvar(bool, false));
    self->enabled = false;
    self->locked  = true;
}

extern void SubspaceFeature_enable(_In_ SubspaceFeature* self, bool enabled);   // parent
#define parent_enable(enabled) SubspaceFeature_enable((SubspaceFeature*)(self), enabled)
void Streaks_enable(_In_ Streaks* self, bool enabled)
{
    parent_enable(enabled);
    streaksUpdateHangar(self);
}

static void setText(Streaks* self, strref name, strref text)
{
    string was = 0;
    ssdStringOut(self->settings, name, &was);
    if (!strEq(was, text)) {
        ssdSet(self->settings, name, true, stvar(strref, text));
        featureSendSettingCur(self, name);
    }
    strDestroy(&was);
}

void Streaks_updateHangar(_In_ Streaks* self)
{
    Subspace* ss = self->ss;
    string text  = 0;
    strref ship  = _S"";
    if (featureIsEnabled(self) && streakMode(ss)) {
        StreakCount count;
        StreakRun run;
        int64 runid;
        int32 next = streakOnDeck(ss);
        streakGet(&count, &run, &runid, ss);
        strFormat(&text,
                  langGet(ss, next >= 0 ? _S"streak_hangar_next" : _S"streak_hangar"),
                  stvar(int32, count.current),
                  stvar(strref, next >= 0 ? (strref)streakShips[next].label : _S""));
        if (next >= 0)
            ship = (strref)streakShips[next].id;
    }
    setText(self, _S"hangar", text ? text : _S"");
    setText(self, _S"hangarship", ship);
    strDestroy(&text);
}

void Streaks_destroy(_In_ Streaks* self)
{
    // Autogen begins -----
    objRelease(&self->publisher);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "feature/streaks/streaks.auto.inc"
// clang-format on
// Autogen ends -------
