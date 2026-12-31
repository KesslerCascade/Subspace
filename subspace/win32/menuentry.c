#include "menuentry.h"

// the setup program makes the entry in the Start menu
MenuEntry menuEntryState(Subspace* ss)
{
    unused_noeval(ss);
    return MENU_Unavailable;
}

bool menuEntrySet(Subspace* ss, bool show)
{
    unused_noeval(ss);
    unused_noeval(show);
    return false;
}

bool menuEntryAsk(Subspace* ss)
{
    unused_noeval(ss);
    return false;
}
