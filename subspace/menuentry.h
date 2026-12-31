#pragma once

#include "subspace.h"

/// Subspace's entry in the applications menu. Only an AppImage needs to make its own.
typedef enum MenuEntry {
    MENU_Unavailable,   ///< not something that this program can do
    MENU_None,
    MENU_Own,     ///< made by Subspace, for this program
    MENU_Other,   ///< made by the user, or by a program that manages AppImages
} MenuEntry;

/// Whether there is an entry. The first call also corrects one that Subspace made, if the program has moved since.
MenuEntry menuEntryState(Subspace* ss);

/// Makes or removes Subspace's own entry. This also answers the question.
bool menuEntrySet(Subspace* ss, bool show);

/// Whether to ask the user if they want an entry
bool menuEntryAsk(Subspace* ss);
