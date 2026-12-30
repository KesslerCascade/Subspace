#include "ftl/gameover.h"

Symbol SYM(GameOver_SetVictory) = {
    SYMNAME("GameOver::SetVictory"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN8GameOver10SetVictoryEbSsSt6vectorISsSaISsEE" },
             { 0 } }
};
FuncInfo FUNCINFO(GameOver_SetVictory) = {
    .rettype = RET_VOID,
    .args    = { ARG_PTR, ARG_INT, ARG_PTR, ARG_PTR }
};

Symbol SYM(GameOver_OnLoop) = {
    SYMNAME("GameOver::OnLoop"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN8GameOver6OnLoopEv" }, { 0 } }
};
FuncInfo FUNCINFO(GameOver_OnLoop) = { .rettype = RET_VOID, .args = { ARG_PTR } };

Symbol SYM(GameOver_bVictory_offset) = {
    SYMNAME("GameOver->bVictory"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "GameOver", .name = "bVictory" }, { 0 } }
};

Symbol SYM(GameOver_bShowingCredits_offset) = {
    SYMNAME("GameOver->bShowingCredits"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "GameOver", .name = "bShowingCredits" }, { 0 } }
};

Symbol SYM(GameOver_credits_offset) = {
    SYMNAME("GameOver->credits"),
    .find = { { .type = SYMBOL_FIND_MEMBER, .cls = "GameOver", .name = "credits" }, { 0 } }
};
