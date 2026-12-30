#include "mod/xmlpatch.h"
#include <cx/container.h>

// The top-level tags of a mod's file are appended, except for those with the mod prefix. They find
// elements, and the tags in them say what to do with each.

typedef enum FindResult {
    FIND_Error,
    FIND_Unknown,   // not a tag that finds something
    FIND_Done,
} FindResult;

typedef struct FindLimits {
    bool reverse;
    bool panic;     // finding nothing is an error
    int32 start;
    int32 limit;    // -1 for all
} FindLimits;

// What a find looks for
typedef struct Criteria {
    strref type;      // name of the element, if it matters
    XmlAttr* attrs;   // that have to be the same
    string value;     // the text in it, if it matters
} Criteria;

// Says what is wrong with a tag of the mod, and where it is: /mod:findName(NAME)/mod:findLike
static bool fail(string* err, XmlNode* node, strref what)
{
    string path = 0, part = 0;
    for (XmlNode* n = node; n && n->parent; n = n->parent) {
        strref name = xmlGetAttr(n, _S"name");
        if (!strEmpty(name))
            strNConcat(&part, _S"/", n->text, _S"(", name, _S")");
        else
            strConcat(&part, _S"/", n->text);
        strPrepend(part, &path);
    }
    strNConcat(err, what, _S" (", path, _S")");
    strDestroy(&path);
    strDestroy(&part);
    return false;
}

static bool boolAttr(XmlNode* node, strref name, bool* out, string* err)
{
    strref val = xmlGetAttr(node, name);
    if (!val)
        return true;
    if (!strEq(val, _S"true") && !strEq(val, _S"false"))
        return fail(err, node, _S"an attribute has to be true or false");
    *out = strEq(val, _S"true");
    return true;
}

static bool intAttr(XmlNode* node, strref name, int32* out, int32 lowest, string* err)
{
    strref val = xmlGetAttr(node, name);
    if (!val)
        return true;
    if (!strToInt32(out, val, 10, true) || *out < lowest)
        return fail(err, node, _S"an attribute has to be a number, and not a lower one");
    return true;
}

static bool getLimits(XmlNode* node, FindLimits* lim, string* err)
{
    return boolAttr(node, _S"reverse", &lim->reverse, err) &&
        boolAttr(node, _S"panic", &lim->panic, err) &&
        intAttr(node, _S"start", &lim->start, 0, err) &&
        intAttr(node, _S"limit", &lim->limit, -1, err);
}

static bool typeAttr(XmlNode* node, strref name, strref* out, string* err)
{
    *out = xmlGetAttr(node, name);
    if (*out && strEmpty(*out))
        return fail(err, node, _S"a type can't be empty");
    return true;
}

static void getSelector(XmlNode* node, Criteria* crit)
{
    XmlNode* sel = xmlFindChild(node, _S"mod:selector");
    if (sel) {
        crit->attrs = sel->attrs;
        xmlGetText(&crit->value, sel);
    }
}

static bool isType(XmlNode* node, strref type)
{
    return !type || strEq(node->text, type);
}

static bool matches(XmlNode* node, const Criteria* crit)
{
    if (!isType(node, crit->type))
        return false;

    for (XmlAttr* attr = crit->attrs; attr; attr = attr->next) {
        strref val = xmlGetAttr(node, attr->name);
        if (!val || !strEq(val, attr->value))
            return false;
    }

    if (strEmpty(crit->value))
        return true;

    string text = 0;
    xmlGetText(&text, node);
    bool ret = strEq(text, crit->value);
    strDestroy(&text);
    return ret;
}

static bool hasMatchingChild(XmlNode* node, const Criteria* crit)
{
    for (XmlNode* child = xmlElement(node->first); child; child = xmlElement(child->next)) {
        if (matches(child, crit))
            return true;
    }
    return false;
}

