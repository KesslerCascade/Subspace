#include "ftl/spacemanager.h"

Symbol SYM(SpaceManager_sunLevel_offset) = {
    SYMNAME("SpaceManager->sunLevel"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "SpaceManager", .name = "sunLevel" }, { 0 } }
};

Symbol SYM(SpaceManager_pulsarLevel_offset) = {
    SYMNAME("SpaceManager->pulsarLevel"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "SpaceManager", .name = "pulsarLevel" }, { 0 } }
};

Symbol SYM(SpaceManager_bPDS_offset) = {
    SYMNAME("SpaceManager->bPDS"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "SpaceManager", .name = "bPDS" }, { 0 } }
};

Symbol SYM(SpaceManager_asteroidGenerator_bRunning_offset) = {
    SYMNAME("SpaceManager->asteroidGenerator.bRunning"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "SpaceManager",
                .name = "asteroidGenerator.bRunning" },
             { 0 } }
};

Symbol SYM(SpaceManager_bNebula_offset) = {
    SYMNAME("SpaceManager->bNebula"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "SpaceManager", .name = "bNebula" }, { 0 } }
};

Symbol SYM(SpaceManager_bStorm_offset) = {
    SYMNAME("SpaceManager->bStorm"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "SpaceManager", .name = "bStorm" }, { 0 } }
};
