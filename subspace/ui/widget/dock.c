// ==================== Auto-generated section begins ====================
// clang-format off
// Do not modify the contents of this section; any changes will be lost!
#include <cx/obj.h>
#include <cx/debug/assert.h>
#include <cx/obj/objstdif.h>
#include <cx/container.h>
#include <cx/string.h>
#include "ui/widget/dock.h"
// clang-format on
// ==================== Auto-generated section ends ======================
#include "ui/widget/colors.h"
#include "ui/widget/dropmark.h"
#include "ui/widget/uitext.h"

#define STRIP_HEIGHT 27
#define TAB_PADDING 7
#define SASH_SIZE 4
#define MIN_VALUE 0.2f
#define MAX_VALUE 0.8f
#define DRAG_DISTANCE 4

// How far from the edge of the dock a page goes beside all of it
#define EDGE_INSIDE 20
#define EDGE_INSIDE_TOP 8   // leaves most of the tabs there
#define EDGE_OUTSIDE 40
// Share of a node, from each edge, where a page goes beside it
#define SIDE_ZONE 0.25f

// Share of the space that a new node gets
#define SHARE_DOCK 0.3f
#define SHARE_NODE 0.5f

// ---- pages ----

_objfactory_guaranteed DockPage* DockPage_create(_In_opt_ strref name, _In_opt_ strref title,
                                                 CxUiWidget* widget)
{
    DockPage* self;
    self = objInstCreate(DockPage);

    strDup(&self->name, name);
    strDup(&self->title, title);
    self->widget = objAcquire(widget);

    objInstInit(self);
    return self;
}

void DockPage_destroy(_In_ DockPage* self)
{
    // Autogen begins -----
    strDestroy(&self->name);
    strDestroy(&self->title);
    objRelease(&self->widget);
    // Autogen ends -------
}

// ---- nodes ----

static int32 tabAt(DockNode* self, int32 x, int32 y)
{
    CxUiRect r = uiWidgetRect(CxUiWidget(self->strip));
    if (x < 0 || y < 0 || y >= r.h)
        return -1;
    foreach (sarray, idx, int32, right, self->tabx) {
        if (x < right)
            return idx < saSize(self->pages) ? idx : -1;
    }
    return -1;
}

static CxUiResult stripPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    DockNode* self = stvlNextPtr(cvars);
    CxUiDraw* d    = ev->draw;
    CxUiSize sz    = cxuiDrawSize(d);
    float32 scale  = cxuiDrawScale(d);
    CxUiFont* font = cxuiWidgetFont(self->strip);
    int32 active   = docknodeActive(self);
    int32 line = max((int32)scale, 1), pad = (int32)(TAB_PADDING * scale);
    int32 n = saSize(self->pages), total = 0;

    cxuiDrawFill(d, 0, 0, sz.w, sz.h, colorTabStrip);
    cxuiDrawFill(d, 0, sz.h - line, sz.w, line, colorBorder);

    foreach (sarray, idx, DockPage*, page, self->pages) {
        total += cxuiFontAdvance(font, page->title) + pad * 2 + line;
    }

    saClear(&self->tabx);
    int32 x = 0, sum = 0;
    foreach (sarray, idx, DockPage*, page, self->pages) {
        // all of them get narrower if there isn't room
        sum += cxuiFontAdvance(font, page->title) + pad * 2 + line;
        int32 right  = total > sz.w ? (int32)((int64)sz.w * sum / total) : sum;
        CxUiRect tab = { x, 0, right - x, sz.h };
        CxUiColor c  = colorTabText;

        if (idx == active) {
            cxuiDrawFill(d, tab.x, tab.y, tab.w, tab.h, colorBorder);
            int32 left = idx == 0 ? 0 : line;
            cxuiDrawFill(d, tab.x + left, line, tab.w - left - line, tab.h - line, colorPanel);
            c = colorText;
        } else if (idx == self->hover) {
            c = colorTabHover;
        }
        uiTextDrawFit(d,
                      font,
                      (CxUiRect){ tab.x + pad, 0, tab.w - pad * 2 + line, tab.h },
                      page->title,
                      CXUI_TEXT_Left | CXUI_TEXT_Middle,
                      c);
        saPush(&self->tabx, int32, right);
        x = right;
    }

    if (self->isdrop) {
        // where the tab would go
        if (self->dropat >= 0 && self->dropat < n)
            x = self->dropat > 0 ? self->tabx.a[self->dropat - 1] : 0;
        cxuiDrawFill(d, x, 0, line * 3, sz.h, colorDrop);
    }

    return CXUI_Handled;
}

