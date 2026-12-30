#include "ui/widget/dropmark.h"
#include <cx/platform/win.h>
#include "ui/widget/colors.h"

#define MARK_CLASS L"SubspaceDropMark"
#define MARK_ALPHA 110

static HWND mark;

static HWND createMark(HWND owner)
{
    static ATOM cls;
    if (!cls) {
        WNDCLASSW wc = {
            .lpfnWndProc   = DefWindowProcW,
            .hInstance     = GetModuleHandleW(NULL),
            .hbrBackground = CreateSolidBrush(RGB(colorDrop.r, colorDrop.g, colorDrop.b)),
            .lpszClassName = MARK_CLASS,
        };
        cls = RegisterClassW(&wc);
    }

    HWND ret = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW,
                               MARK_CLASS,
                               L"",
                               WS_POPUP,
                               0,
                               0,
                               0,
                               0,
                               owner,
                               NULL,
                               GetModuleHandleW(NULL),
                               NULL);
    if (ret)
        SetLayeredWindowAttributes(ret, 0, MARK_ALPHA, LWA_ALPHA);
    return ret;
}

void uiDropMarkShow(CxUiRect area)
{
    HWND owner = GetActiveWindow();
    POINT pt   = { area.x, area.y };

    // it goes away with its owner
    if (!IsWindow(mark))
        mark = owner ? createMark(owner) : NULL;
    if (!mark)
        return;

    ClientToScreen(GetWindow(mark, GW_OWNER), &pt);
    SetWindowPos(mark, HWND_TOP, pt.x, pt.y, area.w, area.h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void uiDropMarkHide(void)
{
    if (mark)
        DestroyWindow(mark);
    mark = NULL;
}
