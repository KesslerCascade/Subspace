#include "ftl/bossship.h"

Symbol SYM(BossShip_currentStage_offset) = {
    SYMNAME("BossShip->currentStage"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "BossShip", .name = "currentStage" }, { 0 } }
};
