#pragma once

// Logs the systems that the ship gained or lost since the last scan, with the source that is
// current for the inventory.
void systemScan(void);
void systemReset(void);
const char* systemName(int id);   // as in the logs, or NULL
