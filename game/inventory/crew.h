#pragma once

// Logs the crew that the player gained, lost for good or renamed since the last scan, with the source
// that is current for the inventory. Crew that the clone bay is bringing back aren't lost.
void crewScan(void);
void crewAllDied(void);   // the run is over, though some may still be dying
void crewReset(void);
