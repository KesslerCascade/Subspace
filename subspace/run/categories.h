#pragma once

#include <cx/container.h>
#include <cx/string.h>
#include "subspace.h"

// The categories that a run can be in. Those that the user has made are kept in the database. A run
// has the name of its own, so there can be others, as with runs from another computer. Names that only
// differ in case are the same category.

#define CATEGORY_MAXLEN 40

/// Gets all of them by name
void categoriesList(_Out_ sa_string* out, Subspace* ss);

/// Gets the name of a category as it is in the list
/// @return false if there is none of this name
bool categoriesFind(_Inout_ string* out, Subspace* ss, _In_opt_ strref name);

/// Counts the runs that are in one
int32 categoriesCount(Subspace* ss, _In_opt_ strref name);

/// Makes what was typed a name
/// @return false if nothing is left
bool categoriesClean(_Inout_ string* name);

bool categoriesAdd(Subspace* ss, _In_opt_ strref name);

/// Gives one another name, for all of its runs. If there is one of that name, it gets them.
bool categoriesRename(Subspace* ss, _In_opt_ strref from, _In_opt_ strref to);

/// Deletes one, which leaves its runs without any
bool categoriesDelete(Subspace* ss, _In_opt_ strref name);

/// Gets the category that new runs get, or an empty string
void categoriesDefault(_Inout_ string* out, Subspace* ss);
void categoriesSetDefault(Subspace* ss, _In_opt_ strref name);
