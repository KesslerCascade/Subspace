#pragma once

#include <cx/string.h>
#include "lang/langdb.h"
#include "subspace.h"

typedef struct ControlClient ControlClient;

bool langList(Subspace* ss, hashtable* out);
// Has a new user start with the language of the system, if there is a translation
void langChooseFirst(Subspace* ss);
bool langLoad(Subspace* ss, strref lang);   // UI MUST NOT BE RUNNING!
void langUnload(Subspace* ss);              // same
// Sends a game the texts that it shows by itself, those that start with game_
void langSend(Subspace* ss, ControlClient* client);

_meta_inline strref langGet(Subspace* ss, strref key)
{
    return languagedbGet(ss->lang, key, key);
}

_meta_inline strref langGetD(Subspace* ss, strref key, strref def)
{
    return languagedbGet(ss->lang, key, def);
}

_meta_inline const char* langGetC(Subspace* ss, const char* key)
{
    string* sptr = languagedb_getPtr(ss->lang, (strref)key);
    if (sptr)
        return strPC(sptr);

    return key;
}
