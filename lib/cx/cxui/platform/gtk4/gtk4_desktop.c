#include "gtk4_ui.h"

#include <cx/format.h>
#include <cx/fs.h>
#include <cx/sys/env.h>

#ifdef GDK_WINDOWING_X11
#include <gdk/x11/gdkx.h>
#endif

// ---- monitors ----

// The connector, such as DP-1, stays with the port the monitor is plugged into; GDK gives no
// serial number. The description names the monitor for people.
static void monitorNames(GdkMonitor* mon, CxUiMonitor* m)
{
    const char* connector = gdk_monitor_get_connector(mon);
    const char* maker     = gdk_monitor_get_manufacturer(mon);
    const char* model     = gdk_monitor_get_model(mon);
    if (connector)
        strFormat(&m->id, _SL("${string}:${string}:${string}"), stvar(strref, (strref)connector),
                  stvar(strref, (strref)(maker ? maker : "")), stvar(strref, (strref)(model ? model : "")));
    const char* desc = gdk_monitor_get_description(mon);
    strDup(&m->name, (strref)(desc ? desc : model ? model : ""));
}

void _cxuiGtk4Monitors(sa_CxUiMonitor* out)
{
    GdkDisplay* d = gdk_display_get_default();
    if (!d)
        return;
    GListModel* list    = gdk_display_get_monitors(d);
    GdkMonitor* primary = NULL;
    bool x11            = false;
#ifdef GDK_WINDOWING_X11
    // Deprecated with the rest of GTK's X11 backend from 4.18, and still there
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    if (GDK_IS_X11_DISPLAY(d)) {
        x11     = true;
        primary = gdk_x11_display_get_primary_monitor(d);
    }
    G_GNUC_END_IGNORE_DEPRECATIONS
#endif

    for (guint i = 0; i < g_list_model_get_n_items(list); i++) {
        GdkMonitor* mon = g_list_model_get_item(list, i);
        GdkRectangle g;
        gdk_monitor_get_geometry(mon, &g);
        CxUiMonitor m = {
            .bounds    = { g.x, g.y, g.width, g.height },
            .workArea  = { g.x, g.y, g.width, g.height },
            .scale     = (float32)gdk_monitor_get_scale(mon),
            .refreshHz = gdk_monitor_get_refresh_rate(mon) / 1000.0f,
        };
        monitorNames(mon, &m);
        if (x11) {
            m.flags |= CXUI_MON_PositionKnown | CXUI_MON_WorkAreaKnown;
#ifdef GDK_WINDOWING_X11
            G_GNUC_BEGIN_IGNORE_DEPRECATIONS
            GdkRectangle wa;
            gdk_x11_monitor_get_workarea(mon, &wa);
            m.workArea = (CxUiRect){ wa.x, wa.y, wa.width, wa.height };
            G_GNUC_END_IGNORE_DEPRECATIONS
#endif
        }
        // Wayland has no primary monitor; the first one stands for it.
        if (mon == primary || (!primary && i == 0)) {
            m.flags |= CXUI_MON_Primary;
            saInsert(out, 0, CxUiMonitor, m);
        } else {
            saPush(out, CxUiMonitor, m);
        }
        cxuiMonitorDestroy(&m);
        g_object_unref(mon);
    }
}

// The index _cxuiGtk4Monitors gives mon: the primary first, then the others in the display's order
static int32 monitorIndex(GdkDisplay* d, GdkMonitor* mon)
{
    GListModel* list    = gdk_display_get_monitors(d);
    GdkMonitor* primary = NULL;
#ifdef GDK_WINDOWING_X11
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    if (GDK_IS_X11_DISPLAY(d))
        primary = gdk_x11_display_get_primary_monitor(d);
    G_GNUC_END_IGNORE_DEPRECATIONS
#endif
    int32 others = 0, found = -1;
    for (guint i = 0; i < g_list_model_get_n_items(list) && found < 0; i++) {
        GdkMonitor* each = g_list_model_get_item(list, i);
        bool isPrimary   = each == primary || (!primary && i == 0);
        if (each == mon)
            found = isPrimary ? 0 : others + 1;
        if (!isPrimary)
            others++;
        g_object_unref(each);
    }
    return found;
}

