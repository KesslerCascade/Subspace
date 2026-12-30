#pragma once

#include <cxui.h>
#include "run/logexport.h"

/// Asks what to export of a run and where to
/// @param desc Receives the answer, with the run in it already
/// @param path Receives the file, a path of the native filesystem
/// @return false if it was canceled
bool exportDialog(Subspace* ss, CxUiWindow* parent, LogExportDesc* desc, string* path);
