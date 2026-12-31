#include "ftl/animationtracker.h"

Symbol SYM(AnimationTracker_running_offset) = {
    SYMNAME("AnimationTracker->running"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "AnimationTracker", .name = "running" }, { 0 } }
};
