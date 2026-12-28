// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "mod/overlay.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include <pkgfile/pkgwrite.h>
#include "mod/modtext.h"
#include "mod/xmlpatch.h"
#include "mod/xmltree.h"
#include "mod/zipfile.h"

#define METADATA    _S"mod-appendix/metadata.xml"
#define MAX_OVERLAY 0x60000000   // FTL's packages can't have more than 2 GB

// ---- ModInfo ----------------

_objfactory_guaranteed ModInfo* ModInfo_create()
{
    ModInfo* self;
    self = objInstCreate(ModInfo);

    objInstInit(self);
    return self;
}

static void getField(string* out, XmlNode* meta, strref name)
{
    XmlNode* node = xmlFindChild(meta, name);
    if (node)
        xmlGetText(out, node);
}

static void readMetadata(ModInfo* info, Buffer data)
{
    string text = 0, err = 0;
    modTextDecode(&text, data->data, data->len);
    XmlNode* root = xmlParse(text, NULL, &err);
    XmlNode* meta = root ? xmlFindChild(root, _S"metadata") : NULL;
    if (meta) {
        getField(&info->title, meta, _S"title");
        getField(&info->author, meta, _S"author");
        getField(&info->version, meta, _S"version");
        getField(&info->url, meta, _S"threadUrl");
        getField(&info->description, meta, _S"description");
    }
    xmlFree(&root);
    strDestroy(&text);
    strDestroy(&err);
}

_Ret_opt_valid_ ModInfo* ModInfo_read(VFS* vfs, _In_opt_ strref path, _Inout_ string* err)
{
    ZipFile* zip = zipfileOpen(vfs, path, err);
    if (!zip)
        return NULL;

    ModInfo* ret = modinfoCreate();
    foreach (sarray, idx, ZipEntry*, ent, zip->entries) {
        if (strEqi(ent->name, METADATA)) {
            Buffer data   = NULL;
            string ignore = 0;
            if (zipfileRead(zip, ent, &data, &ignore))
                readMetadata(ret, data);
            bufDestroy(&data);
            strDestroy(&ignore);
        }
    }
    objRelease(&zip);
    return ret;
}

void ModInfo_destroy(_In_ ModInfo* self)
{
    // Autogen begins -----
    strDestroy(&self->title);
    strDestroy(&self->author);
    strDestroy(&self->version);
    strDestroy(&self->url);
    strDestroy(&self->description);
    // Autogen ends -------
}

// ---- OverlayFile ----------------

_objfactory_guaranteed OverlayFile* OverlayFile_create(_In_opt_ strref name, _Inout_ Buffer* data)
{
    OverlayFile* self;
    self = objInstCreate(OverlayFile);

    strDup(&self->name, name);
    self->data = *data ? *data : bufCreate(1);
    *data      = NULL;

    objInstInit(self);
    return self;
}

void OverlayFile_destroy(_In_ OverlayFile* self)
{
    bufDestroy(&self->data);
    // Autogen begins -----
    strDestroy(&self->name);
    bufDestroy(&self->data);
    // Autogen ends -------
}

// ---- Overlay ----------------

_objinit_guaranteed bool Overlay_init(_In_ Overlay* self)
{
    // Autogen begins -----
    htInit(&self->files, string, object, 16, HT_CaseInsensitive);
    return true;
    // Autogen ends -------
}

_objfactory_guaranteed Overlay* Overlay_create(PkgFile* base)
{
    Overlay* self;
    self = objInstCreate(Overlay);

    self->base = objAcquire(base);

    objInstInit(self);
    return self;
}

// The files of one mod, until all of it is known to work
typedef struct Pending {
    Overlay* overlay;
    hashtable files;
    string* err;
} Pending;

static void pendingInit(Pending* pend, Overlay* overlay, string* err)
{
    *pend = (Pending) { .overlay = overlay, .err = err };
    htInit(&pend->files, string, object, 16, HT_CaseInsensitive);
}

static bool failFile(Pending* pend, strref name, strref what)
{
    strNConcat(pend->err, name, _S": ", what);
    return false;
}

