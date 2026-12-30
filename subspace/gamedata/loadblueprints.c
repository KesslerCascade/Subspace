// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "gamedata/loadblueprints.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "gamedata/blueprint.h"
#include "gamedata/gamedata.h"
#include "gamedata/loadxml.h"

// Those in later files replace those of the same name in earlier ones
static const char* blueprintFiles[] = { "/data/blueprints.xml",
                                        "/data/dlcBlueprints.xml",
                                        "/data/dlcBlueprintsOverwrite.xml" };
static const char* animationFiles[] = { "/data/animations.xml", "/data/dlcAnimations.xml" };

static const struct {
    const char* element;
    const char* type;
} blueprintTypes[] = {
    { "weaponBlueprint", "Weapon" }, { "droneBlueprint", "Drone" }, { "augBlueprint", "Augment" },
    { "systemBlueprint", "System" }, { "crewBlueprint", "Crew" },   { "shipBlueprint", "Ship" },
};

_objfactory_guaranteed LoadBlueprints* LoadBlueprints_create(Subspace* ss, GameData* data)
{
    LoadBlueprints* self;
    self = objInstCreate(LoadBlueprints);

    self->ss   = ss;
    self->data = objAcquire(data);

    objInstInit(self);
    return self;
}

static void loadBlueprint(GameData* data, strref type, XmlNode* node)
{
    strref name = xmlGetAttr(node, _S"name");
    if (strEmpty(name))
        return;

    Blueprint* bp = blueprintCreate();
    if (strEq(type, _S"Ship"))
        strDup(&bp->image, xmlGetAttr(node, _S"img"));
    for (XmlNode* el = xmlElement(node->first); el; el = xmlElement(el->next)) {
        strref tag = el->text;
        if (strEq(tag, _S"title")) {
            strDup(&bp->titleid, xmlGetAttr(el, _S"id"));
            strDup(&bp->title, gamedataElementText(el));
        } else if (strEq(tag, _S"short")) {
            strDup(&bp->shortid, xmlGetAttr(el, _S"id"));
            strDup(&bp->shorttitle, gamedataElementText(el));
        } else if (strEq(tag, _S"type")) {
            strDup(&bp->kind, gamedataElementText(el));
        } else if (strEq(tag, _S"weaponArt") || strEq(tag, _S"droneImage")) {
            strDup(&bp->image, gamedataElementText(el));
        } else if (strEq(tag, _S"cost")) {
            strToInt32(&bp->cost, gamedataElementText(el), 10, 0);
        } else if (strEq(tag, _S"maxPower")) {
            strToInt32(&bp->maxlevel, gamedataElementText(el), 10, 0);
        } else if (strEq(tag, _S"health")) {
            strToInt32(&bp->health, xmlGetAttr(el, _S"amount"), 10, 0);
        }
    }

    string key = 0;
    gamedataBlueprintKey(&key, type, name);
    withWriteLock (&data->lock) {
        htInsertC(&data->blueprints, string, key, object, &bp);
    }
    strDestroy(&key);
}

static void loadBlueprints(GameData* data, hashtable* sheets, XmlNode* node)
{
    for (int i = 0; i < sizeof(blueprintTypes) / sizeof(blueprintTypes[0]); i++) {
        if (strEq(node->text, (strref)blueprintTypes[i].element)) {
            loadBlueprint(data, (strref)blueprintTypes[i].type, node);
            break;
        }
    }
}

static int32 numAttribute(XmlNode* node, strref name)
{
    int32 ret = 0;
    strToInt32(&ret, xmlGetAttr(node, name), 10, 0);
    return ret;
}

static void loadAnimation(GameData* data, hashtable* sheets, XmlNode* node)
{
    AnimSheet* sheet = NULL;
    strref name      = xmlGetAttr(node, _S"name");
    strref tag       = node->text;

    if (strEq(tag, _S"animSheet")) {
        sheet = animsheetCreate();
        strDup(&sheet->path, gamedataElementText(node));
        sheet->height      = numAttribute(node, _S"h");
        sheet->framewidth  = numAttribute(node, _S"fw");
        sheet->frameheight = numAttribute(node, _S"fh");
        htInsertC(sheets, strref, name, object, &sheet);
        return;
    }

    bool weapon = strEq(tag, _S"weaponAnim");
    if (!weapon && !strEq(tag, _S"anim"))
        return;

    int32 column = 0, row = 0, charged = 0;
    for (XmlNode* el = xmlElement(node->first); el; el = xmlElement(el->next)) {
        tag = el->text;
        if (strEq(tag, _S"sheet")) {
            // Some names are used twice. The one that counts is the last before the animation
            htFind(*sheets, strref, gamedataElementText(el), object, &sheet, HT_Borrow);
        } else if (strEq(tag, _S"desc")) {
            column = numAttribute(el, _S"x");
            row    = numAttribute(el, _S"y");
        } else if (strEq(tag, _S"chargedFrame")) {
            strToInt32(&charged, gamedataElementText(el), 10, 0);
        }
    }
    if (!sheet)
        return;

    AnimFrame* frame = animframeCreate(sheet);
    frame->column    = column + charged;
    frame->row       = row;

    string key = 0;
    gamedataBlueprintKey(&key, weapon ? _S"weaponAnim" : _S"anim", name);
    withWriteLock (&data->lock) {
        htInsertC(&data->animframes, string, key, object, &frame);
    }
    strDestroy(&key);
}

typedef void (*loadNode)(GameData* data, hashtable* sheets, XmlNode* node);

static void loadFile(GameData* data, hashtable* sheets, strref fname, loadNode load)
{
    if (!vfsExist(data->ftldat, fname))
        return;

    XmlNode* root = gamedataLoadXml(data->ftldat, fname);
    if (!root)
        return;

    for (XmlNode* node = xmlElement(root->first); node; node = xmlElement(node->next)) {
        load(data, sheets, node);
    }
    xmlFree(&root);
}

uint32 LoadBlueprints_run(_In_ LoadBlueprints* self, _In_ TaskQueue* tq, _In_ TQWorker* worker,
                          _Inout_ TaskControl* tcon)
{
    for (int i = 0; i < sizeof(blueprintFiles) / sizeof(blueprintFiles[0]); i++)
        loadFile(self->data, NULL, (strref)blueprintFiles[i], loadBlueprints);

    hashtable sheets = 0;
    htInit(&sheets, string, object, 16);
    for (int i = 0; i < sizeof(animationFiles) / sizeof(animationFiles[0]); i++)
        loadFile(self->data, &sheets, (strref)animationFiles[i], loadAnimation);
    htDestroy(&sheets);

    // The game's texts are enough for most of the program, so this never fails
    return TASK_Result_Success;
}

void LoadBlueprints_destroy(_In_ LoadBlueprints* self)
{
    // Autogen begins -----
    objRelease(&self->data);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "gamedata/loadblueprints.auto.inc"
// clang-format on
// Autogen ends -------
