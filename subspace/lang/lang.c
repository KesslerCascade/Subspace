#include "lang.h"
#include <cx/container/foreach.h>
#include <cx/serialize/jsonparse.h>
#include "control/controlclient.h"
#include "gamemgr/gamemgr.h"

#define GAMETEXT_PREFIX _S"game_"

static void langParseCB(_In_ JSONParseEvent* ev, _Inout_opt_ void* userdata)
{
    hashtable* tgt = (hashtable*)userdata;

    if (ev->etype != JSON_String || ev->ctx->ctype != JSON_Object)
        return;

    htInsert(tgt, string, ev->ctx->cdata.curKey, string, ev->edata.strData);
}

static void langPath(string* out, strref lang)
{
    pathJoin(out, LANGDIR_FILENAME, lang);
    pathSetExt(out, *out, _S"json");
}

static bool langExists(Subspace* ss, strref lang)
{
    string filename = 0;
    langPath(&filename, lang);
    bool ret = vfsExist(ss->fs, filename);
    strDestroy(&filename);
    return ret;
}

bool langList(Subspace* ss, hashtable* out)
{
    bool ret = false;
    hashtable all;
    htInit(&all, string, string, 16);

    VFSFile* lf = vfsOpen(ss->fs, LANGLIST_FILENAME, FS_Read);
    if (!lf) {
        htDestroy(&all);
        return false;
    }

    StreamBuffer* jsbuf = sbufCreate(4096);
    if (sbufFilePRegisterPull(jsbuf, lf, false) && jsonParse(jsbuf, langParseCB, &all))
        ret = true;

    // a release leaves out the languages that are only for testing
    foreach (hashtable, hti, all) {
        if (langExists(ss, htiKey(strref, hti)))
            htInsert(out, strref, htiKey(strref, hti), strref, htiVal(strref, hti));
    }

    fileClose(&lf);
    sbufRelease(&jsbuf);
    htDestroy(&all);
    return ret;
}

void langChooseFirst(Subspace* ss)
{
    string lang = 0, exe = 0;
    if (!ssdStringOut(ss->settings, _S"ui/lang", &lang) &&
        !ssdStringOut(ss->settings, _S"ftl/exe", &exe)) {
        systemLanguage(&lang);
        strLower(&lang);

        // that of the country, or else the language alone
        int32 dash = strFind(lang, 0, _S"-");
        if (!strEmpty(lang) && !langExists(ss, lang) && dash > 0)
            strSubStr(&lang, lang, 0, dash);
        if (!strEmpty(lang) && langExists(ss, lang))
            ssdSet(ss->settings, _S"ui/lang", true, stvar(string, lang));
    }
    strDestroy(&lang);
    strDestroy(&exe);
}

static bool langLoadOne(Subspace* ss, LanguageDB* db, strref lang, bool fallback)
{
    bool ret = false;

    string filename = 0;
    langPath(&filename, lang);
    VFSFile* lf = vfsOpen(ss->fs, filename, FS_Read);
    if (!lf) {
        logFmt(Error, _S"Could not open language file ${string}", stvar(string, filename));
        strDestroy(&filename);
        return false;
    }

    StreamBuffer* jsbuf = sbufCreate(4096);
    if (sbufFilePRegisterPull(jsbuf, lf, false) && languagedbLoad(db, jsbuf, fallback)) {
        ret = true;
    } else {
        logFmt(Error, _S"Parse error reading language file ${string}", stvar(string, filename));
    }

    fileClose(&lf);
    sbufRelease(&jsbuf);
    strDestroy(&filename);
    return ret;
}

void langSend(Subspace* ss, ControlClient* client)
{
    hashtable all;
    sa_string keys, texts;
    htInit(&all, string, string, 16);
    saInit(&keys, string, 16);
    saInit(&texts, string, 16);

    // It is locked until the message is in the queue, so that a language that was chosen meanwhile
    // comes after it
    withReadLock (&ss->lock) {
        // while the UI restarts there is none, and all games get the next one
        if (ss->lang) {
            languagedbGetAll(ss->lang, &all, GAMETEXT_PREFIX);
            foreach (hashtable, hti, all) {
                saPush(&keys, strref, htiKey(strref, hti));
                saPush(&texts, strref, htiVal(strref, hti));
            }

            ControlMsg* msg = controlMsgCreate(_S"Language");
            cfieldSet(msg, _S"keys", sarray, keys);
            cfieldSet(msg, _S"texts", sarray, texts);
            cclientQueue(client, msg);
        }
    }

    saDestroy(&keys);
    saDestroy(&texts);
    htDestroy(&all);
}

static void langSendAll(Subspace* ss)
{
    withReadLock (&ss->gmgr->gmgrlock) {
        foreach (hashtable, hti, ss->gmgr->insts) {
            GameInst* inst        = (GameInst*)htiVal(object, hti);
            ControlClient* client = objAcquireFromWeak(ControlClient, inst->client);
            if (client && inst->mode == LAUNCH_PLAY)
                langSend(ss, client);
            objRelease(&client);
        }
    }
}

bool langLoad(Subspace* ss, strref lang)
{
    bool ret = false;

    langUnload(ss);
    LanguageDB* db = languagedbCreate();

    ret = langLoadOne(ss, db, lang, false);

    if (ret)
        strDup(&ss->langid, lang);

    // use English as a fallback database for missing translations, or if the language is gone
    if (!strEq(lang, _S"en-us") && langLoadOne(ss, db, _S"en-us", true) && !ret) {
        strDup(&ss->langid, _S"en-us");
        ret = true;
    }

    withWriteLock (&ss->lock) {
        ss->lang = db;
    }
    langSendAll(ss);

    return ret;
}

void langUnload(Subspace* ss)
{
    withWriteLock (&ss->lock) {
        objRelease(&ss->lang);
    }
    strDestroy(&ss->langid);
}
