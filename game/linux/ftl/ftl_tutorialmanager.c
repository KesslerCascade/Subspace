#include "ftl/tutorialmanager.h"

Symbol SYM(TutorialManager_Tutorial) = {
    SYMNAME("TutorialManager::Tutorial"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN15TutorialManager8TutorialE" }, { 0 } }
};

INITWRAP(TutorialManager_Running);
Symbol SYM(TutorialManager_Running) = {
    SYMNAME("TutorialManager::Running"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN15TutorialManager7RunningEv" }, { 0 } }
};
FuncInfo FUNCINFO(TutorialManager_Running) = { .rettype = RET_BOOL, .args = { ARG_PTR } };
