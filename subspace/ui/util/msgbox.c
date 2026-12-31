#include "msgbox.h"
#include "lang/lang.h"

int32 msgBox(Subspace* ss, const CxUiMessageBoxDesc* desc)
{
    CxUiMessageBoxDesc d = *desc;

    switch (desc->buttons) {
    case CXUI_MB_Ok:
        d.custom[0]    = langGet(ss, _S"ok");
        d.cancelButton = 1;
        break;
    case CXUI_MB_OkCancel:
        d.custom[0]    = langGet(ss, _S"ok");
        d.custom[1]    = langGet(ss, _S"cancel");
        d.cancelButton = 2;
        break;
    case CXUI_MB_YesNo:
        d.custom[0] = langGet(ss, _S"yes");
        d.custom[1] = langGet(ss, _S"no");
        break;
    case CXUI_MB_YesNoCancel:
        d.custom[0]    = langGet(ss, _S"yes");
        d.custom[1]    = langGet(ss, _S"no");
        d.custom[2]    = langGet(ss, _S"cancel");
        d.cancelButton = 3;
        break;
    }

    d.buttons = CXUI_MB_Custom;
    return cxuiMessageBox(&d);
}
