#pragma once

#include <cx/container.h>
#include <cxui.h>

/// Breaks text into lines no wider than width, at spaces and where it has line breaks
/// @param out Receives the lines; an initialized string array
void uiTextWrap(sa_string* out, CxUiFont* font, strref text, int32 width);

/// Draws one line of text, shortened with an ellipsis if it's wider than the box
void uiTextDrawFit(CxUiDraw* d, CxUiFont* font, CxUiRect box, strref text, flags_t align,
                   CxUiColor color);

/// The height of text broken into lines no wider than width
int32 uiTextWrappedHeight(CxUiFont* font, strref text, int32 width);

/// Draws text broken into lines, clipped to the box
/// @param align CxUiTextAlign, for each line across the box
/// @return The height of all the lines
int32 uiTextDrawWrapped(CxUiDraw* d, CxUiFont* font, CxUiRect box, strref text, flags_t align,
                        CxUiColor color);

/// Gets a font for a widget's scale, remaking it if the scale has changed
/// @param font The font kept between calls; starts out NULL
CxUiFont* uiFontFor(CxUiFont** font, CxUiWidget* w, strref faces, float32 size, uint32 flags);

/// Where a widget is, in physical pixels from the top left of its window's client area
CxUiRect uiWidgetRect(CxUiWidget* w);

#define UI_FONT_SANS _S"Arial;sans"
