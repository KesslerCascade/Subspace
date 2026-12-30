#include "ftl/starmap.h"

Symbol SYM(StarMap_currentSector_offset) = {
    SYMNAME("StarMap->currentSector"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "StarMap", .name = "currentSector" }, { 0 } }
};

Symbol SYM(StarMap_bSecretSector_offset) = {
    SYMNAME("StarMap->bSecretSector"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "StarMap", .name = "bSecretSector" }, { 0 } }
};

Symbol SYM(Sector_description_type_offset) = {
    SYMNAME("Sector->description.type"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "Sector", .name = "description.type" }, { 0 } }
};

Symbol SYM(Sector_description_shortName_offset) = {
    SYMNAME("Sector->description.shortName"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "Sector",
                .name = "description.shortName" },
             { 0 } }
};

Symbol SYM(StarMap_GenerateSectorMap) = {
    SYMNAME("StarMap::GenerateSectorMap"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap17GenerateSectorMapEv" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_GenerateSectorMap) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(StarMap_GenerateMap) = {
    SYMNAME("StarMap::GenerateMap"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap11GenerateMapEbb" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_GenerateMap) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_INT, ARG_INT }
};

Symbol SYM(StarMap_sectorMapSeed_offset) = {
    SYMNAME("StarMap->sectorMapSeed"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "StarMap", .name = "sectorMapSeed" }, { 0 } }
};

Symbol SYM(StarMap_currentSectorSeed_offset) = {
    SYMNAME("StarMap->currentSectorSeed"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "StarMap", .name = "currentSectorSeed" }, { 0 } }
};

Symbol SYM(StarMap_worldLevel_offset) = {
    SYMNAME("StarMap->worldLevel"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "StarMap", .name = "worldLevel" }, { 0 } }
};

INITWRAP(StarMap_CheckGameOver);
Symbol SYM(StarMap_CheckGameOver) = {
    SYMNAME("StarMap::CheckGameOver"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap13CheckGameOverEv" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_CheckGameOver) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

Symbol SYM(StarMap_UpdateDangerZone) = {
    SYMNAME("StarMap::UpdateDangerZone"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap16UpdateDangerZoneEv" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_UpdateDangerZone) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(StarMap_waiting_running_offset) = {
    SYMNAME("StarMap->waiting.running"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "StarMap", .name = "waiting.running" }, { 0 } }
};

Symbol SYM(StarMap_TurnIntoFleetLocation) = {
    SYMNAME("StarMap::TurnIntoFleetLocation"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN7StarMap21TurnIntoFleetLocationEP8Location" },
             { 0 } }
};
FuncInfo FUNCINFO(StarMap_TurnIntoFleetLocation) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(StarMap_AddQuest) = {
    SYMNAME("StarMap::AddQuest"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap8AddQuestESsb" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_AddQuest) = {
    .rettype = RET_BOOL,
    .args    = { ARG_PTR, ARG_PTR, ARG_INT }
};

Symbol SYM(StarMap_locations_offset) = {
    SYMNAME("StarMap->locations"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "StarMap", .name = "locations" }, { 0 } }
};

Symbol SYM(StarMap_AdvanceWorldLevel) = {
    SYMNAME("StarMap::AdvanceWorldLevel"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap17AdvanceWorldLevelEv" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_AdvanceWorldLevel) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(StarMap_DeleteMap) = {
    SYMNAME("StarMap::DeleteMap"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap9DeleteMapEv" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_DeleteMap) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(StarMap_GenerateEvents) = {
    SYMNAME("StarMap::GenerateEvents"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN7StarMap14GenerateEventsEb" }, { 0 } }
};
FuncInfo FUNCINFO(StarMap_GenerateEvents) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_INT } };
