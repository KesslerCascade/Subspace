// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "lang/langdb.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <cx/container/foreach.h>
#include <cx/serialize/jsonparse.h>

_objfactory_guaranteed LanguageDB* LanguageDB_create()
{
    LanguageDB* self;
    self = objInstCreate(LanguageDB);
    objInstInit(self);
    return self;
}

_objinit_guaranteed bool LanguageDB_init(_In_ LanguageDB* self)
{
    // Autogen begins -----
    htInit(&self->primary, string, string, 16);
    htInit(&self->fallback, string, string, 16);
    return true;
    // Autogen ends -------
}

static void langParseCB(_In_ JSONParseEvent *ev, _Inout_opt_ void *userdata)
{
    hashtable* tgt = (hashtable*)userdata;

    if (ev->etype != JSON_String || ev->ctx->ctype != JSON_Object)
        return;

    htInsert(tgt, string, ev->ctx->cdata.curKey, string, ev->edata.strData);
}

bool LanguageDB_load(_In_ LanguageDB* self, StreamBuffer* sb, bool fallback)
{
    return jsonParse(sb, langParseCB, fallback ? &self->fallback : &self->primary);
}

strref LanguageDB_get(_In_ LanguageDB* self, _In_opt_ strref key, _In_opt_ strref def)
{
    htelem elem;

    elem = htFind(self->primary, strref, key, none, NULL);
    if (elem)
        return hteVal(self->primary, strref, elem);

    elem = htFind(self->fallback, strref, key, none, NULL);
    if (elem)
        return hteVal(self->fallback, strref, elem);

    return def;
}

static void addAll(hashtable* out, hashtable texts, strref prefix)
{
    foreach (hashtable, hti, texts) {
        if (strBeginsWith(htiKey(strref, hti), prefix))
            htInsert(out, strref, htiKey(strref, hti), strref, htiVal(strref, hti));
    }
}

void LanguageDB_getAll(_In_ LanguageDB* self, _Inout_ hashtable* out, _In_opt_ strref prefix)
{
    addAll(out, self->fallback, prefix);
    addAll(out, self->primary, prefix);
}

string* LanguageDB__getPtr(_In_ LanguageDB* self, _In_opt_ strref key)
{
    htelem elem;

    elem = htFind(self->primary, strref, key, none, NULL);
    if (elem)
        return hteValPtr(self->primary, string, elem);

    elem = htFind(self->fallback, strref, key, none, NULL);
    if (elem)
        return hteValPtr(self->fallback, string, elem);

    return NULL;
}

void LanguageDB_destroy(_In_ LanguageDB* self)
{
    // Autogen begins -----
    htDestroy(&self->primary);
    htDestroy(&self->fallback);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "lang/langdb.auto.inc"
// clang-format on
// Autogen ends -------
