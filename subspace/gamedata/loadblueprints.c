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
#include <cxml/cxml.h>
#include "gamedata/blueprint.h"
#include "gamedata/gamedata.h"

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

static strref attribute(cxml_element_node* node, const char* name)
{
    cxml_attr_node* attr = node->attributes ? cxml_table_get(node->attributes, name) : NULL;
    return attr ? (strref)cxml_string_as_raw(&attr->value) : NULL;
}

static strref elementText(cxml_element_node* node)
{
    cxml_for_each(child, &node->children)
    {
        if (_cxml_get_node_type(child) == CXML_TEXT_NODE)
            return (strref)cxml_string_as_raw(&((cxml_text_node*)child)->value);
    }
    return NULL;
}

static void loadBlueprint(GameData* data, strref type, cxml_element_node* node)
{
    strref name = attribute(node, "name");
    if (strEmpty(name))
        return;

    Blueprint* bp = blueprintCreate();
    if (strEq(type, _S"Ship"))
        strDup(&bp->image, attribute(node, "img"));
    cxml_for_each(child, &node->children)
    {
        if (_cxml_get_node_type(child) != CXML_ELEM_NODE)
            continue;

        cxml_element_node* el = (cxml_element_node*)child;
        cxml_string* tag      = &el->name.qname;
        if (cxml_string_cmp_raw_equals(tag, "title")) {
            strDup(&bp->titleid, attribute(el, "id"));
            strDup(&bp->title, elementText(el));
        } else if (cxml_string_cmp_raw_equals(tag, "short")) {
            strDup(&bp->shortid, attribute(el, "id"));
            strDup(&bp->shorttitle, elementText(el));
        } else if (cxml_string_cmp_raw_equals(tag, "type")) {
            strDup(&bp->kind, elementText(el));
        } else if (cxml_string_cmp_raw_equals(tag, "weaponArt") ||
                   cxml_string_cmp_raw_equals(tag, "droneImage")) {
            strDup(&bp->image, elementText(el));
        } else if (cxml_string_cmp_raw_equals(tag, "cost")) {
            strToInt32(&bp->cost, elementText(el), 10, 0);
        } else if (cxml_string_cmp_raw_equals(tag, "maxPower")) {
            strToInt32(&bp->maxlevel, elementText(el), 10, 0);
        } else if (cxml_string_cmp_raw_equals(tag, "health")) {
            strToInt32(&bp->health, attribute(el, "amount"), 10, 0);
        }
    }

    string key = 0;
    gamedataBlueprintKey(&key, type, name);
    withWriteLock (&data->lock) {
        htInsertC(&data->blueprints, string, key, object, &bp);
    }
    strDestroy(&key);
}

static void loadBlueprints(GameData* data, hashtable* sheets, cxml_element_node* node)
{
    for (int i = 0; i < sizeof(blueprintTypes) / sizeof(blueprintTypes[0]); i++) {
        if (cxml_string_cmp_raw_equals(&node->name.qname, blueprintTypes[i].element)) {
            loadBlueprint(data, (strref)blueprintTypes[i].type, node);
            break;
        }
    }
}

static int32 numAttribute(cxml_element_node* node, const char* name)
{
    int32 ret = 0;
    strToInt32(&ret, attribute(node, name), 10, 0);
    return ret;
}

static void loadAnimation(GameData* data, hashtable* sheets, cxml_element_node* node)
{
    AnimSheet* sheet = NULL;
    strref name      = attribute(node, "name");
    cxml_string* tag = &node->name.qname;

    if (cxml_string_cmp_raw_equals(tag, "animSheet")) {
        sheet = animsheetCreate();
        strDup(&sheet->path, elementText(node));
        sheet->height      = numAttribute(node, "h");
        sheet->framewidth  = numAttribute(node, "fw");
        sheet->frameheight = numAttribute(node, "fh");
        htInsertC(sheets, strref, name, object, &sheet);
        return;
    }

    bool weapon = cxml_string_cmp_raw_equals(tag, "weaponAnim");
    if (!weapon && !cxml_string_cmp_raw_equals(tag, "anim"))
        return;

    int32 column = 0, row = 0, charged = 0;
    cxml_for_each(child, &node->children)
    {
        if (_cxml_get_node_type(child) != CXML_ELEM_NODE)
            continue;

        cxml_element_node* el = (cxml_element_node*)child;
        tag                   = &el->name.qname;
        if (cxml_string_cmp_raw_equals(tag, "sheet")) {
            // Some names are used twice. The one that counts is the last before the animation
            htFind(*sheets, strref, elementText(el), object, &sheet, HT_Borrow);
        } else if (cxml_string_cmp_raw_equals(tag, "desc")) {
            column = numAttribute(el, "x");
            row    = numAttribute(el, "y");
        } else if (cxml_string_cmp_raw_equals(tag, "chargedFrame")) {
            strToInt32(&charged, elementText(el), 10, 0);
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

typedef void (*loadNode)(GameData* data, hashtable* sheets, cxml_element_node* node);

static void loadFile(GameData* data, hashtable* sheets, strref fname, loadNode load)
{
    if (!vfsExist(data->ftldat, fname))
        return;

    cxml_root_node* root = cxml_load_file(data->ftldat, fname, true);
    if (root && root->root_element) {
        cxml_for_each(child, &root->root_element->children)
        {
            if (_cxml_get_node_type(child) == CXML_ELEM_NODE)
                load(data, sheets, (cxml_element_node*)child);
        }
    } else {
        logFmt(Warn, _S"Could not read ${string}", stvar(strref, fname));
    }
    if (root)
        cxml_destroy(root);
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
