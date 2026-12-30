#include <cx/format.h>
#include <cx/string.h>
#include "run/runinfo.h"
#include "subspace.h"

void spointFormat(string* out, int64 spoint)
{
    strFromInt32(out, SPOINT_NUM(spoint), 10);
    int32 extra = SPOINT_EXTRA(spoint);

    if (extra > 0) {
        int len     = strLen(*out);
        char suffix = '\0';

        char* buf = strBuffer(out, len + 1);
        if (extra <= 26)
            suffix = 'a' + extra - 1;
        else if (extra <= 52)
            suffix = 'A' + extra - 27;
        // otherwise... uh I dunno

        buf[len] = suffix;
    }
}

void seedFormat(string* out, int32 seed, bool stable)
{
    strFormat(out, stable ? _S"S-${int}" : _S"${int}", stvar(int32, seed));
}

bool seedParse(int32* seed, bool* stable, strref text)
{
    string num = 0;
    bool ret   = false;

    strTrim(&num, text, NULL);
    *stable = strBeginsWithi(num, _S"S");
    if (*stable)
        strSubStr(&num, num, strGetChar(num, 1) == '-' ? 2 : 1, strEnd);

    // no signs
    uint8 first = strGetChar(num, 0);
    if (first >= '0' && first <= '9')
        ret = strToInt32(seed, num, 10, STRNUM_NoTrailing) && *seed > 0;

    strDestroy(&num);
    return ret;
}
