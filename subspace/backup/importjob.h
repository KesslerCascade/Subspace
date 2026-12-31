#pragma once

#include "backup/backup.h"
#include "backup/import.h"

// What takes the place of the settings at the next start
#define IMPORTED_FILENAME _S "/subspace.json.imported"

// Whether there is anything of Subspace in a folder
bool importPossible(_In_opt_ strref dir);

// Does it, on the queue for backups. After one with the settings, Subspace has to start again.
void importRun(Backup* backup, ImportJob* job);

// Before the settings are opened: puts those that were imported in their place
void importSettings(Subspace* ss);