int32 _cxuiGtk4MonitorOf(GtkWindow* win)
{
    GdkSurface* s = gtk_native_get_surface(GTK_NATIVE(win));
    GdkDisplay* d = gtk_widget_get_display(GTK_WIDGET(win));
    GdkMonitor* m = s ? gdk_display_get_monitor_at_surface(d, s) : NULL;
    return m ? monitorIndex(d, m) : -1;
}

// ---- monitor changes ----

// Each change can come as several signals; they make one notification.
static GListModel* watchedList;
static bool changePending;

static bool monitorsChangedTask(stvlist* cvars, stvlist* args)
{
    unused_noeval(cvars);
    unused_noeval(args);
    changePending = false;
    _cxuiNativeEnter();
    _cxuiMonitorsChanged();
    _cxuiNativeLeave();
    return true;
}

static void monitorChanged(void)
{
    if (changePending)
        return;
    changePending = true;
    cxuiPost(closureCreate(monitorsChangedTask, stvNone));
}

static void onMonitorNotify(GObject* obj, GParamSpec* pspec, gpointer ud)
{
    unused_noeval(obj);
    unused_noeval(pspec);
    unused_noeval(ud);
    monitorChanged();
}

static void watchMonitors(bool on)
{
    for (guint i = 0; watchedList && i < g_list_model_get_n_items(watchedList); i++) {
        GdkMonitor* mon = g_list_model_get_item(watchedList, i);
        g_signal_handlers_disconnect_by_func(mon, onMonitorNotify, NULL);
        if (on) {
            g_signal_connect(mon, "notify::geometry", G_CALLBACK(onMonitorNotify), NULL);
            g_signal_connect(mon, "notify::scale", G_CALLBACK(onMonitorNotify), NULL);
            g_signal_connect(mon, "notify::refresh-rate", G_CALLBACK(onMonitorNotify), NULL);
        }
        g_object_unref(mon);
    }
}

static void onMonitorsChanged(GListModel* list, guint pos, guint removed, guint added, gpointer ud)
{
    unused_noeval(list);
    unused_noeval(pos);
    unused_noeval(removed);
    unused_noeval(added);
    unused_noeval(ud);
    watchMonitors(true);
    monitorChanged();
}

void _cxuiGtk4DesktopInit(void)
{
    GdkDisplay* d = gdk_display_get_default();
    if (!d)
        return;
    changePending = false;
    watchedList   = g_object_ref(gdk_display_get_monitors(d));
    g_signal_connect(watchedList, "items-changed", G_CALLBACK(onMonitorsChanged), NULL);
    watchMonitors(true);
}

_Use_decl_annotations_
GdkMonitor* _cxuiGtk4MonitorFor(const CxUiMonitor* m)
{
    GdkDisplay* d = gdk_display_get_default();
    if (!d)
        return NULL;
    GListModel* list = gdk_display_get_monitors(d);
    GdkMonitor* found = NULL;
    for (guint i = 0; i < g_list_model_get_n_items(list) && !found; i++) {
        GdkMonitor* mon = g_list_model_get_item(list, i);
        GdkRectangle g;
        gdk_monitor_get_geometry(mon, &g);
        if (g.x == m->bounds.x && g.y == m->bounds.y && g.width == m->bounds.w && g.height == m->bounds.h)
            found = mon;
        g_object_unref(mon);   // the list keeps it
    }
    return found;
}

// ---- window manager ----

bool _cxuiGtk4X11Display(void)
{
#if defined(CXUI_GTK4_X11)
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    return GDK_IS_X11_DISPLAY(gdk_display_get_default());
    G_GNUC_END_IGNORE_DEPRECATIONS
#else
    return false;
#endif
}

// Asks the window manager, as the EWMH spec says: a client message to the root window.
_Use_decl_annotations_
void _cxuiGtk4X11SetAbove(GtkWindow* win, bool on)
{
#if defined(CXUI_GTK4_X11)
    G_GNUC_BEGIN_IGNORE_DEPRECATIONS
    GdkDisplay* d = gtk_widget_get_display(GTK_WIDGET(win));
    GdkSurface* s = gtk_native_get_surface(GTK_NATIVE(win));
    if (!GDK_IS_X11_DISPLAY(d) || !s)
        return;
    Display* dpy = gdk_x11_display_get_xdisplay(d);
    XEvent ev    = { 0 };
    ev.xclient.type         = ClientMessage;
    ev.xclient.window       = gdk_x11_surface_get_xid(s);
    ev.xclient.message_type = gdk_x11_get_xatom_by_name_for_display(d, "_NET_WM_STATE");
    ev.xclient.format       = 32;
    ev.xclient.data.l[0]    = on ? 1 : 0;   // _NET_WM_STATE_ADD or _REMOVE
    ev.xclient.data.l[1]    = (long)gdk_x11_get_xatom_by_name_for_display(d, "_NET_WM_STATE_ABOVE");
    ev.xclient.data.l[3]    = 1;            // from an application
    XSendEvent(dpy, gdk_x11_display_get_xrootwindow(d), False, SubstructureRedirectMask | SubstructureNotifyMask, &ev);
    XFlush(dpy);
    G_GNUC_END_IGNORE_DEPRECATIONS
#else
    unused_noeval(win);
    (void)on;
#endif
}

