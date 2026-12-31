#include "ui/widget/uimenu.h"
#include <cx/container.h>
#include "ui/widget/uitext.h"
#include "uigtk.h"

#define MENU_GROUP  "uimenu"
#define MENU_CHOOSE MENU_GROUP ".choose"
// there is no such action, which grays an item
#define MENU_OFF    MENU_GROUP ".off"
// each item with a check mark has an action of its own, which holds whether it is checked
#define MENU_CHECK  "check%d"

struct UiMenu {
    GMenu* menu;
    GMenu* section;   // the last one, between two separators
    sa_int32 checked;     // ids of items with a check mark
    sa_int32 unchecked;   // and of those that could have one
    int32 choice;
    bool closed;
};

UiMenu* uiMenuCreate(void)
{
    UiMenu* ret = xaAllocStruct(UiMenu, XA_Zero);
    ret->menu   = g_menu_new();
    saInit(&ret->checked, int32, 0);
    saInit(&ret->unchecked, int32, 0);
    uiMenuAddSeparator(ret);
    return ret;
}

// & is before the mnemonic, for GTK it's _
static void gtkTitle(string* out, strref title)
{
    strClear(out);
    foreach (string, it, title) {
        for (uint32 i = 0; i < it.len; i++) {
            char c = (char)it.bytes[i];
            strAppend(out, c == '&' ? _S"_" : (c == '_' ? _S"__" : (strref)(char[2]){ c, 0 }));
        }
    }
}

void uiMenuAdd(UiMenu* menu, int32 id, strref title, bool enabled)
{
    string text = 0;
    gtkTitle(&text, title);
    GMenuItem* item = g_menu_item_new(strC(text), NULL);
    g_menu_item_set_action_and_target(item, enabled ? MENU_CHOOSE : MENU_OFF, "i", (gint32)id);
    g_menu_append_item(menu->section, item);
    g_object_unref(item);
    strDestroy(&text);
}

void uiMenuAddCheck(UiMenu* menu, int32 id, strref title, bool checked)
{
    char action[64];
    snprintf(action, sizeof(action), MENU_GROUP "." MENU_CHECK, id);

    string text = 0;
    gtkTitle(&text, title);
    g_menu_append(menu->section, strC(text), action);
    if (checked)
        saPush(&menu->checked, int32, id);
    else
        saPush(&menu->unchecked, int32, id);
    strDestroy(&text);
}

void uiMenuAddSeparator(UiMenu* menu)
{
    g_clear_object(&menu->section);
    menu->section = g_menu_new();
    g_menu_append_section(menu->menu, NULL, G_MENU_MODEL(menu->section));
}

void uiMenuAddSub(UiMenu* menu, strref title, UiMenu* sub, bool enabled)
{
    if (!enabled) {
        // a submenu can't be grayed itself
        uiMenuAdd(menu, 0, title, false);
        uiMenuDestroy(sub);
        return;
    }

    string text = 0;
    gtkTitle(&text, title);
    g_menu_append_submenu(menu->section, strC(text), G_MENU_MODEL(sub->menu));
    strDestroy(&text);
    foreach (sarray, idx, int32, id, sub->checked) {
        saPush(&menu->checked, int32, id);
    }
    foreach (sarray, idx, int32, id, sub->unchecked) {
        saPush(&menu->unchecked, int32, id);
    }
    // the model has its own reference
    uiMenuDestroy(sub);
}

static void onChoose(GSimpleAction* action, GVariant* id, gpointer menu)
{
    ((UiMenu*)menu)->choice = g_variant_get_int32(id);
}

static void onCheck(GSimpleAction* action, GVariant* param, gpointer menu)
{
    ((UiMenu*)menu)->choice = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(action), "id"));
}

static void addChecks(UiMenu* menu, GSimpleActionGroup* actions, sa_int32 ids, bool checked)
{
    foreach (sarray, idx, int32, id, ids) {
        char name[32];
        snprintf(name, sizeof(name), MENU_CHECK, id);
        GSimpleAction* check = g_simple_action_new_stateful(name, NULL, g_variant_new_boolean(checked));
        g_object_set_data(G_OBJECT(check), "id", GINT_TO_POINTER(id));
        g_signal_connect(check, "activate", G_CALLBACK(onCheck), menu);
        g_action_map_add_action(G_ACTION_MAP(actions), G_ACTION(check));
        g_object_unref(check);
    }
}

