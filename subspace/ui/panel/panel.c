// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/panel/panel.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/subspaceui.h"

void Panel_destroy(_In_ Panel* self)
{
    cxuiDestroy(self->h);
    // Autogen begins -----
    objRelease(&self->h);
    strDestroy(&self->title);
    // Autogen ends -------
}

bool Panel_make(_In_ Panel* self)
{
    return true;
}

bool Panel_update(_In_ Panel* self)
{
    return true;
}

intptr Panel_cmp(_In_ Panel* self, Panel* other, uint32 flags)
{
    return stCmp(strref, self->name, other->name);
}

_objinit_guaranteed bool Panel_init(_In_ Panel* self)
{
    // Autogen begins -----
    return true;
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/panel/panel.auto.inc"
// clang-format on
// Autogen ends -------
