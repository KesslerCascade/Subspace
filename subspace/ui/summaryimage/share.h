#pragma once

#include "ui/summaryimage/summaryimage.h"

/// Names of the parts, for their settings and texts
extern const char* const summaryImageParts[SIP_Count];

bool summaryImageHasPart(Subspace* ss, SummaryImagePart part);
void summaryImageSetPart(Subspace* ss, SummaryImagePart part, bool on);

/// Puts a picture of the run that is shown on the clipboard
/// @return false if there is no run or it didn't work
bool summaryImageCopy(SubspaceUI* ui);
