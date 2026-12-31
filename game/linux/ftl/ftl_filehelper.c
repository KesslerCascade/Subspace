#include "ftl/filehelper.h"

INITWRAP(FileHelper_getUserFolder);
Symbol SYM(FileHelper_getUserFolder) = {
    SYMNAME("FileHelper::getUserFolder"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10FileHelper13getUserFolderEv" }, { 0 } }
};
FuncInfo FUNCINFO(FileHelper_getUserFolder) = { .rettype = RET_PTR, .args = { ARG_RET } };

INITWRAP(FileHelper_getSaveFile);
Symbol SYM(FileHelper_getSaveFile) = {
    SYMNAME("FileHelper::getSaveFile"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10FileHelper11getSaveFileEv" }, { 0 } }
};
FuncInfo FUNCINFO(FileHelper_getSaveFile) = { .rettype = RET_PTR, .args = { ARG_RET } };

INITWRAP(FileHelper_deleteAllSaveFiles);
Symbol SYM(FileHelper_deleteAllSaveFiles) = {
    SYMNAME("FileHelper::deleteAllSaveFiles"),
    .find = { { .type = SYMBOL_FIND_EXPORT,
                .name = "_ZN10FileHelper18deleteAllSaveFilesEv" },
             { 0 } }
};
FuncInfo FUNCINFO(FileHelper_deleteAllSaveFiles) = { .rettype = RET_VOID };

INITWRAP(FileHelper_fileExists);
Symbol SYM(FileHelper_fileExists) = {
    SYMNAME("FileHelper::fileExists"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10FileHelper10fileExistsERKSs" }, { 0 } }
};
FuncInfo FUNCINFO(FileHelper_fileExists) = { .rettype = RET_BOOL, .args = { ARG_PTR } };

INITWRAP(FileHelper_deleteFile);
Symbol SYM(FileHelper_deleteFile) = {
    SYMNAME("FileHelper::deleteFile"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10FileHelper10deleteFileERKSs" }, { 0 } }
};
FuncInfo FUNCINFO(FileHelper_deleteFile) = { .rettype = RET_VOID, .args = { ARG_PTR } };

INITWRAP(FileHelper_renameFile);
Symbol SYM(FileHelper_renameFile) = {
    SYMNAME("FileHelper::renameFile"),
    .find = { { .type = SYMBOL_FIND_EXPORT, .name = "_ZN10FileHelper10renameFileERKSsS1_" }, { 0 } }
};
FuncInfo FUNCINFO(FileHelper_renameFile) = { .rettype = RET_VOID, .args = { ARG_PTR, ARG_PTR } };
