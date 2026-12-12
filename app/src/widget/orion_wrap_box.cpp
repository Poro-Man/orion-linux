#include "widget/orion_wrap_box.h"

struct _OrionWrapBox
{
    GtkWidget parent;
    int child_spacing;
    int line_spacing;
};

static void orion_wrap_box_buildable_init(GtkBuildableIface* iface);
static GtkBuildableIface* parent_buildable_iface;

G_DEFINE_FINAL_TYPE_WITH_CODE(OrionWrapBox, orion_wrap_box, GTK_TYPE_WIDGET,
    G_IMPLEMENT_INTERFACE(GTK_TYPE_BUILDABLE, orion_wrap_box_buildable_init))

enum { PROP_0, PROP_CHILD_SPACING, PROP_LINE_SPACING, N_PROPS };
static GParamSpec* props[N_PROPS];

// Walks the children in lines that fit `width`. For each child calls
// place(child, x, line_index, child_width) and for each finished line
// line_done(line_index, line_height). Returns the total height.
template <typename Place, typename LineDone>
static int
layout_lines(OrionWrapBox* self, int width, Place place, LineDone line_done)
{
    int x = 0, line = 0, line_h = 0, total = 0;
    gboolean line_empty = TRUE;
    for (GtkWidget* c = gtk_widget_get_first_child(GTK_WIDGET(self)); c; c = gtk_widget_get_next_sibling(c)) {
        if (!gtk_widget_should_layout(c)) continue;
        int w_min, w_nat;
        gtk_widget_measure(c, GTK_ORIENTATION_HORIZONTAL, -1, &w_min, &w_nat, NULL, NULL);
        int cw = width >= 0 ? MIN(w_nat, MAX(w_min, width)) : w_nat;
        if (!line_empty && width >= 0 && x + self->child_spacing + cw > width) {
            line_done(line, line_h);
            total += line_h + self->line_spacing;
            line++;
            x = 0;
            line_h = 0;
            line_empty = TRUE;
        }
        if (!line_empty) x += self->child_spacing;
        int h_min, h_nat;
        gtk_widget_measure(c, GTK_ORIENTATION_VERTICAL, cw, &h_min, &h_nat, NULL, NULL);
        place(c, x, line, cw, h_nat);
        line_h = MAX(line_h, h_nat);
        x += cw;
        line_empty = FALSE;
    }
    if (!line_empty) {
        line_done(line, line_h);
        total += line_h;
    }
    return total;
}

static GtkSizeRequestMode
orion_wrap_box_get_request_mode(GtkWidget*)
{
    return GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

static void
orion_wrap_box_measure(GtkWidget* widget, GtkOrientation o, int for_size,
                       int* min, int* nat, int* min_baseline, int* nat_baseline)
{
    OrionWrapBox* self = ORION_WRAP_BOX(widget);
    *min = *nat = 0;
    *min_baseline = *nat_baseline = -1;
    if (o == GTK_ORIENTATION_HORIZONTAL) {
        int n = 0;
        for (GtkWidget* c = gtk_widget_get_first_child(widget); c; c = gtk_widget_get_next_sibling(c)) {
            if (!gtk_widget_should_layout(c)) continue;
            int c_min, c_nat;
            gtk_widget_measure(c, o, -1, &c_min, &c_nat, NULL, NULL);
            *min = MAX(*min, c_min);
            *nat += c_nat + (n++ ? self->child_spacing : 0);
        }
    } else {
        int h = layout_lines(self, for_size, [](GtkWidget*, int, int, int, int) {}, [](int, int) {});
        *min = *nat = h;
    }
}

static void
orion_wrap_box_size_allocate(GtkWidget* widget, int width, int, int)
{
    OrionWrapBox* self = ORION_WRAP_BOX(widget);
    gboolean rtl = gtk_widget_get_direction(widget) == GTK_TEXT_DIR_RTL;

    // First pass: line heights. Second pass: allocate.
    GArray* heights = g_array_new(FALSE, TRUE, sizeof(int));
    layout_lines(self, width, [](GtkWidget*, int, int, int, int) {},
                 [heights](int, int h) { g_array_append_val(heights, h); });
    int y = 0, current_line = 0;
    layout_lines(self, width,
        [&](GtkWidget* c, int x, int line, int cw, int) {
            while (current_line < line) {
                y += g_array_index(heights, int, current_line) + self->line_spacing;
                current_line++;
            }
            int lh = g_array_index(heights, int, line);
            GtkAllocation a = { rtl ? width - x - cw : x, y, cw, lh };
            gtk_widget_size_allocate(c, &a, -1);
        },
        [](int, int) {});
    g_array_unref(heights);
}

static void
orion_wrap_box_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionWrapBox* self = ORION_WRAP_BOX(object);
    switch (id) {
        case PROP_CHILD_SPACING: g_value_set_int(value, self->child_spacing); break;
        case PROP_LINE_SPACING: g_value_set_int(value, self->line_spacing); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_wrap_box_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionWrapBox* self = ORION_WRAP_BOX(object);
    switch (id) {
        case PROP_CHILD_SPACING: self->child_spacing = g_value_get_int(value); break;
        case PROP_LINE_SPACING: self->line_spacing = g_value_get_int(value); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec); return;
    }
    gtk_widget_queue_resize(GTK_WIDGET(self));
}