// ---- keeping the display awake ----

// Through the desktop portal, or the older screen saver service where there is none: the portal
// request to close, or the screen saver's cookie. Either also ends with the program.
typedef struct AwakeHold {
    char* request;
    guint32 cookie;
} AwakeHold;
static AwakeHold awakeHold;

// How long to wait for the session bus to answer, which blocks the UI thread
#define AWAKE_TIMEOUT_MS 2000

// The portal's Inhibit flag for the session going idle
#define PORTAL_INHIBIT_IDLE 8

static GVariant* busCall(GDBusConnection* bus, const char* name, const char* path, const char* iface,
                         const char* method, GVariant* args, const GVariantType* reply)
{
    return g_dbus_connection_call_sync(bus, name, path, iface, method, args, reply, G_DBUS_CALL_FLAGS_NONE,
                                       AWAKE_TIMEOUT_MS, NULL, NULL);
}

static bool awakeTake(GDBusConnection* bus, const char* reason, AwakeHold* out)
{
    GVariantBuilder opts;
    g_variant_builder_init(&opts, G_VARIANT_TYPE_VARDICT);
    g_variant_builder_add(&opts, "{sv}", "reason", g_variant_new_string(reason));
    GVariant* r = busCall(bus, "org.freedesktop.portal.Desktop", "/org/freedesktop/portal/desktop",
                          "org.freedesktop.portal.Inhibit", "Inhibit",
                          g_variant_new("(sua{sv})", "", (guint32)PORTAL_INHIBIT_IDLE, &opts), G_VARIANT_TYPE("(o)"));
    if (r) {
        g_variant_get(r, "(o)", &out->request);
        g_variant_unref(r);
        return true;
    }
    string exe = 0, app = 0;
    fsExe(&exe);
    pathFilename(&app, exe);
    r = busCall(bus, "org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver", "org.freedesktop.ScreenSaver",
                "Inhibit", g_variant_new("(ss)", strC(app), reason), G_VARIANT_TYPE("(u)"));
    strDestroy(&exe);
    strDestroy(&app);
    if (!r)
        return false;
    g_variant_get(r, "(u)", &out->cookie);
    g_variant_unref(r);
    return true;
}

static void awakeRelease(GDBusConnection* bus, AwakeHold* h)
{
    GVariant* r = NULL;
    if (h->request)
        r = busCall(bus, "org.freedesktop.portal.Desktop", h->request, "org.freedesktop.portal.Request", "Close", NULL,
                    NULL);
    else if (h->cookie)
        r = busCall(bus, "org.freedesktop.ScreenSaver", "/org/freedesktop/ScreenSaver", "org.freedesktop.ScreenSaver",
                    "UnInhibit", g_variant_new("(u)", h->cookie), NULL);
    if (r)
        g_variant_unref(r);
    g_free(h->request);
    *h = (AwakeHold){ 0 };
}

// A new hold is taken before the old one is let go, so the display can't sleep between them.
_Use_decl_annotations_
bool _cxuiGtk4KeepAwake(bool on, strref reason)
{
    GDBusConnection* bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    if (!bus)
        return false;
    AwakeHold next = { 0 };
    bool ok        = !on || awakeTake(bus, strC(reason), &next);
    if (ok) {
        awakeRelease(bus, &awakeHold);
        awakeHold = next;
    }
    g_object_unref(bus);
    return ok;
}

// ---- clipboard ----

static GdkClipboard* clipboard(void)
{
    GdkDisplay* d = gdk_display_get_default();
    return d ? gdk_display_get_clipboard(d) : NULL;
}