static void endDrag(DockNode* self)
{
    self->dock->dragging = false;
    objRelease(&self->dock->drag);
    dockSetDrop(self->dock, DockNodeNone, DOCK_Into, -1);
    cxuiCanvasSetCursor(self->strip, CXUI_CURSOR_Arrow);
}

static CxUiResult stripMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    DockNode* self = stvlNextPtr(cvars);
    Dock* dock     = self->dock;
    int32 tab      = ev->action == CXUI_MOUSE_Leave ? -1 : tabAt(self, ev->x, ev->y);

    if (tab != self->hover) {
        self->hover = tab;
        cxuiCanvasInvalidateAll(self->strip);
    }

    if (ev->button == CXUI_BTN_Left && ev->action == CXUI_MOUSE_Up) {
        DockPage* page = dock->dragging ? objAcquire(dock->drag) : NULL;
        DockNode* to   = objAcquire(dock->drop);
        DockSide side  = dock->dropside;
        int32 at       = to ? to->dropat : -1;

        endDrag(self);

        // this may be the end of the node
        if (page && (to || side != DOCK_Into) && !(ev->flags & CXUI_MOUSE_CaptureLost)) {
            if (side == DOCK_Into)
                dockPlace(dock, to, at, page);
            else
                dockPlaceBeside(dock, to, side, page);
            dock->changed(dock->ctx);
        }
        objRelease(&page);
        objRelease(&to);
    } else if (ev->button == CXUI_BTN_Left && tab >= 0) {
        docknodeSetActive(self, tab);
        objRelease(&dock->drag);
        dock->drag     = objAcquire(self->pages.a[tab]);
        dock->dragx    = ev->x;
        dock->dragy    = ev->y;
        dock->dragging = false;
    } else if (ev->button == CXUI_BTN_Right && ev->action == CXUI_MOUSE_Up && tab >= 0) {
        dock->menu(dock->ctx, self, self->pages.a[tab], CxUiWidget(self->strip), ev->x, ev->y);
    } else if (ev->action == CXUI_MOUSE_Move && dock->drag) {
        int32 dist = cxuiPx(self->strip, DRAG_DISTANCE);
        if (abs(ev->x - dock->dragx) >= dist || abs(ev->y - dock->dragy) >= dist) {
            dock->dragging = true;
        }
        if (dock->dragging) {
            CxUiRect r = uiWidgetRect(CxUiWidget(self->strip));
            dockDragTo(dock, r.x + ev->x, r.y + ev->y);
            bool can = dock->drop || dock->dropside != DOCK_Into;
            cxuiCanvasSetCursor(self->strip, can ? CXUI_CURSOR_Move : CXUI_CURSOR_NotAllowed);
        }
    }

    return CXUI_Handled;
}

static CxUiResult stripKey(stvlist* cvars, CxUiKeyEvent* ev)
{
    DockNode* self = stvlNextPtr(cvars);
    int32 active   = docknodeActive(self);

    if (!ev->down)
        return CXUI_Default;

    if (ev->key == CXUI_KEY_Escape && self->dock->dragging) {
        endDrag(self);
    } else if (ev->key == CXUI_KEY_Left && active > 0) {
        docknodeSetActive(self, active - 1);
    } else if (ev->key == CXUI_KEY_Right && active < saSize(self->pages) - 1) {
        docknodeSetActive(self, active + 1);
    } else {
        return CXUI_Default;
    }

    return CXUI_Handled;
}