static bool readBase(PkgFile* pkg, PkgDirEnt* ent, Buffer* out)
{
    bool ret       = false;
    size_t didread = 0;
    uint8* data    = bufReserve(out, (size_t)ent->size + 1);
    withMutex (&pkg->filelock) {
        ret = pkg->pkgfile && !ent->compressed &&
            vfsSeek(pkg->pkgfile, ent->off, FS_Set) == ent->off &&
            vfsRead(pkg->pkgfile, data, ent->size, &didread) && didread == ent->size;
    }
    (*out)->len = didread;
    return ret;
}

// Gets a file as it is with everything applied so far
static bool currentText(Pending* pend, string* text, strref name)
{
    OverlayFile* file = NULL;
    PkgDirEnt* ent    = NULL;
    bool ret          = false;

    if (htFind(pend->files, strref, name, object, &file) ||
        htFind(pend->overlay->files, strref, name, object, &file)) {
        modTextDecode(text, file->data->data, file->data->len);
        ret = true;
    } else if (htFind(pend->overlay->base->files, strref, name, object, &ent)) {
        Buffer data = NULL;
        if (readBase(pend->overlay->base, ent, &data)) {
            modTextDecode(text, data->data, data->len);
            ret = true;
        }
        bufDestroy(&data);
    }

    objRelease(&file);
    objRelease(&ent);
    return ret;
}

static bool hasFile(Pending* pend, strref name)
{
    return htHasKey(pend->files, strref, name) || htHasKey(pend->overlay->files, strref, name) ||
        htHasKey(pend->overlay->base->files, strref, name);
}

// Takes the data
static void pendingAdd(Pending* pend, strref name, Buffer* data)
{
    string fname   = 0;
    PkgDirEnt* ent = NULL;

    // names that only differ in upper and lower case are the same file
    if (htFind(pend->overlay->base->files, strref, name, object, &ent)) {
        strDup(&fname, ent->name);
        objRelease(&ent);
    } else {
        strDup(&fname, name);
    }

    OverlayFile* file = overlayfileCreate(fname, data);
    htInsertC(&pend->files, string, fname, object, &file);
    strDestroy(&fname);
}

// Makes everything in pend part of the overlay if ok, or else throws it away
static bool pendingFinish(Pending* pend, bool ok)
{
    Overlay* self = pend->overlay;
    if (ok) {
        uint64 size = self->size;
        foreach (hashtable, hti, pend->files) {
            OverlayFile* file = (OverlayFile*)htiVal(object, hti);
            OverlayFile* old  = NULL;
            if (htFind(self->files, string, file->name, object, &old, HT_Borrow))
                size -= old->data->len;
            size += file->data->len;
        }
        ok = size <= MAX_OVERLAY;
        if (ok)
            self->size = size;
        else
            strDup(pend->err, _S"the mods are too large together");
    }
    if (ok) {
        foreach (hashtable, hti, pend->files) {
            OverlayFile* file = (OverlayFile*)htiVal(object, hti);
            htInsert(&self->files, string, file->name, object, file);
        }
    }
    htDestroy(&pend->files);
    return ok;
}

static bool patchFile(Pending* pend, strref name, strref append)
{
    string text = 0, err = 0;
    bool ftl = false, ret = false;
    XmlNode *root = NULL, *mod = NULL;

    if (!currentText(pend, &text, name)) {
        failFile(pend, name, _S"it can't be read");
    } else if (!(root = xmlParse(text, &ftl, &err)) || !(mod = xmlParse(append, NULL, &err)) ||
               !xmlPatch(root, mod, &err)) {
        failFile(pend, name, err);
    } else {
        Buffer data = NULL;
        xmlWrite(&data, root, ftl);
        pendingAdd(pend, name, &data);
        ret = true;
    }

    xmlFree(&root);
    xmlFree(&mod);
    strDestroy(&text);
    strDestroy(&err);
    return ret;
}

