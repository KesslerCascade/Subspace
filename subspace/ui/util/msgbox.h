#pragma once

#include <cxui.h>
#include "subspace.h"

/// Shows a message box with its buttons in the language of the UI, instead of the system's.
/// The buttons are chosen and numbered as with cxuiMessageBox().
int32 msgBox(Subspace* ss, const CxUiMessageBoxDesc* desc);