static void applyLimits(sa_ptr* found, const FindLimits* lim)
{
    int32 size = saSize(*found);

    if (lim->reverse) {
        for (int32 i = 0; i < size / 2; i++) {
            void* temp              = found->a[i];
            found->a[i]             = found->a[size - 1 - i];
            found->a[size - 1 - i] = temp;
        }
    }

    int32 start = min(lim->start, size);
    int32 count = lim->limit < 0 ? size - start : min(lim->limit, size - start);
    for (int32 i = 0; i < count && start > 0; i++) found->a[i] = found->a[start + i];
    saSetSize(found, count);
}

static FindResult find(XmlNode* ctx, XmlNode* node, sa_ptr* found, string* err);

// Combines the results of several finds, in the order they are in the file
static bool findPar(XmlNode* ctx, XmlNode* node, sa_ptr* found, string* err)
{
    strref op = xmlGetAttr(node, _S"op");
    bool isor = strEq(op, _S"OR");
    if (!isor && !strEq(op, _S"AND"))
        return fail(err, node, _S"op has to be AND or OR");

    bool ret = true;
    sa_ptr set, more;
    saInit(&set, ptr, 8);
    saInit(&more, ptr, 8);

    for (XmlNode* crit = xmlElement(node->first); crit && ret; crit = xmlElement(crit->next)) {
        saClear(&more);
        if (strEq(crit->text, _S"mod:par")) {
            ret = findPar(ctx, crit, &more, err);
        } else {
            FindResult res = find(ctx, crit, &more, err);
            if (res == FIND_Unknown)
                fail(err, crit, _S"mod:par can only have find tags and mod:par in it");
            ret = (res == FIND_Done);
        }
        if (!ret)
            break;

        // Slipstream has an AND start over when nothing is left. Mods were made with that.
        if (isor || saSize(set) == 0) {
            for (int32 i = 0; i < saSize(more); i++) {
                if (saFind(set, ptr, more.a[i]) < 0)
                    saPush(&set, ptr, more.a[i]);
            }
        } else {
            for (int32 i = saSize(set) - 1; i >= 0; i--) {
                if (saFind(more, ptr, set.a[i]) < 0)
                    saRemove(&set, i);
            }
        }
    }

    for (XmlNode* child = xmlElement(ctx->first); child && ret; child = xmlElement(child->next)) {
        if (saFind(set, ptr, child) >= 0)
            saPush(found, ptr, child);
    }

    saDestroy(&set);
    saDestroy(&more);
    return ret;
}

// Gets the children of ctx that a find tag of the mod is for
static FindResult find(XmlNode* ctx, XmlNode* node, sa_ptr* found, string* err)
{
    FindLimits lim = { .limit = -1 };
    Criteria crit  = { 0 };
    XmlAttr name   = { .name = _S"name" };
    strref type    = NULL;
    bool withchild = false, ret = false;

    if (strEq(node->text, _S"mod:findName")) {
        lim.reverse = true;
        lim.limit   = 1;
        name.value  = (string)xmlGetAttr(node, _S"name");
        crit.attrs  = &name;
        ret         = !strEmpty(name.value) || fail(err, node, _S"it needs a name");
        ret         = ret && typeAttr(node, _S"type", &crit.type, err);
    } else if (strEq(node->text, _S"mod:findLike")) {
        getSelector(node, &crit);
        ret = typeAttr(node, _S"type", &crit.type, err);
        for (XmlAttr* attr = crit.attrs; attr && ret; attr = attr->next) {
            if (strEmpty(attr->value))
                ret = fail(err, node, _S"an attribute of its selector is empty");
        }
    } else if (strEq(node->text, _S"mod:findWithChildLike")) {
        withchild = true;
        getSelector(node, &crit);
        ret = typeAttr(node, _S"type", &type, err) &&
            typeAttr(node, _S"child-type", &crit.type, err);
    } else if (strEq(node->text, _S"mod:findComposite")) {
        XmlNode* par = xmlFindChild(node, _S"mod:par");
        ret          = par ? findPar(ctx, par, found, err) : fail(err, node, _S"it needs a mod:par");
        ctx          = NULL;
    } else {
        return FIND_Unknown;
    }

    ret = ret && getLimits(node, &lim, err);
    if (ret && ctx) {
        for (XmlNode* child = xmlElement(ctx->first); child; child = xmlElement(child->next)) {
            if (withchild ? isType(child, type) && hasMatchingChild(child, &crit) :
                            matches(child, &crit))
                saPush(found, ptr, child);
        }
    }
    if (ret) {
        applyLimits(found, &lim);
        if (lim.panic && saSize(*found) == 0)
            ret = fail(err, node, _S"it found nothing, and the mod needs it to");
    }

    strDestroy(&crit.value);
    return ret ? FIND_Done : FIND_Error;
}

