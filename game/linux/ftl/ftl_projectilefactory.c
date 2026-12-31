#include "ftl/projectilefactory.h"

Symbol SYM(ProjectileFactory_blueprint_offset) = {
    SYMNAME("ProjectileFactory->blueprint"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ProjectileFactory",
                .name = "blueprint" },
             { 0 } }
};

INITWRAP(ProjectileFactory_Update);
Symbol SYM(ProjectileFactory_Update) = {
    SYMNAME("ProjectileFactory::Update"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN17ProjectileFactory6UpdateEv" }, { 0 } }
};
FuncInfo FUNCINFO(ProjectileFactory_Update) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ProjectileFactory_powered_offset) = {
    SYMNAME("ProjectileFactory->powered"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ProjectileFactory", .name = "powered" }, { 0 } }
};

Symbol SYM(ProjectileFactory_requiredPower_offset) = {
    SYMNAME("ProjectileFactory->requiredPower"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ProjectileFactory",
                .name = "requiredPower" },
             { 0 } }
};

Symbol SYM(ProjectileFactory_iBonusPower_offset) = {
    SYMNAME("ProjectileFactory->iBonusPower"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ProjectileFactory",
                .name = "iBonusPower" },
             { 0 } }
};

Symbol SYM(ProjectileFactory_chargeLevel_offset) = {
    SYMNAME("ProjectileFactory->chargeLevel"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ProjectileFactory",
                .name = "chargeLevel" },
             { 0 } }
};

Symbol SYM(ProjectileFactory_targets_offset) = {
    SYMNAME("ProjectileFactory->targets"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ProjectileFactory", .name = "targets" }, { 0 } }
};

Symbol SYM(ProjectileFactory_lastTargets_offset) = {
    SYMNAME("ProjectileFactory->lastTargets"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ProjectileFactory",
                .name = "lastTargets" },
             { 0 } }
};

Symbol SYM(ProjectileFactory_fireWhenReady_offset) = {
    SYMNAME("ProjectileFactory->fireWhenReady"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ProjectileFactory",
                .name = "fireWhenReady" },
             { 0 } }
};

Symbol SYM(ProjectileFactory_queuedProjectiles_offset) = {
    SYMNAME("ProjectileFactory->queuedProjectiles"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "ProjectileFactory",
                .name = "queuedProjectiles" },
             { 0 } }
};
