#pragma once

#include <cxui.h>

/// Covers an area of the active window with a translucent color, to show where something that is
/// dragged would go. It takes neither the mouse nor the focus.
/// @param area Physical pixels from the top left of the window's client area
void uiDropMarkShow(CxUiRect area);
void uiDropMarkHide(void);
