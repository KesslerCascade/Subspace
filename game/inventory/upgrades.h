#pragma once

#include <stdbool.h>
#include "ftl/types.h"

// The upgrade screen charges for each click and gives a refund for each undo. Only what is left
// when the upgrades are applied is logged.

// Takes note of scrap spent or refunded; false if the upgrade screen isn't open.
bool upgradeSpend(int scrap);

// Logs the upgrades that are about to be applied, and the scrap spent on them.
void upgradeLog(Upgrades* up);

// Events change the levels directly. Start remembers them, and Finish logs the ones that went up.
void upgradeEventStart(void);
void upgradeEventFinish(void);

void upgradeReset(void);
