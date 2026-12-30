// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/page/settingspage.h"
// clang-format on
// ==================== Auto-generated section ends ======================
bool SettingsPage_make(_In_ SettingsPage* self)
{
    return true;
}

bool SettingsPage_update(_In_ SettingsPage* self)
{
    return true;
}

bool SettingsPage_show(_In_ SettingsPage* self)
{
    return true;
}

void SettingsPage_destroy(_In_ SettingsPage* self)
{
    cxuiDestroy(self->h);
    // Autogen begins -----
    objDestroyWeak(&self->owner);
    objRelease(&self->h);
    strDestroy(&self->imgname);
    strDestroy(&self->title);
    // Autogen ends -------
}

_objinit_guaranteed bool SettingsPage_init(_In_ SettingsPage* self)
{
    // Autogen begins -----
    return true;
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/page/settingspage.auto.inc"
// clang-format on
// Autogen ends -------
