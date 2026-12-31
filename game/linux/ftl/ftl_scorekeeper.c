#include "ftl/scorekeeper.h"

Symbol SYM(ScoreKeeper_Keeper) = {
    SYMNAME("ScoreKeeper::Keeper"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ScoreKeeper6KeeperE" }, { 0 } }
};

Symbol SYM(ScoreKeeper_Save) = {
    SYMNAME("ScoreKeeper::Save"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ScoreKeeper4SaveEb" }, { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_Save) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_INT } };

Symbol SYM(ScoreKeeper_SetVictory) = {
    SYMNAME("ScoreKeeper::SetVictory"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ScoreKeeper10SetVictoryEb" }, { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_SetVictory) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_INT } };

Symbol SYM(ScoreKeeper_AddDefeatedShips) = {
    SYMNAME("ScoreKeeper::AddDefeatedShips"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ScoreKeeper16AddDefeatedShipsEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_AddDefeatedShips) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ScoreKeeper_AddCrew) = {
    SYMNAME("ScoreKeeper::AddCrew"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ScoreKeeper7AddCrewEv" }, { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_AddCrew) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ScoreKeeper_AddExploredLocations) = {
    SYMNAME("ScoreKeeper::AddExploredLocations"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ScoreKeeper20AddExploredLocationsEv" },
             { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_AddExploredLocations) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(ScoreKeeper_AddScrapCollected) = {
    SYMNAME("ScoreKeeper::AddScrapCollected"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN11ScoreKeeper17AddScrapCollectedEi" },
             { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_AddScrapCollected) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT }
};

Symbol SYM(ScoreKeeper_UnlockShip) = {
    SYMNAME("ScoreKeeper::UnlockShip"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ScoreKeeper10UnlockShipEiibb" }, { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_UnlockShip) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_INT, ARG_INT, ARG_INT }
};

Symbol SYM(ScoreKeeper_CheckCrystalUnlock) = {
    SYMNAME("ScoreKeeper::CheckCrystalUnlock"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN11ScoreKeeper18CheckCrystalUnlockEv" }, { 0 } }
};
FuncInfo FUNCINFO(ScoreKeeper_CheckCrystalUnlock) = { .rettype = RET_VOID, .args = { ARG_PTR } };
