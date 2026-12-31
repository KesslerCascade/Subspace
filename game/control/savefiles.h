#pragma once

#include <stdbool.h>

// Tells the main process where FTL keeps its files, and that they were just written
// @param menu Whether that is because FTL is back at the main menu
void saveFilesSend(bool menu);
