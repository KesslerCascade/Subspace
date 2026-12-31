#include "ftl/location.h"
#include "ftl/worldmanager.h"

Symbol SYM(WorldManager_StartGame) = {
    SYMNAME("WorldManager::StartGame"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WorldManager9StartGameEP11ShipManager" },
             { 0 } }
};

INITWRAP(WorldManager_LoadGame);
Symbol SYM(WorldManager_LoadGame) = {
    SYMNAME("WorldManager::LoadGame"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12WorldManager8LoadGameESs" }, { 0 } }
};
FuncInfo FUNCINFO(WorldManager_LoadGame) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_PTR } };

Symbol SYM(WorldManager_CreateShip) = {
    SYMNAME("WorldManager::CreateShip"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WorldManager10CreateShipE9ShipEventb" },
             { 0 } }
};
FuncInfo FUNCINFO(WorldManager_CreateShip) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_PTR, ARG_INT }
};

Symbol SYM(ShipEvent_name_offset) = {
    SYMNAME("ShipEvent->name"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "ShipEvent", .name = "name" }, { 0 } }
};

Symbol SYM(WorldManager_bossShip_offset) = {
    SYMNAME("WorldManager->bossShip"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "WorldManager", .name = "bossShip" }, { 0 } }
};

Symbol SYM(WorldManager_starMap_offset) = {
    SYMNAME("WorldManager->starMap"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "WorldManager", .name = "starMap" }, { 0 } }
};

Symbol SYM(WorldManager_starMap_worldLevel_offset) = {
    SYMNAME("WorldManager->starMap.worldLevel"),
    .find = { { .type = SYMBOL_FIND_MEMBER,
                .cls = "WorldManager",
                .name = "starMap.worldLevel" },
             { 0 } }
};

Symbol SYM(WorldManager_CreateNewGame) = {
    SYMNAME("WorldManager::CreateNewGame"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12WorldManager13CreateNewGameEv" }, { 0 } }
};
FuncInfo FUNCINFO(WorldManager_CreateNewGame) = { .rettype = RET_VOID, .args = { ARG_PTR } };

INITWRAP(WorldManager_ClearLocation);
Symbol SYM(WorldManager_ClearLocation) = {
    SYMNAME("WorldManager::ClearLocation"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12WorldManager13ClearLocationEv" }, { 0 } }
};
FuncInfo FUNCINFO(WorldManager_ClearLocation) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(WorldManager_CreateLocation) = {
    SYMNAME("WorldManager::CreateLocation"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WorldManager14CreateLocationEP8Location" },
             { 0 } }
};
FuncInfo FUNCINFO(WorldManager_CreateLocation) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(WorldManager_playerShip_offset) = {
    SYMNAME("WorldManager->playerShip"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "WorldManager", .name = "playerShip" }, { 0 } }
};

INITWRAP(WorldManager_SaveGame);
Symbol SYM(WorldManager_SaveGame) = {
    SYMNAME("WorldManager::SaveGame"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12WorldManager8SaveGameEv" }, { 0 } }
};
FuncInfo FUNCINFO(WorldManager_SaveGame) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(WorldManager_PrepareAutoSave) = {
    SYMNAME("WorldManager::PrepareAutoSave"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WorldManager15PrepareAutoSaveEv" },
             { 0 } }
};
FuncInfo FUNCINFO(WorldManager_PrepareAutoSave) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(WorldManager_OnLoop) = {
    SYMNAME("WorldManager::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN12WorldManager6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(WorldManager_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(WorldManager_CheckForNewLocation) = {
    SYMNAME("WorldManager::CheckForNewLocation"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WorldManager19CheckForNewLocationEb" },
             { 0 } }
};
FuncInfo FUNCINFO(WorldManager_CheckForNewLocation) = {
    .rettype = RET_BOOL,
    .args    = { ARG_PTR, ARG_INT }
};

Symbol SYM(WorldManager_ModifyResources) = {
    SYMNAME("WorldManager::ModifyResources"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WorldManager15ModifyResourcesEP13LocationEvent" },
             { 0 } }
};
FuncInfo FUNCINFO(WorldManager_ModifyResources) = {
    .rettype = RET_PTR,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(WorldManager_UpdateLocation) = {
    SYMNAME("WorldManager::UpdateLocation"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN12WorldManager14UpdateLocationEP13LocationEvent" },
             { 0 } }
};
FuncInfo FUNCINFO(WorldManager_UpdateLocation) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_PTR }
};

Symbol SYM(WorldManager_space_offset) = {
    SYMNAME("WorldManager->space"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "WorldManager", .name = "space" }, { 0 } }
};