_Use_decl_annotations_
bool _cxuiGtk4ClipboardSetText(strref text)
{
    GdkClipboard* cb = clipboard();
    if (!cb)
        return false;
    gdk_clipboard_set_text(cb, strC(text));
    return true;
}

// GTK offers the texture as PNG and its other image formats.
_Use_decl_annotations_
bool _cxuiGtk4ClipboardSetImage(CxUiImage* img)
{
    GdkClipboard* cb = clipboard();
    if (!cb)
        return false;
    CxUiSize sz = cxuiImageSize(img);
    int32 stride;
    const uint8* rows = _cxuiImageRows(img, &stride);
    GBytes* bytes     = g_bytes_new(rows, (gsize)stride * (sz.h - 1) + (gsize)sz.w * 4);
    GdkTexture* tex   = gdk_memory_texture_new(sz.w, sz.h, GDK_MEMORY_B8G8R8A8_PREMULTIPLIED, bytes, stride);
    g_bytes_unref(bytes);
    gdk_clipboard_set_texture(cb, tex);
    g_object_unref(tex);
    return true;
}

// Another program's text arrives asynchronously, and a nested loop waits for it. The state is on
// the heap: a read left behind when cxui shuts down is cancelled, and its callback still comes.
typedef struct Gtk4ClipRead {
    atomic(bool) done;
    bool abandoned;   // the caller has returned; the callback frees the state
    bool ok;
    string text;
    GCancellable* cancel;
} Gtk4ClipRead;

#define CLIP_TIMEOUT_MS 2000

static void clipReadFree(Gtk4ClipRead* r)
{
    strDestroy(&r->text);
    g_object_unref(r->cancel);
    xaFree(r);
}

static void onClipRead(GObject* source, GAsyncResult* res, gpointer ud)
{
    Gtk4ClipRead* r = ud;
    GError* err     = NULL;
    char* text      = gdk_clipboard_read_text_finish(GDK_CLIPBOARD(source), res, &err);
    g_clear_error(&err);
    if (r->abandoned) {
        g_free(text);
        clipReadFree(r);
        return;
    }
    r->ok = text != NULL;
    strDup(&r->text, (strref)text);
    g_free(text);
    atomicStore(bool, &r->done, true, Release);
}

static gboolean onClipTimeout(gpointer ud)
{
    g_cancellable_cancel(ud);
    return G_SOURCE_REMOVE;
}

_Use_decl_annotations_
bool _cxuiGtk4ClipboardGetText(string* out)
{
    GdkClipboard* cb = clipboard();
    if (!cb)
        return false;

    // Text this program put there is read at once.
    if (gdk_clipboard_is_local(cb)) {
        GdkContentProvider* cp = gdk_clipboard_get_content(cb);
        GValue v               = G_VALUE_INIT;
        g_value_init(&v, G_TYPE_STRING);
        bool ok = cp && gdk_content_provider_get_value(cp, &v, NULL);
        if (ok)
            strDup(out, (strref)g_value_get_string(&v));
        g_value_unset(&v);
        return ok;
    }

    GdkContentFormats* formats = gdk_clipboard_get_formats(cb);
    if (!formats || !gdk_content_formats_contain_gtype(formats, G_TYPE_STRING))
        return false;

    Gtk4ClipRead* r = xaAllocStruct(Gtk4ClipRead, XA_Zero);
    r->cancel       = g_cancellable_new();
    gdk_clipboard_read_text_async(cb, r->cancel, onClipRead, r);
    // A program that doesn't answer is given up on, as cancelling ends the read.
    GSource* timeout = g_timeout_source_new(CLIP_TIMEOUT_MS);
    g_source_set_callback(timeout, onClipTimeout, g_object_ref(r->cancel), g_object_unref);
    g_source_attach(timeout, NULL);

    _cxuiModalLoopStarting();
    _cxui.backend->runNested(&r->done);
    g_source_destroy(timeout);
    g_source_unref(timeout);

    if (!atomicLoad(bool, &r->done, Acquire)) {
        // cxui is shutting down: cancel the read and let its callback free the state.
        r->abandoned = true;
        g_cancellable_cancel(r->cancel);
        return false;
    }
    bool ok = r->ok;
    if (ok)
        strDup(out, r->text);
    clipReadFree(r);
    return ok;
}

typedef struct Gtk4ClipStore {
    bool done;
    bool abandoned;   // the wait gave up; the callback frees the state
} Gtk4ClipStore;