static CxUiResult emptyPaint(stvlist* cvars, CxUiPaintEvent* ev)
{
    CxUiSize sz = cxuiDrawSize(ev->draw);
    int32 line  = max((int32)cxuiDrawScale(ev->draw), 1);

    cxuiDrawFill(ev->draw, 0, 0, sz.w, sz.h, colorPanel);
    cxuiDrawFrame(ev->draw, 0, 0, sz.w, sz.h, line, colorBorder);

    return CXUI_Handled;
}

static CxUiResult emptyMouse(stvlist* cvars, CxUiMouseEvent* ev)
{
    DockNode* self = stvlNextPtr(cvars);

    if (ev->button == CXUI_BTN_Right && ev->action == CXUI_MOUSE_Up)
        self->dock->menu(self->dock->ctx, self, NULL, self->widget, ev->x, ev->y);

    return CXUI_Handled;
}

static CxUiResult splitChange(stvlist* cvars, CxUiChangeEvent* ev)
{
    DockNode* self = stvlNextPtr(cvars);
    float32 val    = docknodeValue(self);

    if (val < MIN_VALUE || val > MAX_VALUE)
        docknodeSetValue(self, val);
    self->dock->changed(self->dock->ctx);

    return CXUI_Handled;
}

static void makeTabs(DockNode* self)
{
    self->strip = cxuiCanvasCreate(NULL);
    cxuiWidgetSetNaturalSize(self->strip, cxuiLen(0), cxuiLen(STRIP_HEIGHT));
    cxuiWidgetSetExpand(self->strip, CXUI_EXPAND_H);
    cxuiOnPaint(self->strip, stripPaint, stvar(ptr, self));
    cxuiOnMouse(self->strip, stripMouse, stvar(ptr, self));
    cxuiOnKey(self->strip, stripKey, stvar(ptr, self));

    self->zbox = cxuiZBoxCreate(NULL);
    cxuiWidgetSetExpand(self->zbox, CXUI_EXPAND_Both);

    // the rest of the outline that begins at the bottom of the strip
    CxUiPanel* outline = cxuiPanelCreate(
        &(CxUiPanelDesc){ .margin = { 1, 0, 1, 1 }, .bg = colorBorder });
    cxuiContainerAppend(outline, self->zbox);

    CxUiBox* box = cxuiBoxCreate(&(CxUiBoxDesc){ .orient = CXUI_ORIENT_V });
    cxuiContainerAppend(box, self->strip);
    cxuiContainerAppend(box, outline);
    objRelease(&outline);

    CxUiPanel* panel = cxuiPanelCreate(&(CxUiPanelDesc){ .bg = colorPanel });
    cxuiContainerAppend(panel, box);
    objRelease(&box);
    self->widget = CxUiWidget(panel);
}

static void makeEmpty(DockNode* self)
{
    CxUiCanvas* cv = cxuiCanvasCreate(NULL);
    cxuiOnPaint(cv, emptyPaint, stvar(ptr, self));
    cxuiOnMouse(cv, emptyMouse, stvar(ptr, self));
    self->widget = CxUiWidget(cv);
}

static void makeSplit(DockNode* self)
{
    CxUiSplit* split = cxuiSplitCreate(
        &(CxUiSplitDesc){ .orient = self->vertical ? CXUI_ORIENT_H : CXUI_ORIENT_V,
                          .value  = 0.5f,
                          .sash   = SASH_SIZE });
    cxuiSashSetColor(cxuiSplitSash(split), colorSash);
    cxuiOnChange(split, splitChange, stvar(ptr, self));
    self->widget = CxUiWidget(split);
}

