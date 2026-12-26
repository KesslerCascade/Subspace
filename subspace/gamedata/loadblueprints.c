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
    cxml_for_each(child, &node->children)
    {
        if (_cxml_get_node_type(child) != CXML_ELEM_NODE)
            continue;

        cxml_element_node* el = (cxml_element_node*)child;
        cxml_string* tag      = &el->name.qname;
        if (cxml_string_raw_equals(tag, "title")) {
            strDup(&bp->titleid, attribute(el, "id"));
            strDup(&bp->title, elementText(el));
        } else if (cxml_string_raw_equals(tag, "short")) {
            strDup(&bp->shortid, attribute(el, "id"));
            strDup(&bp->shorttitle, elementText(el));
        } else if (cxml_string_raw_equals(tag, "iconImage")) {
            strDup(&bp->icon, elementText(el));
        } else if (cxml_string_raw_equals(tag, "cost")) {
            strToInt32(&bp->cost, elementText(el), 10, 0);
        } else if (cxml_string_raw_equals(tag, "health")) {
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

uint32 LoadBlueprints_run(_In_ LoadBlueprints* self, _In_ TaskQueue* tq, _In_ TQWorker* worker,
                          _Inout_ TaskControl* tcon)
{
    for (int i = 0; i < sizeof(blueprintFiles) / sizeof(blueprintFiles[0]); i++) {
        strref fname = (strref)blueprintFiles[i];
        if (!vfsExist(self->data->ftldat, fname))
            continue;

        cxml_root_node* root = cxml_load_file(self->data->ftldat, fname, true);
        if (!root || !root->root_element) {
            logFmt(Warn, _S"Could not read ${string}", stvar(strref, fname));
            if (root)
                cxml_destroy(root);
            continue;
        }

        cxml_for_each(child, &root->root_element->children)
        {
            if (_cxml_get_node_type(child) != CXML_ELEM_NODE)
                continue;

            cxml_element_node* node = (cxml_element_node*)child;
            for (int j = 0; j < sizeof(blueprintTypes) / sizeof(blueprintTypes[0]); j++) {
                if (cxml_string_raw_equals(&node->name.qname, blueprintTypes[j].element)) {
                    loadBlueprint(self->data, (strref)blueprintTypes[j].type, node);
                    break;
                }
            }
        }
        cxml_destroy(root);
    }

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
