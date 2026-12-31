#include "savefiles.h"

#include <cx/xalloc.h>

#include "control/controlclient.h"
#include "ftl/filehelper.h"
#include "osdep.h"

#define MAX_SAVEPATH 1024

static void addPath(ControlMsg* msg, strref name, basic_string* path)
{
    char* full = xaAlloc(MAX_SAVEPATH);
    if (osAbsolutePathUTF8(path->buf, full, MAX_SAVEPATH))
        cfieldSet(msg, name, strref, (strref)full);
    xaFree(full);
}

void saveFilesSend(bool menu)
{
    if (!controlClientConnected())
        return;

    ControlMsg* msg = controlMsgCreate(_S"SaveFiles");
    cfieldSet(msg, _S"menu", bool, menu);

    basic_string path;
    basic_string_reset(&path);
    saveFilePath(&path);
    addPath(msg, _S"save", &path);
    basic_string_destroy(&path);

    basic_string_reset(&path);
    subspace_FileHelper_getUserFolder(&path);
    addPath(msg, _S"folder", &path);
    basic_string_destroy(&path);

    controlClientQueue(msg);
}
