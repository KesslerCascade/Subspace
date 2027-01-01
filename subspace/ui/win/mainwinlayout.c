#include <cx/container.h>
#include "ui/subspaceui.h"
#include "ui/win/mainwin.h"

// The split positions in the settings are in thousandths
#define SPLIT_UNITS 1000

// Adds a panel, unless it doesn't exist or is already somewhere else
static void addPanel(Dock* dock, DockNode* tabs, strref name)
{
    DockPage* page = dockPage(dock, name);
    if (page)
        docknodeInsert(tabs, -1, page);
}

// @return NULL if none of the panels that were there exist now
static DockNode* loadLayoutNode(Dock* dock, SSDNode* node, SSDLockState* _ssdCurrentLockState)
{
    DockNode* ret = NULL;
    string ltype  = 0;
    bool gone     = false;

    if (!node)
        return docknodeCreate(dock, DOCK_Empty, false);

    ssdLockedTransaction(node)
    {
        ssdStringOut(node, _S"type", &ltype);
        if (strEq(ltype, _S"split")) {
            DockNode* first  = loadLayoutNode(dock,
                                             ssdSubtreeB(node, _S"first"),
                                             _ssdCurrentLockState);
            DockNode* second = loadLayoutNode(dock,
                                              ssdSubtreeB(node, _S"second"),
                                              _ssdCurrentLockState);
            if (first && second) {
                ret = docknodeCreate(dock, DOCK_Split, ssdVal(bool, node, _S"vertical", false));

                int32 size = ssdVal(int32, node, _S"size", 0);
                if (size > 0)
                    docknodeSetValue(ret, (float32)size / SPLIT_UNITS);
                docknodeSetChildren(ret, first, second);
            } else {
                // the other one gets the space
                ret  = objAcquire(first ? first : second);
                gone = !ret;
            }
            objRelease(&first);
            objRelease(&second);
        } else if (strEq(ltype, _S"tabs")) {
            sa_string tabnames;
            saInit(&tabnames, string, 8);
            ssdExportTypedArray(node, _S"panels", string, &tabnames, true);

            ret = docknodeCreate(dock, DOCK_Tabs, false);
            foreach (sarray, idx, string, tabname, tabnames) {
                // shim for compat with alpha versions
                addPanel(dock, ret, strEq(tabname, _S"notableevent") ? _S"runsummary" : tabname);
            }
            gone = saSize(tabnames) > 0 && saSize(ret->pages) == 0;
            saDestroy(&tabnames);
        }
    }
    strDestroy(&ltype);

    // tabs without a panel can't be seen or clicked on
    if (ret && ret->type == DOCK_Tabs && saSize(ret->pages) == 0)
        objRelease(&ret);

    return ret || gone ? ret : docknodeCreate(dock, DOCK_Empty, false);
}

static DockNode* makeSplit(Dock* dock, bool vertical, float32 value, DockNode* first, DockNode* second)
{
    DockNode* ret = docknodeCreate(dock, DOCK_Split, vertical);
    docknodeSetValue(ret, value);
    docknodeSetChildren(ret, first, second);
    objRelease(&first);
    objRelease(&second);
    return ret;
}

static DockNode* defaultLayout(Dock* dock)
{
    DockNode* info    = docknodeCreate(dock, DOCK_Tabs, false);
    DockNode* graphs  = docknodeCreate(dock, DOCK_Tabs, false);
    DockNode* summary = docknodeCreate(dock, DOCK_Tabs, false);

    addPanel(dock, info, _S"gameinfo");
    addPanel(dock, graphs, _S"scrapgraph");
    addPanel(dock, graphs, _S"hullgraph");
    addPanel(dock, graphs, _S"streak");
    addPanel(dock, graphs, _S"notes");
    addPanel(dock, graphs, _S"sectordetail");
    addPanel(dock, summary, _S"runsummary");

    return makeSplit(dock, true, 0.7f, makeSplit(dock, false, 0.4f, info, graphs), summary);
}

void MainWin_loadLayout(_In_ MainWin* self)
{
    SSDNode* layout = ssdSubtree(self->ss->settings, _S"ui/layout", SSD_Create_None);
    DockNode* root  = layout ? loadLayoutNode(self->dock, layout, NULL) : NULL;
    if (!root)
        root = defaultLayout(self->dock);

    dockSetRoot(self->dock, root);
    objRelease(&root);
    objRelease(&layout);
}

void MainWin_resetLayout(_In_ MainWin* self)
{
    dockClear(self->dock);
    DockNode* root = defaultLayout(self->dock);
    dockSetRoot(self->dock, root);
    objRelease(&root);
    mainwinSetLayoutDirty(self);
}

static void saveLayoutNode(SSDNode* node, DockNode* in, SSDLockState* _ssdCurrentLockState)
{
    ssdLockedTransaction(node)
    {
        if (in->type == DOCK_Split) {
            ssdSet(node, _S"type", false, stvar(strref, _S"split"));
            if (in->vertical)
                ssdSet(node, _S"vertical", false, stvar(bool, true));
            ssdSet(node,
                   _S"size",
                   false,
                   stvar(int32, (int32)(docknodeValue(in) * SPLIT_UNITS + 0.5f)));

            SSDNode* chld = ssdSubtree(node, _S"first", SSD_Create_Hashtable);
            saveLayoutNode(chld, in->first, _ssdCurrentLockState);
            objRelease(&chld);
            chld = ssdSubtree(node, _S"second", SSD_Create_Hashtable);
            saveLayoutNode(chld, in->second, _ssdCurrentLockState);
            objRelease(&chld);
        } else if (in->type == DOCK_Tabs) {
            ssdSet(node, _S"type", false, stvar(strref, _S"tabs"));

            sa_string tabnames;
            saInit(&tabnames, string, 8);
            foreach (sarray, idx, DockPage*, page, in->pages) {
                saPush(&tabnames, string, page->name);
            }
            ssdImportTypedArray(node, _S"panels", string, tabnames);
            saDestroy(&tabnames);
        } else {
            ssdSet(node, _S"type", false, stvar(strref, _S"empty"));
        }
    }
}

void MainWin_saveLayout(_In_ MainWin* self)
{
    SSDNode* sets = self->ss->settings;
    if (self->size.w != MAINWIN_DEFAULT_WIDTH || self->size.h != MAINWIN_DEFAULT_HEIGHT) {
        ssdSet(sets, _S"ui/size/width", true, stvar(int32, self->size.w));
        ssdSet(sets, _S"ui/size/height", true, stvar(int32, self->size.h));
    }

    ssdRemove(sets, _S"ui/layout");
    SSDNode* layout = ssdSubtree(sets, _S"ui/layout", SSD_Create_Hashtable);
    if (!layout)
        return;
    saveLayoutNode(layout, self->dock->root, NULL);
    objRelease(&layout);
}
