#include "ftl/drone.h"

Symbol SYM(Drone_blueprint_offset) = {
    SYMNAME("Drone->blueprint"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Drone", .name = "blueprint" }, { 0 } }
};

Symbol SYM(Drone_bDead_offset) = {
    SYMNAME("Drone->bDead"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Drone", .name = "bDead" }, { 0 } }
};

Symbol SYM(Drone_powered_offset) = {
    SYMNAME("Drone->powered"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Drone", .name = "powered" }, { 0 } }
};

Symbol SYM(Drone_deployed_offset) = {
    SYMNAME("Drone->deployed"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Drone", .name = "deployed" }, { 0 } }
};