static void onStored(GObject* source, GAsyncResult* res, gpointer ud)
{
    Gtk4ClipStore* st = ud;
    gdk_clipboard_store_finish(GDK_CLIPBOARD(source), res, NULL);
    if (st->abandoned)
        xaFree(st);
    else
        st->done = true;
}

// A second connection to the X server stands in for another program. Kept until shutdown, as it
// must answer for the text it put there.
static GdkDisplay* foreignDisplay;

_Use_decl_annotations_
bool _cxuiGtk4TestClipboardForeign(strref text)
{
#ifdef GDK_WINDOWING_X11
    GdkDisplay* d = gdk_display_get_default();
    if (!d || !GDK_IS_X11_DISPLAY(d))
        return false;
    if (!foreignDisplay)
        foreignDisplay = gdk_display_open(gdk_display_get_name(d));
    if (!foreignDisplay)
        return false;
    gdk_clipboard_set_text(gdk_display_get_clipboard(foreignDisplay), strC(text));

    // Until this connection hears it no longer has the clipboard, and what the other one offers
    GdkClipboard* cb = clipboard();
    int64 deadline   = clockTimer() + timeS(2);
    while (clockTimer() < deadline) {
        GdkContentFormats* f = gdk_clipboard_get_formats(cb);
        if (!gdk_clipboard_is_local(cb) && f && gdk_content_formats_contain_gtype(f, G_TYPE_STRING))
            return true;
        if (!g_main_context_iteration(NULL, FALSE))
            osSleep(timeMS(5));
    }
    return false;
#else
    unused_noeval(text);
    return false;
#endif
}

// Hands text this program put on the clipboard to the desktop's clipboard manager, if there is
// one, so it stays after the program ends.
void _cxuiGtk4DesktopShutdown(void)
{
    if (watchedList) {
        watchMonitors(false);
        g_signal_handlers_disconnect_by_func(watchedList, onMonitorsChanged, NULL);
        g_clear_object(&watchedList);
    }
    if (foreignDisplay) {
        gdk_display_close(foreignDisplay);
        foreignDisplay = NULL;
    }
}

void _cxuiGtk4ClipboardStore(void)
{
    GdkClipboard* cb = clipboard();
    if (!cb || !gdk_clipboard_is_local(cb) || !gdk_clipboard_get_content(cb))
        return;
    Gtk4ClipStore* st = xaAllocStruct(Gtk4ClipStore, XA_Zero);
    gdk_clipboard_store_async(cb, G_PRIORITY_DEFAULT, NULL, onStored, st);
    int64 deadline = clockTimer() + timeMS(CLIP_TIMEOUT_MS);
    while (!st->done && clockTimer() < deadline) {
        if (!g_main_context_iteration(NULL, FALSE))
            osSleep(timeMS(5));
    }
    if (st->done)
        xaFree(st);
    else
        st->abandoned = true;
}

// ---- activation ----

// A variable as the process was started with it. GTK's library constructor takes both activation
// variables out of the environment before main runs; on Linux the starting environment is still
// in /proc/self/environ.
static bool startEnvGet(string* out, strref name)
{
    if (envGet(out, name) && !strEmpty(*out))
        return true;
    strClear(out);
#ifdef _PLATFORM_LINUX
    FSFile* f = fsOpen(_SL("/proc/self/environ"), FS_Read);
    if (!f)
        return false;
    size_t cap = 16384, len = 0, n = 0;
    char* blk  = xaAlloc(cap);
    while (fsRead(f, blk + len, cap - len, &n) && n > 0) {
        len += n;
        if (len == cap) {
            cap *= 2;
            xaResize(&blk, cap);
        }
    }
    fileClose(&f);

    // NUL-separated name=value entries
    size_t nlen = strLen(name);
    for (size_t i = 0; i < len;) {
        size_t elen = strnlen(blk + i, len - i);
        if (elen > nlen && blk[i + nlen] == '=' && memcmp(blk + i, strC(name), nlen) == 0) {
            strFromBytes(out, blk + i + nlen + 1, (uint32)(elen - nlen - 1));
            break;
        }
        i += elen + 1;
    }
    xaFree(blk);
#endif
    return !strEmpty(*out);
}

_Use_decl_annotations_
bool cxuiHandOffActivation(string* token)
{
    return startEnvGet(token, _SL("XDG_ACTIVATION_TOKEN")) || startEnvGet(token, _SL("DESKTOP_STARTUP_ID"));
}
