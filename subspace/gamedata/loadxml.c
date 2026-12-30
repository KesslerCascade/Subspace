#include "gamedata/loadxml.h"
#include <cx/buffer.h>
#include <cx/format.h>
#include <cx/fs.h>
#include <cx/log.h>
#include <mod/modtext.h>

#define MAX_XML 0x4000000   // the largest in FTL is 1.2 MB

static bool readFile(VFS* vfs, strref fname, Buffer* out)
{
    FSStat stat;
    size_t didread = 0;
    VFSFile* file  = NULL;
    if (vfsStat(vfs, fname, &stat) != FS_File || stat.size > MAX_XML ||
        !(file = vfsOpen(vfs, fname, FS_Read)))
        return false;

    uint8* data = bufReserve(out, (size_t)stat.size + 1);
    bool ret    = vfsRead(file, data, (size_t)stat.size, &didread) && didread == stat.size;
    (*out)->len = didread;
    fileClose(&file);
    return ret;
}

XmlNode* gamedataLoadXml(VFS* vfs, _In_opt_ strref fname)
{
    XmlNode* ret = NULL;
    Buffer data  = NULL;
    string text = 0, err = 0;

    if (readFile(vfs, fname, &data)) {
        modTextDecode(&text, data->data, data->len);
        ret = xmlParse(text, NULL, &err);
    }
    if (!ret)
        logFmt(Warn,
               _S"Could not read ${string}: ${string}",
               stvar(strref, fname),
               stvar(strref, strEmpty(err) ? _S"the file can't be opened" : (strref)err));

    bufDestroy(&data);
    strDestroy(&text);
    strDestroy(&err);
    return ret;
}

_Ret_opt_valid_ strref gamedataElementText(XmlNode* node)
{
    for (XmlNode* child = node->first; child; child = child->next) {
        if (child->kind == XML_Text)
            return child->text;
    }
    return NULL;
}
