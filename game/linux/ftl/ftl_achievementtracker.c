#include "ftl/achievementtracker.h"

Symbol SYM(AchievementTracker_OnLoop) = {
    SYMNAME("AchievementTracker::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN18AchievementTracker6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(AchievementTracker_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(AchievementTracker_SetAchievement) = {
    SYMNAME("AchievementTracker::SetAchievement"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN18AchievementTracker14SetAchievementESsbb" },
             { 0 } }
};
FuncInfo FUNCINFO(AchievementTracker_SetAchievement) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR, ARG_INT, ARG_INT }
};

Symbol SYM(AchievementTracker_achievementPopup_offset) = {
    SYMNAME("AchievementTracker->achievementPopup"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "AchievementTracker",
                .name = "achievementPopup" },
             { 0 } }
};
