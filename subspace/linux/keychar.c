#include "kbmgr/keymap.h"

#include <gtk/gtk.h>

bool keymapPunctuation(uint32 scancode, int32* ch)
{
    // FTL takes what a key types without Shift in the first layout, whichever is in use
    GdkKeymapKey* keys = NULL;
    guint* vals        = NULL;
    guint val          = 0;
    int n              = 0;
    GdkDisplay* d      = gdk_display_get_default();

    if (!d || !gdk_display_map_keycode(d, scancode, &keys, &vals, &n))
        return false;
    for (int i = 0; i < n; i++) {
        if (keys[i].group == 0 && keys[i].level == 0)
            val = vals[i];
    }
    g_free(keys);
    g_free(vals);

    // a key symbol is the character itself, up to the end of Latin-1
    if (val <= ' ' || val > 0xff)
        return false;
    if (val >= 'A' && val <= 'Z')
        val += 'a' - 'A';
    *ch = val < 0x7f ? (int32)val : 0;
    return true;
}
