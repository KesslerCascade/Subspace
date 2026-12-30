#include "kbmgr/keymap.h"
#include <cx/platform/win.h>

bool keymapPunctuation(uint32 scancode, int32* ch)
{
    // the keys that depend on the layout, beside letters and digits, are all in this range
    UINT vk = MapVirtualKeyW((scancode & 0x100 ? 0xE000 : 0) | (scancode & 0xFF),
                             MAPVK_VSC_TO_VK_EX);
    if (vk < VK_OEM_1)
        return false;

    // out of range for a dead key, and for keys that type nothing
    UINT typed = MapVirtualKeyW(vk, MAPVK_VK_TO_CHAR);
    *ch        = typed > ' ' && typed < 0x7f ? (int32)typed : 0;
    return true;
}
