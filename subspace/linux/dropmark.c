#include "ui/widget/dropmark.h"
#include "ui/widget/colors.h"
#include "uigtk.h"

#define MARK_ALPHA (110 / 255.0f)

// A widget at the end of the window's content that takes no space. It draws outside of itself, on
// top of what comes before it.
typedef struct DropMark {
    GtkWidget parent;
    CxUiRect area;   // physical pixels in the content
} DropMark;

typedef struct DropMarkClass {
    GtkWidgetClass parent;
} DropMarkClass;

GType drop_mark_get_type(void);
G_DEFINE_TYPE(DropMark, drop_mark, GTK_TYPE_WIDGET)

static DropMark* mark;   // goes away with its window

static void markSnapshot(GtkWidget* w, GtkSnapshot* snap)
{
    DropMark* self = (DropMark*)w;
    float32 scale  = uiGtkScale(w);
    graphene_point_t at;
    if (!gtk_widget_compute_point(gtk_widget_get_parent(w),
                                  w,
                                  &GRAPHENE_POINT_INIT(self->area.x / scale, self->area.y / scale),
                                  &at))
        return;

    GdkRGBA color = { colorDrop.r / 255.0f, colorDrop.g / 255.0f, colorDrop.b / 255.0f, MARK_ALPHA };
    gtk_snapshot_append_color(
        snap,
        &color,
        &GRAPHENE_RECT_INIT(at.x, at.y, self->area.w / scale, self->area.h / scale));
}

static void drop_mark_class_init(DropMarkClass* cls)
{
    GTK_WIDGET_CLASS(cls)->snapshot = markSnapshot;
}

static void drop_mark_init(DropMark* self)
{
    gtk_widget_set_can_target(GTK_WIDGET(self), FALSE);
}

void uiDropMarkShow(CxUiRect area)
{
    GtkWidget* content = mark ? NULL : uiActiveContent();
    if (content && GTK_IS_BOX(content)) {
        mark = g_object_new(drop_mark_get_type(), NULL);
        g_object_add_weak_pointer(G_OBJECT(mark), (gpointer*)&mark);
        gtk_box_append(GTK_BOX(content), GTK_WIDGET(mark));
    }
    if (!mark)
        return;

    mark->area = area;
    gtk_widget_queue_draw(GTK_WIDGET(mark));
}

void uiDropMarkHide(void)
{
    if (mark)
        gtk_box_remove(GTK_BOX(gtk_widget_get_parent(GTK_WIDGET(mark))), GTK_WIDGET(mark));
}