static void
orion_wrap_box_dispose(GObject* object)
{
    orion_wrap_box_remove_all(ORION_WRAP_BOX(object));
    G_OBJECT_CLASS(orion_wrap_box_parent_class)->dispose(object);
}

static void
orion_wrap_box_compute_expand(GtkWidget* widget, gboolean* hexpand, gboolean* vexpand)
{
    *hexpand = *vexpand = FALSE;
    for (GtkWidget* c = gtk_widget_get_first_child(widget); c; c = gtk_widget_get_next_sibling(c)) {
        *hexpand = *hexpand || gtk_widget_compute_expand(c, GTK_ORIENTATION_HORIZONTAL);
        *vexpand = *vexpand || gtk_widget_compute_expand(c, GTK_ORIENTATION_VERTICAL);
    }
}

static void
orion_wrap_box_class_init(OrionWrapBoxClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_wrap_box_get_property;
    object_class->set_property = orion_wrap_box_set_property;
    object_class->dispose = orion_wrap_box_dispose;
    widget_class->get_request_mode = orion_wrap_box_get_request_mode;
    widget_class->measure = orion_wrap_box_measure;
    widget_class->size_allocate = orion_wrap_box_size_allocate;
    widget_class->compute_expand = orion_wrap_box_compute_expand;

    const GParamFlags rw = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
    props[PROP_CHILD_SPACING] = g_param_spec_int("child-spacing", NULL, NULL, 0, G_MAXINT, 0, rw);
    props[PROP_LINE_SPACING] = g_param_spec_int("line-spacing", NULL, NULL, 0, G_MAXINT, 0, rw);
    g_object_class_install_properties(object_class, N_PROPS, props);

    gtk_widget_class_set_css_name(widget_class, "wrap-box");
}

static void
orion_wrap_box_init(OrionWrapBox*)
{
}

static void
orion_wrap_box_buildable_add_child(GtkBuildable* buildable, GtkBuilder* builder, GObject* child, const char* type)
{
    if (!type && GTK_IS_WIDGET(child)) {
        orion_wrap_box_append(ORION_WRAP_BOX(buildable), GTK_WIDGET(child));
    } else {
        parent_buildable_iface->add_child(buildable, builder, child, type);
    }
}

static void
orion_wrap_box_buildable_init(GtkBuildableIface* iface)
{
    parent_buildable_iface = (GtkBuildableIface*)g_type_interface_peek_parent(iface);
    iface->add_child = orion_wrap_box_buildable_add_child;
}

GtkWidget*
orion_wrap_box_new(void)
{
    return GTK_WIDGET(g_object_new(ORION_TYPE_WRAP_BOX, NULL));
}

void
orion_wrap_box_append(OrionWrapBox* self, GtkWidget* child)
{
    g_return_if_fail(ORION_IS_WRAP_BOX(self));
    g_return_if_fail(GTK_IS_WIDGET(child) && gtk_widget_get_parent(child) == NULL);
    gtk_widget_insert_before(child, GTK_WIDGET(self), NULL);
}

void
orion_wrap_box_remove(OrionWrapBox* self, GtkWidget* child)
{
    g_return_if_fail(ORION_IS_WRAP_BOX(self));
    g_return_if_fail(gtk_widget_get_parent(child) == GTK_WIDGET(self));
    gtk_widget_unparent(child);
}

void
orion_wrap_box_remove_all(OrionWrapBox* self)
{
    g_return_if_fail(ORION_IS_WRAP_BOX(self));
    while (GtkWidget* c = gtk_widget_get_first_child(GTK_WIDGET(self))) gtk_widget_unparent(c);
}
