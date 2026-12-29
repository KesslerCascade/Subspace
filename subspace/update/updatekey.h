#pragma once

#include <cx/string.h>

// The public keys that a file with the latest version may be signed with, as signupdate.ps1 prints them.
// More than one, so that another can take over if a private key is lost. Without any, Subspace doesn't look
// for updates.
static const strref updateKeys[] = {
    NULL,
};
