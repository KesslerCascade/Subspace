// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "gamedata/loadtext.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "gamedata/loadxml.h"

_objfactory_guaranteed LoadText* LoadText_Create(Subspace* ss, GameData* data)
{
    LoadText* self;
    self = objInstCreate(LoadText);

    self->ss = ss;
    self->data = objAcquire(data);

    objInstInit(self);
    return self;
}

static void loadTextSingle(GameData* data, strref fname)
{
    XmlNode* root = gamedataLoadXml(data->ftldat, fname);
    if (!root)
        return;

    for (XmlNode* node = xmlElement(root->first); node; node = xmlElement(node->next)) {
        if (!strEq(node->text, _S"text"))
            continue;

        strref name = xmlGetAttr(node, _S"name");
        strref text = gamedataElementText(node);
        if (name && text)
            htInsert(&data->text, strref, name, strref, text);
    }

    xmlFree(&root);
}

uint32 LoadText_run(_In_ LoadText* self, _In_ TaskQueue* tq, _In_ TQWorker* worker, _Inout_ TaskControl* tcon)
{
    string fname = 0;

    // scan all of the base (English) text files first
    foreach(vfssearch, si, self->data->ftldat, _S"/data", _S"text_*.xml", FS_File, false)
    {
        pathJoin(&fname, _S"/data", si.name);
        loadTextSingle(self->data, fname);
    }

    // see if there is an XML for the UI language that is selected
    string lang = 0;
    ssdStringOutD(self->ss->settings, _S"ui/lang", &lang, _S"en-us");
    strNConcat(&fname, _S"/data/text-", lang, _S".xml");
    if (vfsExist(self->data->ftldat, fname))
        loadTextSingle(self->data, fname);
    strDestroy(&lang);

    strDestroy(&fname);

    // Never fails: what waits for the game's data can do without some of its texts
    return TASK_Result_Success;
}

void LoadText_destroy(_In_ LoadText* self)
{
    // Autogen begins -----
    objRelease(&self->data);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "gamedata/loadtext.auto.inc"
// clang-format on
// Autogen ends -------
