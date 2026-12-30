#include "ui/widget/uimenu.h"
#include <cx/platform/win.h>
#include "ui/widget/uitext.h"

UiMenu* uiMenuCreate(void)
{
    return (UiMenu*)CreatePopupMenu();
}

void uiMenuAdd(UiMenu* menu, int32 id, strref title, bool enabled)
{
    AppendMenuW((HMENU)menu, MF_STRING | (enabled ? 0 : MF_GRAYED), id, strToUTF16S(title));
}

void uiMenuAddCheck(UiMenu* menu, int32 id, strref title, bool checked)
{
    AppendMenuW((HMENU)menu, MF_STRING | (checked ? MF_CHECKED : 0), id, strToUTF16S(title));
}

void uiMenuAddSeparator(UiMenu* menu)
{
    AppendMenuW((HMENU)menu, MF_SEPARATOR, 0, NULL);
}

void uiMenuAddSub(UiMenu* menu, strref title, UiMenu* sub, bool enabled)
{
    AppendMenuW((HMENU)menu,
                MF_POPUP | (enabled ? 0 : MF_GRAYED),
                (UINT_PTR)sub,
                strToUTF16S(title));
}

int32 uiMenuPopup(UiMenu* menu, CxUiWidget* w, int32 x, int32 y)
{
    CxUiRect r = uiWidgetRect(w);
    POINT pt   = { r.x + x, r.y + y };
    HWND owner = GetActiveWindow();
    int32 ret  = 0;

    if (owner) {
        ClientToScreen(owner, &pt);
        ret = TrackPopupMenuEx((HMENU)menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, owner, NULL);
    }

    uiMenuDestroy(menu);
    return ret;
}

void uiMenuDestroy(UiMenu* menu)
{
    DestroyMenu((HMENU)menu);
}
