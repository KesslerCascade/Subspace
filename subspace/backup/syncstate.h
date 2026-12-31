#pragma once

#include "backup/backup.h"
#include "backup/sync.h"

// Finding out what to continue with before FTL starts. Runs on the queue for backups, as what is in restore.h.

// Looks for something newer from other computers. If it's clear what to take, it is taken.
// The outcome is in look.
void syncLook(Backup* backup, SyncLook* look);

// Continues with one of the states that the look has found
// @return SyncOutcome; SYNCED_Nothing or SYNCED_Failed
int32 syncAnswer(Backup* backup, SyncLook* look, int32 choice);
