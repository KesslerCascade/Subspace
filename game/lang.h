#pragma once

#include <cx/container.h>
#include <cx/string.h>

// The texts that are shown in the game come from the main process in the language of its UI, and
// again when that changes. A text has a name that starts with game_, as in data/lang.

void langSet(sa_string keys, sa_string texts);

// The text with that name, or the English one in the source if there is none. It is borrowed, and
// lives until the next message is handled. Only for FTL's own thread.
strref langGet(strref key, strref english);
