#include "lang.h"

static hashtable langtexts;

void langSet(sa_string keys, sa_string texts)
{
    htDestroy(&langtexts);
    htInit(&langtexts, string, string, 16);
    for (int32 i = 0; i < saSize(keys) && i < saSize(texts); i++) {
        htInsert(&langtexts, string, keys.a[i], string, texts.a[i]);
    }
}

strref langGet(strref key, strref english)
{
    htelem elem = langtexts ? htFind(langtexts, strref, key, none, NULL) : 0;
    return elem ? hteVal(langtexts, strref, elem) : english;
}
