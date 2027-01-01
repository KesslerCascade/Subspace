#pragma once

#include "subspace.h"

// A repository that the site is published with. The user has cloned it and logged in, and git keeps what it
// needs for that by itself: it is never asked for here, and we never see it.

/// Put in the repository's folder, to know it again. Only a folder that has it is written to, or one that
/// was empty.
#define GIT_MARKER _S ".subspace-stats"

typedef enum GitResult {
    GIT_Ok,
    GIT_NoGit,       // it isn't installed
    GIT_NoRepo,      // the folder isn't the top of a repository
    GIT_Foreign,     // it has files that aren't ours
    GIT_Unchanged,   // there was nothing new to publish
    GIT_Failed,      // git said why
    GIT_Stopped,     // it took too long, or Subspace ends
} GitResult;

typedef struct Git {
    string exe;
    string dir;
    string log;             // file with what the last command wrote
    atomic(bool)* stop;     // set when it has to end
    string said;            // the last lines of it
} Git;

/// @param stop Checked while git runs
GitResult gitOpen(_Out_ Git* git, strref dir, strref log, atomic(bool)* stop);
void gitClose(_Inout_ Git* git);

/// Gets what was published from elsewhere
GitResult gitFetch(_Inout_ Git* git);

/// Publishes our files
/// @param files Names in the folder, all that are ours
GitResult gitPublish(_Inout_ Git* git, sa_string files, strref message);
