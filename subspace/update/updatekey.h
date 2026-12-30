#pragma once

#include <cx/string.h>

// The public keys that a file with the latest version may be signed with, as signupdate.ps1 prints them.
// More than one, so that another can take over if a private key is lost. Without any, Subspace doesn't look
// for updates.
static const strref updateKeys[] = {
    _SL("BMJfSZiiMUfox6RnBh+ncXwZZE9vJVtQGnS+n3Un7yWh4vaCm1LkVfVIEZVxm6HpKx2S6KC41R5Wlp7Uum8av7A="),
};