// Repairs a file by reading and writing it
static bool rebuildFile(Pending* pend, strref name, strref text)
{
    string err    = 0;
    bool ftl      = false;
    XmlNode* root = xmlParse(text, &ftl, &err);
    bool ret      = !!root;
    if (root) {
        Buffer data = NULL;
        xmlWrite(&data, root, ftl);
        pendingAdd(pend, name, &data);
    } else {
        failFile(pend, name, err);
    }
    xmlFree(&root);
    strDestroy(&err);
    return ret;
}

// Takes away the XML declaration and <FTL> tags
// Returns true if there were any of those tags
static bool stripRoot(string* text)
{
    int32 start = strFind(*text, 0, _S"<?xml ");
    int32 end   = start < 0 ? -1 : strFind(*text, start, _S"?>");
    if (end >= 0)
        strErase(text, *text, start, end + 2);

    bool ret = strFind(*text, 0, _S"<FTL>") >= 0 || strFind(*text, 0, _S"</FTL>") >= 0;
    if (ret) {
        strReplace(text, *text, _S"<FTL>", NULL, 0);
        strReplace(text, *text, _S"</FTL>", NULL, 0);
    }
    return ret;
}

// Adds text to the end of a file as it is
static bool rawAppendFile(Pending* pend, strref name, strref append)
{
    string text = 0, extra = 0, whole = 0;
    if (!currentText(pend, &text, name))
        return failFile(pend, name, _S"it can't be read");

    bool ftl = stripRoot(&text);
    strDup(&extra, append);
    stripRoot(&extra);
    strNConcat(&whole,
               _S"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n",
               ftl ? _S"<FTL>\n" : NULL,
               text,
               _S"\n\n",
               extra,
               _S"\n",
               ftl ? _S"</FTL>\n" : NULL);

    Buffer data = NULL;
    modTextEncode(&data, whole);
    pendingAdd(pend, name, &data);
    strDestroy(&text);
    strDestroy(&extra);
    strDestroy(&whole);
    return true;
}

// What to do with a file of a mod, which the end of its name says
typedef enum ModAction {
    MOD_Copy,
    MOD_Text,
    MOD_Rebuild,
    MOD_Append,
    MOD_RawAppend,
    MOD_RawClobber,
} ModAction;

static const struct {
    const char* ext;
    const char* target;
    ModAction action;
} extensions[] = {
    { ".xml.append", ".xml", MOD_Append },         { ".append.xml", ".xml", MOD_Append },
    { ".xml.rawappend", ".xml", MOD_RawAppend },   { ".rawappend.xml", ".xml", MOD_RawAppend },
    { ".xml.rawclobber", ".xml", MOD_RawClobber }, { ".rawclobber.xml", ".xml", MOD_RawClobber },
    { ".xml", ".xml", MOD_Rebuild },               { ".txt", ".txt", MOD_Text },
};

// Changes name to that of the file it's for
static ModAction getAction(string* name)
{
    for (int i = 0; i < sizeof(extensions) / sizeof(extensions[0]); i++) {
        strref ext = (strref)extensions[i].ext;
        if (strEndsWithi(*name, ext)) {
            strSubStrI(name, 0, strLen(*name) - strLen(ext));
            strAppend(name, (strref)extensions[i].target);
            return extensions[i].action;
        }
    }
    return MOD_Copy;
}

static bool isJunk(strref path)
{
    string fname = 0;
    pathFilename(&fname, path);
    uint32 len = strLen(fname);
    bool ret   = len == 0 || strEndsWith(fname, _S".DS_Store") || strEqi(fname, _S"thumbs.db") ||
        strEq(fname, _S".dropbox") || strBeginsWith(fname, _S"~") || strEndsWith(fname, _S"~") ||
        (len > 1 && strBeginsWith(fname, _S"#") && strEndsWith(fname, _S"#"));
    strDestroy(&fname);
    return ret;
}

// Whether a file of a mod is for the game
static bool isWanted(strref path)
{
    static const char* dirs[] = { "audio/", "data/", "fonts/", "img/" };

    if (strEndsWith(path, _S"/") || isJunk(path))
        return false;
    for (int i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++) {
        if (strBeginsWith(path, (strref)dirs[i]))
            return true;
    }
    return false;
}