static void onClosed(GtkPopover* popover, gpointer menu)
{
    ((UiMenu*)menu)->closed = true;
}

GtkWidget* uiActiveContent(void)
{
    GtkWindow* ret  = NULL;
    GList* toplevels = gtk_window_list_toplevels();
    for (GList* l = toplevels; l && !ret; l = l->next) {
        if (gtk_window_is_active(GTK_WINDOW(l->data)))
            ret = GTK_WINDOW(l->data);
    }
    g_list_free(toplevels);
    return ret ? gtk_window_get_child(ret) : NULL;
}

float32 uiGtkScale(GtkWidget* w)
{
    GtkNative* native   = gtk_widget_get_native(w);
    GdkSurface* surface = native ? gtk_native_get_surface(native) : NULL;
    return surface ? (float32)gdk_surface_get_scale(surface) : 1;
}

int32 uiMenuPopup(UiMenu* menu, CxUiWidget* w, int32 x, int32 y)
{
    GtkWidget* parent = uiActiveContent();
    int32 ret         = 0;

    if (parent) {
        CxUiRect r         = uiWidgetRect(w);
        float32 scale      = uiGtkScale(parent);
        GdkRectangle where = { (int)((r.x + x) / scale), (int)((r.y + y) / scale), 1, 1 };

        GtkWidget* popover          = gtk_popover_menu_new_from_model_full(G_MENU_MODEL(menu->menu), GTK_POPOVER_MENU_NESTED);
        GSimpleActionGroup* actions = g_simple_action_group_new();
        GSimpleAction* choose       = g_simple_action_new("choose", G_VARIANT_TYPE_INT32);
        g_signal_connect(choose, "activate", G_CALLBACK(onChoose), menu);
        g_action_map_add_action(G_ACTION_MAP(actions), G_ACTION(choose));
        addChecks(menu, actions, menu->checked, true);
        addChecks(menu, actions, menu->unchecked, false);
        gtk_widget_insert_action_group(popover, MENU_GROUP, G_ACTION_GROUP(actions));

        // or the tooltip of what was clicked covers it
        GtkWidget* under = gtk_widget_pick(parent, where.x, where.y, GTK_PICK_DEFAULT);
        if (under && gtk_widget_get_has_tooltip(under))
            g_object_ref(under);
        else
            under = NULL;
        if (under)
            gtk_widget_set_has_tooltip(under, FALSE);

        gtk_widget_set_parent(popover, parent);
        gtk_popover_set_has_arrow(GTK_POPOVER(popover), FALSE);
        gtk_popover_set_position(GTK_POPOVER(popover), GTK_POS_BOTTOM);
        gtk_widget_set_halign(popover, GTK_ALIGN_START);
        gtk_popover_set_pointing_to(GTK_POPOVER(popover), &where);
        g_signal_connect(popover, "closed", G_CALLBACK(onClosed), menu);
        // the window may go away while it's open
        g_object_ref(popover);
        gtk_popover_popup(GTK_POPOVER(popover));

        while (!menu->closed && gtk_widget_get_parent(popover) && cxuiIsRunning())
            g_main_context_iteration(NULL, TRUE);
        // it closes just before the item is chosen
        for (int i = 0; i < 16 && menu->choice == 0 && g_main_context_iteration(NULL, FALSE); i++)
            ;

        if (gtk_widget_get_parent(popover))
            gtk_widget_unparent(popover);
        if (under) {
            gtk_widget_set_has_tooltip(under, TRUE);
            g_object_unref(under);
        }
        g_object_unref(popover);
        g_object_unref(choose);
        g_object_unref(actions);
        ret = menu->choice;
    }

    uiMenuDestroy(menu);
    return ret;
}

void uiMenuDestroy(UiMenu* menu)
{
    g_object_unref(menu->section);
    g_object_unref(menu->menu);
    saDestroy(&menu->checked);
    saDestroy(&menu->unchecked);
    xaFree(menu);
}
