#pragma once

#include <cx/string.h>
#include <cxui.h>

/// A popup menu, made each time it is shown
typedef struct UiMenu UiMenu;

UiMenu* uiMenuCreate(void);

/// @param id What uiMenuPopup() returns when it is chosen; not 0
void uiMenuAdd(UiMenu* menu, int32 id, strref title, bool enabled);
/// Adds an item with a check mark if checked
void uiMenuAddCheck(UiMenu* menu, int32 id, strref title, bool checked);
void uiMenuAddSeparator(UiMenu* menu);

/// @param sub Belongs to menu from now on
void uiMenuAddSub(UiMenu* menu, strref title, UiMenu* sub, bool enabled);

/// Shows a menu until something is chosen or it is dismissed, then destroys it
/// @param w The widget it is for
/// @param x Physical pixels from the widget's left edge
/// @param y From its top edge
/// @return The id chosen, or 0
int32 uiMenuPopup(UiMenu* menu, CxUiWidget* w, int32 x, int32 y);

void uiMenuDestroy(UiMenu* menu);
