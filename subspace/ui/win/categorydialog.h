#pragma once

#include <cxui.h>
#include "subspace.h"

/// Asks for a new category, and adds it to the list
/// @param name Receives its name. If there is one of that name already, this is it.
/// @return false if it was canceled
bool categoryNew(Subspace* ss, CxUiWindow* parent, _Inout_ string* name);

/// Lets the user add, rename, and delete categories
void categoryManage(Subspace* ss, CxUiWindow* parent);
