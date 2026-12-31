#include "parts.h"
#include <cx/container.h>

SSDNode* partsCreate(void)
{
    return ssdCreateHashtable();
}

typedef struct Part {
    string install;
    int64 counter;
} Part;
saDeclare(Part);

static void partsList(sa_Part* out, SSDNode* parts)
{
    saInit(out, opaque(Part), 4);
    foreach (ssd, iter, idx, key, val, parts) {
        Part part = { 0 };
        // these come from files that others have written
        if (!stConvert(int64, &part.counter, stvar, *val) || part.counter <= 0 || strFind(key, 0, _S"/") >= 0)
            continue;
        strDup(&part.install, key);
        saPush(out, opaque, part);
    }
}

static void partsListDestroy(sa_Part* list)
{
    for (int32 i = 0; i < saSize(*list); i++) strDestroy(&list->a[i].install);
    saDestroy(list);
}

void partsRaise(SSDNode* parts, strref install, int64 counter)
{
    if (ssdVal(int64, parts, install, 0) < counter)
        ssdSet(parts, install, true, stvar(int64, counter));
}

void partsMerge(SSDNode* parts, _In_opt_ SSDNode* tree, _In_opt_ strref path)
{
    SSDNode* from = !tree ? NULL : strEmpty(path) ? objAcquire(tree) : ssdSubtree(tree, path, SSD_Create_None);
    if (!from)
        return;
    sa_Part list;
    partsList(&list, from);
    foreach (sarray, idx, Part, part, list) {
        partsRaise(parts, part.install, part.counter);
    }
    partsListDestroy(&list);
    objRelease(&from);
}

bool partsCovers(SSDNode* parts, SSDNode* other)
{
    bool ret = true;
    sa_Part list;
    partsList(&list, other);
    foreach (sarray, idx, Part, part, list) {
        ret = ret && ssdVal(int64, parts, part.install, 0) >= part.counter;
    }
    partsListDestroy(&list);
    return ret;
}

void partsStore(SSDNode* tree, strref path, SSDNode* parts)
{
    string name = 0;
    sa_Part list;
    partsList(&list, parts);
    ssdRemove(tree, path);
    foreach (sarray, idx, Part, part, list) {
        strNConcat(&name, path, _S"/", part.install);
        ssdSet(tree, name, true, stvar(int64, part.counter));
    }
    partsListDestroy(&list);
    strDestroy(&name);
}

int64 partsSum(SSDNode* parts)
{
    sa_Part list;
    int64 ret = 0;
    partsList(&list, parts);
    foreach (sarray, idx, Part, part, list) {
        ret += part.counter;
    }
    partsListDestroy(&list);
    return ret;
}

int32 partsCount(SSDNode* parts)
{
    return ssdCount(parts, NULL, false);
}
