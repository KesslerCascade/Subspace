#pragma once

#include "feature/featureregistry.h"

#include "feature/combatlog/combatlog.h"
#include "feature/frameadv/frameadv.h"
#include "feature/infoblock/infoblock.h"
#include "feature/numerichull/numerichull.h"
#include "feature/practicemode/practicemode.h"
#include "feature/quantumslipstream/quantumslipstream.h"
#include "feature/runtracker/runtracker.h"
#include "feature/savemanager/savemanager.h"
#include "feature/screenshot/screenshot.h"
#include "feature/seededruns/seededruns.h"
#include "feature/streaks/streaks.h"
#include "feature/timewarp/timewarp.h"
#include "feature/tweaks/tweaks.h"
#include "feature/weapontraining/weapontraining.h"

void registerAllFeatures(FeatureRegistry *reg);