_objfactory_guaranteed DockNode* DockNode_create(Dock* dock, DockNodeType type, bool vertical)
{
    DockNode* self;
    self = objInstCreate(DockNode);

    self->dock     = dock;
    self->type     = type;
    self->vertical = vertical;
    self->hover    = -1;
    self->dropat   = -1;

    if (type == DOCK_Tabs)
        makeTabs(self);
    else if (type == DOCK_Split)
        makeSplit(self);
    else
        makeEmpty(self);
    cxuiWidgetSetExpand(self->widget, CXUI_EXPAND_Both);

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool DockNode_init(_In_ DockNode* self)
{
    // Autogen begins -----
    saInit(&self->pages, object, 1);
    saInit(&self->tabx, int32, 1);
    return true;
    // Autogen ends -------
}

void DockNode_setValue(_In_ DockNode* self, float32 value)
{
    if (self->type == DOCK_Split)
        cxuiSplitSetValue((CxUiSplit*)self->widget, clamp(value, MIN_VALUE, MAX_VALUE));
}

float32 DockNode_value(_In_ DockNode* self)
{
    return self->type == DOCK_Split ? cxuiSplitValue((CxUiSplit*)self->widget) : 0;
}

void DockNode_setChildren(_In_ DockNode* self, DockNode* first, DockNode* second)
{
    devAssert(self->type == DOCK_Split && !self->first && !self->second);

    self->first   = objAcquire(first);
    self->second  = objAcquire(second);
    first->parent = second->parent = self;
    cxuiContainerAppend(self->widget, first->widget);
    cxuiContainerAppend(self->widget, second->widget);
}

bool DockNode_insert(_In_ DockNode* self, int32 at, DockPage* page)
{
    if (self->type != DOCK_Tabs || page->node)
        return false;

    int32 n = saSize(self->pages);
    if (at < 0 || at > n)
        at = n;

    saInsert(&self->pages, at, object, page);
    page->node = self;
    cxuiContainerInsert(self->zbox, page->widget, at);
    cxuiCanvasInvalidateAll(self->strip);
    return true;
}

int32 DockNode_active(_In_ DockNode* self)
{
    return self->type == DOCK_Tabs ? cxuiZBoxActive(self->zbox) : -1;
}

void DockNode_setActive(_In_ DockNode* self, int32 at)
{
    if (self->type != DOCK_Tabs)
        return;

    cxuiZBoxSetActive(self->zbox, at);
    cxuiCanvasInvalidateAll(self->strip);
}

// Takes a page off its tab, leaving the page's widget to be used again
static void takeOut(DockPage* page)
{
    DockNode* node = page->node;
    if (!node)
        return;

    cxuiContainerDetach(node->zbox, page->widget);
    page->node = NULL;
    cxuiCanvasInvalidateAll(node->strip);
    saFindRemove(&node->pages, object, page);
}

void DockNode_destroy(_In_ DockNode* self)
{
    while (saSize(self->pages) > 0) {
        takeOut(self->pages.a[0]);
    }
    cxuiDestroy(self->widget);
    // Autogen begins -----
    objRelease(&self->widget);
    objRelease(&self->first);
    objRelease(&self->second);
    saDestroy(&self->pages);
    saDestroy(&self->tabx);
    objRelease(&self->strip);
    objRelease(&self->zbox);
    // Autogen ends -------
}

// ---- the dock ----

_objfactory_guaranteed Dock* Dock_create(void* ctx, dockMenuFn menu, dockChangedFn changed)
{
    Dock* self;
    self = objInstCreate(Dock);

    self->ctx     = ctx;
    self->menu    = menu;
    self->changed = changed;
    self->box     = cxuiBoxCreate(NULL);
    cxuiWidgetSetExpand(self->box, CXUI_EXPAND_Both);

    objInstInit(self);
    return self;
}

_objinit_guaranteed bool Dock_init(_In_ Dock* self)
{
    // Autogen begins -----
    saInit(&self->pages, object, 1);
    return true;
    // Autogen ends -------
}

void Dock_addPage(_In_ Dock* self, _In_opt_ strref name, _In_opt_ strref title, CxUiWidget* widget)
{
    DockPage* page = dockpageCreate(name, title, widget);
    saPushC(&self->pages, object, &page);
}

_Ret_opt_valid_ DockPage* Dock_page(_In_ Dock* self, _In_opt_ strref name)
{
    foreach (sarray, idx, DockPage*, page, self->pages) {
        if (strEq(page->name, name))
            return page;
    }
    return NULL;
}

void Dock_setRoot(_In_ Dock* self, DockNode* root)
{
    if (self->root) {
        dockReplace(self, self->root, root);
        return;
    }
    self->root = objAcquire(root);
    cxuiContainerAppend(self->box, root->widget);
}

// Puts another node in a node's place. The old one is only taken out, so it can be used elsewhere.
void Dock_replace(_In_ Dock* self, DockNode* old, DockNode* with)
{
    DockNode* parent = old->parent;
    objAcquire(old);
    objAcquire(with);

    if (!parent) {
        cxuiContainerDetach(self->box, old->widget);
        cxuiContainerAppend(self->box, with->widget);
        objRelease(&self->root);
        self->root = objAcquire(with);
    } else {
        DockNode** child = parent->first == old ? &parent->first : &parent->second;
        cxuiContainerDetach(parent->widget, old->widget);
        cxuiContainerInsert(parent->widget, with->widget, child == &parent->first ? 0 : 1);
        objRelease(child);
        *child = objAcquire(with);
    }
    old->parent  = NULL;
    with->parent = parent;

    objRelease(&old);
    objRelease(&with);
}

static void setEmptyRoot(Dock* self)
{
    DockNode* empty = docknodeCreate(self, DOCK_Empty, false);
    dockSetRoot(self, empty);
    objRelease(&empty);
}

// Closes a node whose last page may have been taken out
static void emptied(Dock* self, DockNode* node)
{
    if (!node || node->type != DOCK_Tabs || saSize(node->pages) > 0)
        return;

    if (node->parent)
        dockRemoveNode(self, node);
    else
        setEmptyRoot(self);
}

void Dock_place(_In_ Dock* self, DockNode* node, int32 at, DockPage* page)
{
    DockNode* from = objAcquire(page->node);
    DockNode* to   = NULL;
    objAcquire(page);

    if (node->type == DOCK_Empty) {
        to = docknodeCreate(self, DOCK_Tabs, false);
        dockReplace(self, node, to);
    } else {
        to = objAcquire(node);
    }

    if (from == to) {
        int32 old = saFind(to->pages, object, page);
        if (at > old)
            at--;
    }
    takeOut(page);
    if (docknodeInsert(to, at, page))
        docknodeSetActive(to, saFind(to->pages, object, page));
    emptied(self, from);

    objRelease(&page);
    objRelease(&from);
    objRelease(&to);
}

bool Dock_canPlaceBeside(_In_ Dock* self, DockNode* node, DockPage* page)
{
    if (!node)
        node = self->root;

    // the only page of a node would leave nothing to be beside of
    return node != page->node || saSize(node->pages) > 1;
}

static bool sideIsFirst(DockSide side)
{
    return side == DOCK_Left || side == DOCK_Above;
}

static bool sideIsVertical(DockSide side)
{
    return side == DOCK_Left || side == DOCK_Right;
}

void Dock_placeBeside(_In_ Dock* self, DockNode* node, DockSide side, DockPage* page)
{
    if (side == DOCK_Into || !dockCanPlaceBeside(self, node, page))
        return;

    float32 share   = node ? SHARE_NODE : SHARE_DOCK;
    DockNode* by    = objAcquire(node ? node : self->root);
    DockNode* from  = objAcquire(page->node);
    DockNode* split = docknodeCreate(self, DOCK_Split, sideIsVertical(side));
    DockNode* tabs  = docknodeCreate(self, DOCK_Tabs, false);
    objAcquire(page);

    dockReplace(self, by, split);
    if (sideIsFirst(side)) {
        docknodeSetValue(split, share);
        docknodeSetChildren(split, tabs, by);
    } else {
        docknodeSetValue(split, 1 - share);
        docknodeSetChildren(split, by, tabs);
    }

    takeOut(page);
    docknodeInsert(tabs, -1, page);
    docknodeSetActive(tabs, 0);
    emptied(self, from);

    objRelease(&page);
    objRelease(&tabs);
    objRelease(&split);
    objRelease(&from);
    objRelease(&by);
}

// Finds the first empty node, or if there is none, the largest one with tabs
static void findRoom(DockNode* node, DockNode** best, int64* bestarea)
{
    if (!node || (*best && (*best)->type == DOCK_Empty))
        return;

    if (node->type == DOCK_Split) {
        findRoom(node->first, best, bestarea);
        findRoom(node->second, best, bestarea);
        return;
    }

    CxUiRect r = uiWidgetRect(node->widget);
    int64 area = (int64)r.w * r.h;
    if (node->type == DOCK_Empty || area > *bestarea) {
        *best     = node;
        *bestarea = area;
    }
}

void Dock_showPage(_In_ Dock* self, DockPage* page)
{
    if (page->node) {
        docknodeSetActive(page->node, saFind(page->node->pages, object, page));
        return;
    }

    DockNode* node = NULL;
    int64 area     = -1;
    findRoom(self->root, &node, &area);
    if (node)
        dockPlace(self, node, -1, page);
}

void Dock_removePage(_In_ Dock* self, DockPage* page)
{
    DockNode* from = objAcquire(page->node);
    takeOut(page);
    emptied(self, from);
    objRelease(&from);
}

void Dock_clear(_In_ Dock* self)
{
    foreach (sarray, idx, DockPage*, page, self->pages) {
        takeOut(page);
    }
    setEmptyRoot(self);
}

void Dock_removeNode(_In_ Dock* self, DockNode* node)
{
    DockNode* split = node->parent;
    if (!split || node->type == DOCK_Split || saSize(node->pages) > 0)
        return;

    DockNode* other = objAcquire(split->first == node ? split->second : split->first);
    cxuiContainerDetach(split->widget, other->widget);
    objRelease(split->first == other ? &split->first : &split->second);
    dockReplace(self, split, other);
    objRelease(&other);
}

// The part of a node that is below its tabs
static CxUiRect contentRect(DockNode* node)
{
    CxUiRect r = uiWidgetRect(node->widget);
    if (node->type == DOCK_Tabs) {
        int32 h = min(uiWidgetRect(CxUiWidget(node->strip)).h, r.h);
        r.y += h;
        r.h -= h;
    }
    return r;
}

// Covers the area that the tab being dragged would get
static void markDrop(Dock* self)
{
    if (!self->drop && self->dropside == DOCK_Into) {
        uiDropMarkHide();
        return;
    }

    if (self->dropside == DOCK_Into) {
        uiDropMarkShow(contentRect(self->drop));
        return;
    }

    CxUiRect r    = uiWidgetRect(self->drop ? self->drop->widget : CxUiWidget(self->box));
    float32 share = self->drop ? SHARE_NODE : SHARE_DOCK;
    if (sideIsVertical(self->dropside)) {
        int32 w = (int32)(r.w * share);
        if (!sideIsFirst(self->dropside))
            r.x += r.w - w;
        r.w = w;
    } else {
        int32 h = (int32)(r.h * share);
        if (!sideIsFirst(self->dropside))
            r.y += r.h - h;
        r.h = h;
    }
    uiDropMarkShow(r);
}

static void redrawStrip(DockNode* node)
{
    if (node->type == DOCK_Tabs)
        cxuiCanvasInvalidateAll(node->strip);
}

// Shows where the tab being dragged would go
// @param node NULL and side DOCK_Into for nowhere
void Dock_setDrop(_In_ Dock* self, DockNode* node, DockSide side, int32 at)
{
    if (self->drop == node && self->dropside == side && (!node || node->dropat == at))
        return;

    if (self->drop) {
        self->drop->isdrop = false;
        redrawStrip(self->drop);
        objRelease(&self->drop);
    }
    self->dropside = side;
    if (node) {
        self->drop   = objAcquire(node);
        node->isdrop = side == DOCK_Into;
        node->dropat = at;
        redrawStrip(node);
    }
    markDrop(self);
}

// The side of the whole dock that a place is at, DOCK_Into for none
static DockSide dockSideAt(Dock* self, int32 x, int32 y)
{
    CxUiRect r    = uiWidgetRect(CxUiWidget(self->box));
    int32 outside = cxuiPx(self->box, EDGE_OUTSIDE);
    int32 inside  = cxuiPx(self->box, EDGE_INSIDE);
    // from each side to the place, and how far in it counts, in the order of DockSide
    int32 dist[]  = { x - r.x, r.x + r.w - 1 - x, y - r.y, r.y + r.h - 1 - y };
    int32 limit[] = { inside, inside, cxuiPx(self->box, EDGE_INSIDE_TOP), inside };

    DockSide ret  = DOCK_Into;
    int32 closest = 0;
    for (int32 i = 0; i < 4; i++) {
        if (dist[i] < -outside)
            return DOCK_Into;
        if (dist[i] < limit[i] && (ret == DOCK_Into || dist[i] < closest)) {
            ret     = (DockSide)(DOCK_Left + i);
            closest = dist[i];
        }
    }
    return ret;
}

// The side of a node that a place in it is at, DOCK_Into for the middle
static DockSide nodeSideAt(DockNode* node, int32 x, int32 y)
{
    CxUiRect r = contentRect(node);
    if (r.w <= 0 || r.h <= 0)
        return DOCK_Into;

    float32 fx     = (float32)(x - r.x) / r.w;
    float32 fy     = (float32)(y - r.y) / r.h;
    float32 dist[] = { fx, 1 - fx, fy, 1 - fy };

    DockSide ret    = DOCK_Into;
    float32 closest = SIDE_ZONE;
    for (int32 i = 0; i < 4; i++) {
        if (dist[i] < closest) {
            ret     = (DockSide)(DOCK_Left + i);
            closest = dist[i];
        }
    }
    return ret;
}

// Finds where the tab being dragged would go, for a place in the window in physical pixels
void Dock_dragTo(_In_ Dock* self, int32 x, int32 y)
{
    DockSide side = dockSideAt(self, x, y);
    if (side != DOCK_Into && dockCanPlaceBeside(self, DockNodeNone, self->drag)) {
        dockSetDrop(self, DockNodeNone, side, -1);
        return;
    }

    DockNode* to = dockNodeAt(self, x, y);
    int32 at     = -1;
    side         = DOCK_Into;
    if (to && to->type == DOCK_Tabs) {
        CxUiRect r = uiWidgetRect(CxUiWidget(to->strip));
        if (y < r.y + r.h)
            at = tabAt(to, x - r.x, y - r.y);
        else if (dockCanPlaceBeside(self, to, self->drag))
            side = nodeSideAt(to, x, y);
    }
    dockSetDrop(self, to, side, at);
}

static DockNode* findNode(DockNode* node, int32 x, int32 y)
{
    if (!node)
        return NULL;
    if (node->type == DOCK_Split) {
        DockNode* ret = findNode(node->first, x, y);
        return ret ? ret : findNode(node->second, x, y);
    }

    CxUiRect r = uiWidgetRect(node->widget);
    return (x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h) ? node : NULL;
}

// The tabs or empty node at a place in the window, in physical pixels
_Ret_opt_valid_ DockNode* Dock_nodeAt(_In_ Dock* self, int32 x, int32 y)
{
    return findNode(self->root, x, y);
}

void Dock_destroy(_In_ Dock* self)
{
    cxuiDestroy(self->box);
    // Autogen begins -----
    objRelease(&self->box);
    objRelease(&self->root);
    saDestroy(&self->pages);
    objRelease(&self->drag);
    objRelease(&self->drop);
    // Autogen ends -------
}

// Autogen begins -----
// clang-format off
#include "ui/widget/dock.auto.inc"
// clang-format on
// Autogen ends -------
