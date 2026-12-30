#pragma once

#include <cx/buffer.h>
#include <cx/string.h>

// XML as mods and FTL use it, as a tree that can be changed. Reading it is forgiving, because many
// mods aren't well-formed.

typedef enum XmlKind {
    XML_Element,
    XML_Text,
    XML_Comment,
} XmlKind;

typedef struct XmlAttr {
    struct XmlAttr* next;
    string name;
    string value;
} XmlAttr;

typedef struct XmlNode {
    XmlKind kind;
    string text;   // name of an element, with its prefix; otherwise the text

    XmlAttr* attrs;
    struct XmlNode* parent;
    struct XmlNode* first;
    struct XmlNode* last;
    struct XmlNode* prev;
    struct XmlNode* next;
} XmlNode;

/// Reads the text of a file, with line feeds as line ends
/// @param hasftl Whether an <FTL> tag was found. These tags aren't in the tree.
/// @param err Receives what is wrong with it
/// @return A node without a name that everything is in, or NULL if it can't be read
XmlNode* xmlParse(strref text, _Out_opt_ bool* hasftl, _Inout_ string* err);

/// Writes a tree made by xmlParse, encoded for FTL
/// @param ftl Put everything in an <FTL> tag
void xmlWrite(_Inout_ Buffer* out, XmlNode* root, bool ftl);

XmlNode* xmlClone(XmlNode* node);
void xmlFree(_Inout_ XmlNode** node);

/// Takes a node out of its parent. The caller owns it then.
void xmlDetach(XmlNode* node);
/// Adds a node that has no parent to the end of another
void xmlAppend(XmlNode* parent, XmlNode* node);
/// Puts a node that has no parent before another
void xmlInsert(XmlNode* before, XmlNode* node);

_Ret_opt_valid_ strref xmlGetAttr(XmlNode* node, strref name);
void xmlSetAttr(XmlNode* node, strref name, strref value);
void xmlRemoveAttr(XmlNode* node, strref name);

/// Gets the next element, starting with this node
XmlNode* xmlElement(XmlNode* node);
/// Finds the first child element of this name
XmlNode* xmlFindChild(XmlNode* node, strref name);
/// Gets the text directly in an element, without white space around it
void xmlGetText(_Inout_ string* out, XmlNode* node);
/// Replaces everything in an element with text
void xmlSetText(XmlNode* node, strref text);