static bool addEntry(Pending* pend, strref path, Buffer* data, sa_string* warnings)
{
    string name = 0, text = 0;
    bool ret = true;

    strDup(&name, path);
    ModAction action = getAction(&name);
    if (action != MOD_Copy)
        modTextDecode(&text, (*data)->data, (*data)->len);

    if (action == MOD_Append || action == MOD_RawAppend) {
        if (!hasFile(pend, name)) {
            string warning = 0;
            strConcat(&warning, name, _S": FTL has no such file to add to");
            saPushC(warnings, string, &warning);
        } else if (action == MOD_Append) {
            ret = patchFile(pend, name, text);
        } else {
            ret = rawAppendFile(pend, name, text);
        }
    } else if (action == MOD_Rebuild) {
        ret = rebuildFile(pend, name, text);
    } else {
        if (action != MOD_Copy) {
            // FTL crashes when the lines of a ship's layout end in anything but CR-LF
            bufDestroy(data);
            modTextEncode(data, text);
        }
        pendingAdd(pend, name, data);
    }

    strDestroy(&name);
    strDestroy(&text);
    return ret;
}

bool Overlay_addMod(_In_ Overlay* self, VFS* vfs, _In_opt_ strref path, _Inout_ sa_string* warnings,
                    _Inout_ string* err)
{
    ZipFile* zip = zipfileOpen(vfs, path, err);
    if (!zip)
        return false;

    Pending pend;
    bool ok     = true;
    Buffer data = NULL;
    pendingInit(&pend, self, err);

    for (int32 i = 0; i < saSize(zip->entries) && ok; i++) {
        ZipEntry* ent = zip->entries.a[i];
        if (isWanted(ent->name))
            ok = zipfileRead(zip, ent, &data, err) && addEntry(&pend, ent->name, &data, warnings);
    }

    bufDestroy(&data);
    objRelease(&zip);
    return pendingFinish(&pend, ok);
}

bool Overlay_addPatch(_In_ Overlay* self, _In_opt_ strref name, _In_opt_ strref text,
                      _Inout_ string* err)
{
    Pending pend;
    pendingInit(&pend, self, err);
    return pendingFinish(&pend, patchFile(&pend, name, text));
}

bool Overlay_addFile(_In_ Overlay* self, _In_opt_ strref name, _Inout_ Buffer* data,
                     _Inout_ string* err)
{
    Pending pend;
    pendingInit(&pend, self, err);
    pendingAdd(&pend, name, data);
    return pendingFinish(&pend, true);
}

static bool writeFile(VFSFile* out, PkgDirEnt* ent, void* ctx)
{
    Overlay* self     = ctx;
    OverlayFile* file = NULL;
    size_t didwrite   = 0;
    if (!htFind(self->files, string, ent->name, object, &file, HT_Borrow))
        return false;
    return ent->size == 0 ||
        (vfsWrite(out, file->data->data, ent->size, &didwrite) && didwrite == ent->size);
}

bool Overlay_write(_In_ Overlay* self, VFS* vfs, _In_opt_ strref path)
{
    sa_PkgDirEnt ents;
    saInit(&ents, object, 32);
    foreach (hashtable, hti, self->files) {
        OverlayFile* file = (OverlayFile*)htiVal(object, hti);
        uint32 size       = (uint32)file->data->len;
        PkgDirEnt* ent    = pkgdirentCreate(file->name, 0, size, size);
        saPushC(&ents, object, &ent);
    }

    bool ret = pkgWrite(vfs, path, &ents, writeFile, self);
    saDestroy(&ents);
    return ret;
}

void Overlay_destroy(_In_ Overlay* self)
{
    // Autogen begins -----
    objRelease(&self->base);
    htDestroy(&self->files);
    // Autogen ends -------
}
// Autogen begins -----
// clang-format off
#include "mod/overlay.auto.inc"
// clang-format on
// Autogen ends -------
