#include "control/cmds.h"
#include "lang.h"

static bool findStrings(sa_string* out, hashtable fields, strref name)
{
    stvar val;
    if (!htFind(fields, strref, name, stvar, &val, HT_Borrow) || !stvarIs(&val, sarray) ||
        !stEq(saElemType(val.data.st_sarray), stType(string)))
        return false;

    *out = *(sa_string*)&val.data.st_sarray;
    return true;
}

void cmdLanguage(ControlMsg* msg, hashtable fields)
{
    sa_string keys, texts;
    if (findStrings(&keys, fields, _S"keys") && findStrings(&texts, fields, _S"texts"))
        langSet(keys, texts);
}
