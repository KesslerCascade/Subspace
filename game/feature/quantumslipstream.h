#pragma once

#include "ftl/sil.h"
#include "subspacegame.h"

// Called with ftl.dat when FTL registers it as its package
void quantumSlipstreamRegister(PackageModuleInfo* module);

// Whether an offset and length that FTL has for ftl.dat are really those of a file in the overlay
bool quantumSlipstreamIsOverlay(int64 off, int64 len);

// Whether the player's credits music is in the overlay
bool quantumSlipstreamHasCredits();

// Whether Subspace's own sound for screenshots is in the overlay
bool quantumSlipstreamHasScreenshotSound();
