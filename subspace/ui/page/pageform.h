#pragma once

#include <cx/obj.h>
#include <cxui.h>

// The parts pages of the settings window are made of. Each is added to the end of a container.
// What they return is the container's: it lasts as long as the page's widgets do.

/// The column everything on a page is in, as a reference the caller owns
CxUiBox* pageColumn(void);

/// A row or column inside another
CxUiBox* _pageBox(CxUiWidget* parent, uint32 orient, int32 gap);
#define pageRow(parent, gap)   _pageBox(CxUiWidget(parent), CXUI_ORIENT_H, gap)
#define pageStack(parent, gap) _pageBox(CxUiWidget(parent), CXUI_ORIENT_V, gap)

/// A column whose radio buttons are one choice; changed is called with self
CxUiRadioGroup* _pageRadioGroup(CxUiWidget* parent, int32 gap, CxUiChangeFn changed, void* self);
#define pageRadioGroup(parent, gap, changed, self) \
    _pageRadioGroup(CxUiWidget(parent), gap, changed, self)

/// Gives a widget the focus once its window is shown
void _pageFocusFirst(CxUiWidget* w);
#define pageFocusFirst(w) _pageFocusFirst(CxUiWidget(w))

/// A heading
// Doubles every `&`, for a text in a label that isn't ours
void pageLiteral(string* text);
CxUiLabel* _pageTitle(CxUiWidget* parent, strref text);
#define pageTitle(parent, text) _pageTitle(CxUiWidget(parent), text)

/// Text broken into lines
/// @param height The least room it takes, in device-independent pixels
CxUiLabel* _pageText(CxUiWidget* parent, strref text, int32 height);
#define pageText(parent, text, height) _pageText(CxUiWidget(parent), text, height)

CxUiLabel* _pageLabel(CxUiWidget* parent, strref text);
#define pageLabel(parent, text) _pageLabel(CxUiWidget(parent), text)

void _pageSpace(CxUiWidget* parent, int32 width, int32 height);
#define pageSpace(parent, width, height) _pageSpace(CxUiWidget(parent), width, height)

/// Takes the room left over
void _pageFill(CxUiWidget* parent);
#define pageFill(parent) _pageFill(CxUiWidget(parent))

/// A line across the page
void _pageSeparator(CxUiWidget* parent);
#define pageSeparator(parent) _pageSeparator(CxUiWidget(parent))

/// changed is called with self
CxUiCheck* _pageCheck(CxUiWidget* parent, strref title, strref tip, CxUiChangeFn changed,
                      void* self);
#define pageCheck(parent, title, tip, changed, self) \
    _pageCheck(CxUiWidget(parent), title, tip, changed, self)

CxUiRadio* _pageRadio(CxUiWidget* parent, strref title, strref tip);
#define pageRadio(parent, title, tip) _pageRadio(CxUiWidget(parent), title, tip)

/// clicked is called with self
CxUiButton* _pageButton(CxUiWidget* parent, strref title, int32 padding, CxUiActivateFn clicked,
                        void* self);
#define pageButton(parent, title, clicked, self) \
    _pageButton(CxUiWidget(parent), title, 2, clicked, self)
// A taller one, for those at the bottom of a window
#define pageWinButton(parent, title, clicked, self) \
    _pageButton(CxUiWidget(parent), title, 6, clicked, self)

/// A text field
/// @param columns How wide it is, in characters; 0 for all the room there is
/// @param changed Called with self
CxUiTextField* _pageTextField(CxUiWidget* parent, int32 columns, CxUiChangeFn changed, void* self);
#define pageTextField(parent, columns, changed, self) \
    _pageTextField(CxUiWidget(parent), columns, changed, self)

/// Sets a text field, leaving the caret where it is if the text is there already
void pageSetText(CxUiTextField* field, strref text);

/// Asks for a folder
/// @param path The folder to start in; receives the one chosen
/// @return true if one was chosen
bool pageBrowseFolder(CxUiWindow* parent, strref title, string* path);