// Copies a tag of the mod without its prefix
static XmlNode* cloneCommand(XmlNode* cmd, strref prefix)
{
    XmlNode* ret = xmlClone(cmd);
    strSubStr(&ret->text, ret->text, strLen(prefix), strEnd);
    return ret;
}

static bool runCommands(XmlNode* ctx, XmlNode* node, string* err);

// Runs what is in a find tag on everything it finds
static FindResult findAndRun(XmlNode* ctx, XmlNode* node, string* err)
{
    sa_ptr found;
    saInit(&found, ptr, 8);

    FindResult ret = find(ctx, node, &found, err);
    for (int32 i = 0; i < saSize(found) && ret == FIND_Done; i++) {
        if (!runCommands(found.a[i], node, err))
            ret = FIND_Error;
    }

    saDestroy(&found);
    return ret;
}

// Does what the tags in node say to do with ctx, which may be gone afterwards
static bool runCommands(XmlNode* ctx, XmlNode* node, string* err)
{
    for (XmlNode* cmd = xmlElement(node->first); cmd; cmd = xmlElement(cmd->next)) {
        FindResult res = findAndRun(ctx, cmd, err);
        if (res == FIND_Error)
            return false;
        if (res == FIND_Done)
            continue;

        if (strEq(cmd->text, _S"mod:selector") || strEq(cmd->text, _S"mod:par")) {
            // these belong to the find itself
        } else if (strEq(cmd->text, _S"mod:setAttributes")) {
            for (XmlAttr* attr = cmd->attrs; attr; attr = attr->next)
                xmlSetAttr(ctx, attr->name, attr->value);
        } else if (strEq(cmd->text, _S"mod:removeAttributes")) {
            for (XmlAttr* attr = cmd->attrs; attr; attr = attr->next) xmlRemoveAttr(ctx, attr->name);
        } else if (strEq(cmd->text, _S"mod:setValue")) {
            string text = 0;
            xmlGetText(&text, cmd);
            xmlSetText(ctx, text);
            strDestroy(&text);
        } else if (strEq(cmd->text, _S"mod:removeTag")) {
            xmlDetach(ctx);
            xmlFree(&ctx);
            return true;
        } else if (strBeginsWith(cmd->text, _S"mod-append:")) {
            xmlAppend(ctx, cloneCommand(cmd, _S"mod-append:"));
        } else if (strBeginsWith(cmd->text, _S"mod-overwrite:")) {
            XmlNode* repl = cloneCommand(cmd, _S"mod-overwrite:");
            XmlNode* old  = xmlFindChild(ctx, repl->text);
            if (old) {
                xmlInsert(old, repl);
                xmlDetach(old);
                xmlFree(&old);
            } else {
                xmlAppend(ctx, repl);
            }
        } else {
            return fail(err, cmd, _S"unknown tag");
        }
    }
    return true;
}

bool xmlPatch(XmlNode* root, XmlNode* append, _Inout_ string* err)
{
    for (XmlNode* node = append->first; node; node = node->next) {
        if (node->kind != XML_Element || !strBeginsWith(node->text, _S"mod:")) {
            xmlAppend(root, xmlClone(node));
            continue;
        }

        FindResult res = findAndRun(root, node, err);
        if (res == FIND_Unknown)
            fail(err, node, _S"unknown tag");
        if (res != FIND_Done)
            return false;
    }
    return true;
}
