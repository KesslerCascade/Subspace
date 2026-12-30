#pragma once

#include "ui/summaryimage/summaryimage.h"

typedef struct SummaryImagePartInfo {
    const char* name;           ///< of the setting
    const char* text;           ///< what it is called
    SummaryImagePart parent;    ///< an earlier part that it belongs to, or SIP_Count
} SummaryImagePartInfo;

extern const SummaryImagePartInfo summaryImageParts[SIP_Count];

/// The setting of a part, whatever that of its parent is
bool summaryImageHasPart(Subspace* ss, SummaryImagePart part);
void summaryImageSetPart(Subspace* ss, SummaryImagePart part, bool on);

/// Puts a picture of the run that is shown on the clipboard
/// @return false if there is no run or it didn't work
bool summaryImageCopy(SubspaceUI* ui);
