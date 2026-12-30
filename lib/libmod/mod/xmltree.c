#include "mod/xmltree.h"
#include <cx/container.h>
#include "mod/modtext.h"

#define WHITESPACE _S" \t\r\n"
#define MAX_DEPTH  200   // files from anywhere shouldn't be able to exhaust the stack

static bool isSpace(uint8 c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static bool isNameChar(uint8 c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' ||
        c == ':' || c == '-' || c == '.' || c >= 0x80;
}

// FTL can't read a file with a name that isn't valid in XML
static bool isName(const char* p, const char* end)
{
    bool first = true, colon = false;
    for (; p < end; p++) {
        if (*p == ':') {
            if (first || colon)
                return false;
            first = colon = true;
        } else {
            if (!isNameChar(*p) || (first && ((*p >= '0' && *p <= '9') || *p == '-' || *p == '.')))
                return false;
            first = false;
        }
    }
    return !first;
}

// ---- Nodes ----------------

static XmlNode* newNode(XmlKind kind)
{
    XmlNode* node = xaAlloc(sizeof(XmlNode), XA_Zero);
    node->kind    = kind;
    return node;
}

void xmlFree(_Inout_ XmlNode** pnode)
{
    XmlNode* node = *pnode;
    if (!node)
        return;

    for (XmlNode *child = node->first, *next; child; child = next) {
        next = child->next;
        xmlFree(&child);
    }
    for (XmlAttr *attr = node->attrs, *next; attr; attr = next) {
        next = attr->next;
        strDestroy(&attr->name);
        strDestroy(&attr->value);
        xaFree(attr);
    }
    strDestroy(&node->text);
    xaDestroy(pnode);
}

XmlNode* xmlClone(XmlNode* node)
{
    XmlNode* ret = newNode(node->kind);
    strDup(&ret->text, node->text);
    for (XmlAttr* attr = node->attrs; attr; attr = attr->next) {
        xmlSetAttr(ret, attr->name, attr->value);
    }
    for (XmlNode* child = node->first; child; child = child->next) {
        xmlAppend(ret, xmlClone(child));
    }
    return ret;
}

void xmlDetach(XmlNode* node)
{
    if (node->prev)
        node->prev->next = node->next;
    else if (node->parent)
        node->parent->first = node->next;

    if (node->next)
        node->next->prev = node->prev;
    else if (node->parent)
        node->parent->last = node->prev;

    node->parent = node->prev = node->next = NULL;
}

void xmlAppend(XmlNode* parent, XmlNode* node)
{
    node->parent = parent;
    node->prev   = parent->last;
    if (parent->last)
        parent->last->next = node;
    else
        parent->first = node;
    parent->last = node;
}

void xmlInsert(XmlNode* before, XmlNode* node)
{
    node->parent = before->parent;
    node->prev   = before->prev;
    node->next   = before;
    if (before->prev)
        before->prev->next = node;
    else
        before->parent->first = node;
    before->prev = node;
}

_Ret_opt_valid_ strref xmlGetAttr(XmlNode* node, strref name)
{
    for (XmlAttr* attr = node->attrs; attr; attr = attr->next) {
        if (strEq(attr->name, name))
            return attr->value;
    }
    return NULL;
}

void xmlSetAttr(XmlNode* node, strref name, strref value)
{
    XmlAttr** link = &node->attrs;
    while (*link && !strEq((*link)->name, name)) link = &(*link)->next;

    if (!*link) {
        *link = xaAlloc(sizeof(XmlAttr), XA_Zero);
        strDup(&(*link)->name, name);
    }
    strDup(&(*link)->value, value);
}

void xmlRemoveAttr(XmlNode* node, strref name)
{
    for (XmlAttr** link = &node->attrs; *link; link = &(*link)->next) {
        XmlAttr* attr = *link;
        if (strEq(attr->name, name)) {
            *link = attr->next;
            strDestroy(&attr->name);
            strDestroy(&attr->value);
            xaFree(attr);
            return;
        }
    }
}

XmlNode* xmlElement(XmlNode* node)
{
    while (node && node->kind != XML_Element) node = node->next;
    return node;
}

XmlNode* xmlFindChild(XmlNode* node, strref name)
{
    for (XmlNode* child = xmlElement(node->first); child; child = xmlElement(child->next)) {
        if (strEq(child->text, name))
            return child;
    }
    return NULL;
}

void xmlGetText(_Inout_ string* out, XmlNode* node)
{
    strClear(out);
    for (XmlNode* child = node->first; child; child = child->next) {
        if (child->kind == XML_Text)
            strAppend(out, child->text);
    }
    strTrim(out, *out, WHITESPACE);
}

void xmlSetText(XmlNode* node, strref text)
{
    while (node->first) {
        XmlNode* child = node->first;
        xmlDetach(child);
        xmlFree(&child);
    }
    if (!strEmpty(text)) {
        XmlNode* child = newNode(XML_Text);
        strDup(&child->text, text);
        xmlAppend(node, child);
    }
}

// ---- Reading ----------------

typedef struct XmlParser {
    const char* start;
    const char* p;
    const char* end;

    XmlNode* cur;      // the element that is open
    XmlNode* before;   // what was there before a closing tag that closes nothing
    int32 depth;
    bool hasftl;
    string* err;
} XmlParser;

static bool fail(XmlParser* xp, const char* at, strref what)
{
    int32 line = 1;
    for (const char* p = xp->start; p < at; p++) {
        if (*p == '\n')
            line++;
    }
    string num = 0;
    strFromInt32(&num, line, 10);
    strNConcat(xp->err, _S"line ", num, _S": ", what);
    strDestroy(&num);
    return false;
}

static bool lookingAt(XmlParser* xp, const char* s)
{
    size_t len = strlen(s);
    return (size_t)(xp->end - xp->p) >= len && memcmp(xp->p, s, len) == 0;
}

// Finds where s starts, at p or after it
static const char* scanFor(XmlParser* xp, const char* p, const char* s)
{
    size_t len = strlen(s);
    for (; (size_t)(xp->end - p) >= len; p++) {
        p = memchr(p, s[0], xp->end - p - len + 1);
        if (!p)
            return NULL;
        if (memcmp(p, s, len) == 0)
            return p;
    }
    return NULL;
}

// Decodes what is between & and ;
// Returns how much was written, or 0 if it's nothing known
static uint32 decodeEntity(uint8 out[4], const char* p, size_t len)
{
    static const struct {
        const char* name;
        char ch;
    } names[] = { { "amp", '&' }, { "lt", '<' }, { "gt", '>' }, { "quot", '"' }, { "apos", '\'' } };

    for (int i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
        if (strlen(names[i].name) == len && memcmp(names[i].name, p, len) == 0) {
            out[0] = names[i].ch;
            return 1;
        }
    }

    if (len < 2 || p[0] != '#')
        return 0;

    uint32 code = 0;
    bool hex    = (p[1] == 'x');
    if (hex && len < 3)
        return 0;
    for (size_t i = hex ? 2 : 1; i < len; i++) {
        char c = p[i];
        if (c >= '0' && c <= '9')
            code = code * (hex ? 16 : 10) + (c - '0');
        else if (hex && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
            code = code * 16 + ((c | 0x20) - 'a' + 10);
        else
            return 0;
        if (code > 0x10ffff)
            return 0;
    }

    if (code == 0 || (code >= 0xd800 && code < 0xe000))
        return 0;
    if (code < 0x80) {
        out[0] = (uint8)code;
        return 1;
    }
    if (code < 0x800) {
        out[0] = (uint8)(0xc0 | code >> 6);
        out[1] = (uint8)(0x80 | (code & 0x3f));
        return 2;
    }
    if (code < 0x10000) {
        out[0] = (uint8)(0xe0 | code >> 12);
        out[1] = (uint8)(0x80 | (code >> 6 & 0x3f));
        out[2] = (uint8)(0x80 | (code & 0x3f));
        return 3;
    }
    out[0] = (uint8)(0xf0 | code >> 18);
    out[1] = (uint8)(0x80 | (code >> 12 & 0x3f));
    out[2] = (uint8)(0x80 | (code >> 6 & 0x3f));
    out[3] = (uint8)(0x80 | (code & 0x3f));
    return 4;
}

// Replaces entities. An & that isn't part of one stays, and so does everything up to the next
// semicolon, as in Slipstream.
static void unescape(string* out, const char* p, const char* end, bool attr)
{
    Buffer buf       = bufCreate(end - p + 1);
    const char* semi = p;       // the next one after the last & that was looked at
    const char* keep = NULL;    // where entities count again
    while (p < end) {
        if (*p == '&' && semi && p >= keep) {
            if (semi <= p)
                semi = memchr(p, ';', end - p);
            uint32 len = semi ? decodeEntity(bufReserve(&buf, 4), p + 1, semi - p - 1) : 0;
            if (len > 0) {
                buf->len += len;
                p = semi + 1;
                continue;
            }
            if (semi && semi > p + 1)
                keep = semi;
        }
        uint8 c = *p++;
        if (attr && isSpace(c))
            c = ' ';
        *bufReserve(&buf, 1) = c;
        buf->len++;
    }
    strClear(out);
    if (buf->len > 0)
        strAppendBytes(out, buf->data, (uint32)buf->len);
    bufDestroy(&buf);
}

static void addText(XmlParser* xp, XmlKind kind, const char* p, const char* end)
{
    if (p == end)
        return;
    XmlNode* node = newNode(kind);
    strAppendBytes(&node->text, p, (uint32)(end - p));
    xmlAppend(xp->cur, node);
}

// Text up to the next tag
static void parseText(XmlParser* xp)
{
    const char* start = xp->p;
    const char* end   = memchr(start, '<', xp->end - start);
    if (!end)
        end = xp->end;
    xp->p = end;

    // The remains of a comment, and dots and commas typed by mistake, are common between tags
    if (!lookingAt(xp, "</")) {
        const char* p = start;
        while (p < end && (isSpace(*p) || strchr("-.>,", *p))) p++;
        if (p == end) {
            for (p = start; p < end && isSpace(*p); p++) {
            }
            addText(xp, XML_Text, start, p);
            return;
        }
    }

    XmlNode* node = newNode(XML_Text);
    unescape(&node->text, start, end, false);
    xmlAppend(xp->cur, node);
}

static void moveChildren(XmlNode* to, XmlNode* from)
{
    while (from->first) {
        XmlNode* child = from->first;
        xmlDetach(child);
        xmlAppend(to, child);
    }
}

// Slipstream reads a file inside of a <wrapper> of its own, which a closing tag too many closes. If
// there are tags after that, the wrapper with what was before is one more tag that means nothing to
// FTL, and mod commands in it aren't followed.
static void finishWrapper(XmlParser* xp, XmlNode* root)
{
    if (!xp->before)
        return;

    if (xmlElement(root->first)) {
        xmlInsert(root->first, xp->before);
        xp->before = NULL;
    } else {
        xmlSetText(root, NULL);
        moveChildren(root, xp->before);
        xmlFree(&xp->before);
    }
}

static bool parseEndTag(XmlParser* xp)
{
    const char* start = xp->p;
    const char* end   = memchr(start, '>', xp->end - start);
    if (!end) {
        // the file ends in it, which is no worse than without it
        xp->p = xp->end;
        if (xp->cur->parent)
            xp->cur = xp->cur->parent;
        return true;
    }

    const char* name = start + 2;
    const char* last = end;
    while (name < last && isSpace(*name)) name++;
    while (last > name && isSpace(last[-1])) last--;

    xp->p = end + 1;
    if (last - name == 3 && memcmp(name, "FTL", 3) == 0) {
        xp->hasftl = true;
        return true;
    }

    // It closes the tag that is open, whichever that is
    if (!xp->cur->parent) {
        if (xp->before)
            return fail(xp, start, _S"a closing tag closes nothing");
        xp->before = newNode(XML_Element);
        strDup(&xp->before->text, _S"wrapper");
        moveChildren(xp->before, xp->cur);
        return true;
    }
    xp->cur = xp->cur->parent;
    xp->depth--;
    return true;
}

static bool parseAttributes(XmlParser* xp, XmlNode* node)
{
    string name = 0, value = 0;
    bool ret = false;

    for (;;) {
        while (xp->p < xp->end && isSpace(*xp->p)) xp->p++;
        const char* start = xp->p;
        if (start == xp->end || *start == '>' || *start == '/') {
            ret = true;
            break;
        }

        while (xp->p < xp->end && isNameChar(*xp->p)) xp->p++;
        bool valid = isName(start, xp->p);
        strClear(&name);
        if (valid)
            strAppendBytes(&name, start, (uint32)(xp->p - start));

        while (xp->p < xp->end && isSpace(*xp->p)) xp->p++;
        if (!valid || xp->p == xp->end || *xp->p != '=') {
            fail(xp, start, _S"strange attributes");
            break;
        }
        xp->p++;
        while (xp->p < xp->end && isSpace(*xp->p)) xp->p++;

        char quote      = xp->p < xp->end ? *xp->p : 0;
        const char* end = (quote == '"' || quote == '\'') ?
            memchr(xp->p + 1, quote, xp->end - xp->p - 1) :
            NULL;
        if (!end) {
            fail(xp, start, _S"the value of an attribute isn't in quotes");
            break;
        }
        unescape(&value, xp->p + 1, end, true);
        xp->p = end + 1;

        if (!strEq(name, _S"xmlns") && !strBeginsWith(name, _S"xmlns:"))
            xmlSetAttr(node, name, value);
    }

    strDestroy(&name);
    strDestroy(&value);
    return ret;
}

static bool parseStartTag(XmlParser* xp)
{
    const char* start = xp->p++;
    while (xp->p < xp->end && isNameChar(*xp->p)) xp->p++;
    if (!isName(start + 1, xp->p))
        return fail(xp, start, _S"unexpected <");

    XmlNode* node = newNode(XML_Element);
    strAppendBytes(&node->text, start + 1, (uint32)(xp->p - start - 1));
    if (!parseAttributes(xp, node)) {
        xmlFree(&node);
        return false;
    }

    bool closed = false;
    if (xp->p < xp->end && *xp->p == '/') {
        closed = true;
        xp->p++;
        while (xp->p < xp->end && isSpace(*xp->p)) xp->p++;
    }
    if (xp->p == xp->end || *xp->p != '>') {
        xmlFree(&node);
        return fail(xp, start, _S"a tag has no >");
    }
    xp->p++;

    if (strEq(node->text, _S"FTL")) {
        xp->hasftl = true;
        xmlFree(&node);
        return true;
    }

    xmlAppend(xp->cur, node);
    if (!closed) {
        if (++xp->depth > MAX_DEPTH)
            return fail(xp, start, _S"too many tags inside each other");
        xp->cur = node;
    }
    return true;
}

static bool parseNext(XmlParser* xp)
{
    const char* start = xp->p;
    const char* end;

    if (*start != '<') {
        parseText(xp);
        return true;
    }

    if (lookingAt(xp, "<!--")) {
        end = scanFor(xp, start + 4, "-->");
        if (!end)
            return fail(xp, start, _S"a comment isn't closed");
        addText(xp, XML_Comment, start + 4, end);
        xp->p = end + 3;
        return true;
    }
    if (lookingAt(xp, "<![CDATA[")) {
        end = scanFor(xp, start + 9, "]]>");
        if (!end)
            return fail(xp, start, _S"a CDATA section isn't closed");
        addText(xp, XML_Text, start + 9, end);
        xp->p = end + 3;
        return true;
    }
    if (lookingAt(xp, "<?") || lookingAt(xp, "<!")) {
        end = memchr(start, '>', xp->end - start);
        if (!end)
            return fail(xp, start, _S"a declaration has no >");
        xp->p = end + 1;
        return true;
    }
    if (lookingAt(xp, "</"))
        return parseEndTag(xp);
    return parseStartTag(xp);
}

static bool parseAll(XmlParser* xp, const char* text, uint32 len)
{
    xp->start = xp->p = text;
    xp->end           = text + len;
    while (xp->p < xp->end) {
        if (!parseNext(xp))
            return false;
    }
    return true;
}

XmlNode* xmlParse(strref text, _Out_opt_ bool* hasftl, _Inout_ string* err)
{
    XmlNode* root = newNode(XML_Element);
    XmlParser xp  = { .cur = root, .err = err };

    if (parseAll(&xp, strC(text), strLen(text)))
        finishWrapper(&xp, root);
    else
        xmlFree(&root);
    xmlFree(&xp.before);
    if (hasftl)
        *hasftl = xp.hasftl;
    return root;
}

// ---- Writing ----------------

static void put(Buffer* out, const char* s)
{
    bufAppendBytes(out, s, strlen(s));
}

static void writeEscaped(Buffer* out, strref text, bool attr)
{
    foreach (string, si, text) {
        uint32 start = 0;
        for (uint32 i = 0; i < si.len; i++) {
            const char* repl;
            switch (si.bytes[i]) {
            case '&':
                repl = "&amp;";
                break;
            case '<':
                repl = "&lt;";
                break;
            case '>':
                repl = "&gt;";
                break;
            case '"':
                repl = attr ? "&quot;" : NULL;
                break;
            case '\n':
                repl = attr ? "&#10;" : "\r\n";
                break;
            case '\r':
                repl = "&#13;";
                break;
            default:
                repl = NULL;
            }
            if (repl) {
                bufAppendBytes(out, si.bytes + start, i - start);
                put(out, repl);
                start = i + 1;
            }
        }
        bufAppendBytes(out, si.bytes + start, si.len - start);
    }
}

// Two dashes in a row can't be in a comment, nor one at its end
static void writeComment(Buffer* out, strref text)
{
    string temp = 0;
    strDup(&temp, text);
    while (strFind(temp, 0, _S"--") >= 0) strReplace(&temp, temp, _S"--", _S"-", 0);

    put(out, "<!--");
    modTextEncode(out, temp);
    put(out, strEndsWith(temp, _S"-") ? " -->" : "-->");
    strDestroy(&temp);
}

static void writeNode(Buffer* out, XmlNode* node)
{
    if (node->kind == XML_Text) {
        writeEscaped(out, node->text, false);
        return;
    }
    if (node->kind == XML_Comment) {
        writeComment(out, node->text);
        return;
    }

    put(out, "<");
    modTextEncode(out, node->text);
    for (XmlAttr* attr = node->attrs; attr; attr = attr->next) {
        put(out, " ");
        modTextEncode(out, attr->name);
        put(out, "=\"");
        writeEscaped(out, attr->value, true);
        put(out, "\"");
    }
    if (!node->first) {
        put(out, "/>");
        return;
    }
    put(out, ">");
    for (XmlNode* child = node->first; child; child = child->next) writeNode(out, child);
    put(out, "</");
    modTextEncode(out, node->text);
    put(out, ">");
}

void xmlWrite(_Inout_ Buffer* out, XmlNode* root, bool ftl)
{
    put(out, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\r\n");
    if (ftl)
        put(out, "<FTL>\r\n");
    for (XmlNode* child = root->first; child; child = child->next) writeNode(out, child);
    if (ftl)
        put(out, "\r\n</FTL>\r\n");
}
