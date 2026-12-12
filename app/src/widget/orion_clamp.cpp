#include "widget/orion_clamp.h"

#include <cmath>

struct _OrionClamp
{
    GtkWidget parent;
    GtkWidget* child;
    GtkOrientation orientation;
    int maximum_size;
    int tightening_threshold;
};

static void orion_clamp_buildable_init(GtkBuildableIface* iface);
static GtkBuildableIface* parent_buildable_iface;

G_DEFINE_FINAL_TYPE_WITH_CODE(OrionClamp, orion_clamp, GTK_TYPE_WIDGET,
    G_IMPLEMENT_INTERFACE(GTK_TYPE_ORIENTABLE, NULL)
    G_IMPLEMENT_INTERFACE(GTK_TYPE_BUILDABLE, orion_clamp_buildable_init))

enum { PROP_0, PROP_CHILD, PROP_MAXIMUM_SIZE, PROP_TIGHTENING_THRESHOLD, PROP_ORIENTATION, N_PROPS };
static GParamSpec* props[PROP_ORIENTATION];

// Size given to the child for `for_size` available, as AdwClamp computes it:
// below the threshold the child gets everything; above it, the child's size
// eases (cubic) from the threshold towards maximum-size.
static int
clamp_child_size(OrionClamp* self, int for_size, int child_min)
{
    int lower = MAX(MIN(self->tightening_threshold, self->maximum_size), child_min);
    int max = MAX(lower, self->maximum_size);
    double amplitude = max - lower;
    double upper = 4 * amplitude + lower;
    if (for_size <= lower || amplitude <= 0) return MIN(for_size, MAX(lower, for_size <= lower ? for_size : max));
    if (for_size >= upper) return max;
    double progress = (for_size - lower) / (upper - lower);
    double eased = 1.0 - std::pow(1.0 - progress, 3.0);
    return (int)std::lround(lower + amplitude * eased);
}

static void
orion_clamp_measure(GtkWidget* widget, GtkOrientation orientation, int for_size,
                    int* minimum, int* natural, int* minimum_baseline, int* natural_baseline)
{
    OrionClamp* self = ORION_CLAMP(widget);
    *minimum = *natural = 0;
    *minimum_baseline = *natural_baseline = -1;
    if (!self->child || !gtk_widget_should_layout(self->child)) return;

    int child_min, child_nat;
    if (orientation == self->orientation) {
        gtk_widget_measure(self->child, orientation, for_size, &child_min, &child_nat, NULL, NULL);
        *minimum = child_min;
        *natural = MIN(MAX(child_min, self->maximum_size), child_nat);
        *natural = MAX(*natural, child_min);
    } else {
        int child_for = -1;
        if (for_size >= 0) {
            int c_min, c_nat;
            gtk_widget_measure(self->child, self->orientation, -1, &c_min, &c_nat, NULL, NULL);
            child_for = clamp_child_size(self, for_size, c_min);
        }
        gtk_widget_measure(self->child, orientation, child_for, &child_min, &child_nat, NULL, NULL);
        *minimum = child_min;
        *natural = child_nat;
    }
}

static void
orion_clamp_size_allocate(GtkWidget* widget, int width, int height, int baseline)
{
    OrionClamp* self = ORION_CLAMP(widget);
    if (!self->child || !gtk_widget_should_layout(self->child)) return;

    gboolean horizontal = self->orientation == GTK_ORIENTATION_HORIZONTAL;
    int available = horizontal ? width : height;
    int other = horizontal ? height : width;
    int c_min, c_nat;
    gtk_widget_measure(self->child, self->orientation, other, &c_min, &c_nat, NULL, NULL);
    int size = MIN(available, MAX(c_min, clamp_child_size(self, available, c_min)));
    int offset = (available - size) / 2;
    if (horizontal && gtk_widget_get_direction(widget) == GTK_TEXT_DIR_RTL) offset = available - size - offset;

    GtkAllocation a = horizontal ? GtkAllocation{ offset, 0, size, height } : GtkAllocation{ 0, offset, width, size };
    gtk_widget_size_allocate(self->child, &a, horizontal ? baseline : -1);
}

static GtkSizeRequestMode
orion_clamp_get_request_mode(GtkWidget* widget)
{
    OrionClamp* self = ORION_CLAMP(widget);
    return self->orientation == GTK_ORIENTATION_HORIZONTAL ? GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH : GTK_SIZE_REQUEST_WIDTH_FOR_HEIGHT;
}

static void
orion_clamp_compute_expand(GtkWidget* widget, gboolean* hexpand, gboolean* vexpand)
{
    OrionClamp* self = ORION_CLAMP(widget);
    *hexpand = self->child && gtk_widget_compute_expand(self->child, GTK_ORIENTATION_HORIZONTAL);
    *vexpand = self->child && gtk_widget_compute_expand(self->child, GTK_ORIENTATION_VERTICAL);
}

static void
orion_clamp_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionClamp* self = ORION_CLAMP(object);
    switch (id) {
        case PROP_CHILD: g_value_set_object(value, self->child); break;
        case PROP_MAXIMUM_SIZE: g_value_set_int(value, self->maximum_size); break;
        case PROP_TIGHTENING_THRESHOLD: g_value_set_int(value, self->tightening_threshold); break;
        case PROP_ORIENTATION: g_value_set_enum(value, self->orientation); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_clamp_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionClamp* self = ORION_CLAMP(object);
    switch (id) {
        case PROP_CHILD: orion_clamp_set_child(self, GTK_WIDGET(g_value_get_object(value))); break;
        case PROP_MAXIMUM_SIZE:
            self->maximum_size = g_value_get_int(value);
            gtk_widget_queue_resize(GTK_WIDGET(self));
            break;
        case PROP_TIGHTENING_THRESHOLD:
            self->tightening_threshold = g_value_get_int(value);
            gtk_widget_queue_resize(GTK_WIDGET(self));
            break;
        case PROP_ORIENTATION: {
            GtkOrientation o = (GtkOrientation)g_value_get_enum(value);
            if (o != self->orientation) {
                self->orientation = o;
                gtk_widget_queue_resize(GTK_WIDGET(self));
                g_object_notify(object, "orientation");
            }
            break;
        }
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_clamp_dispose(GObject* object)
{
    g_clear_pointer(&ORION_CLAMP(object)->child, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_clamp_parent_class)->dispose(object);
}

static void
orion_clamp_class_init(OrionClampClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_clamp_get_property;
    object_class->set_property = orion_clamp_set_property;
    object_class->dispose = orion_clamp_dispose;
    widget_class->measure = orion_clamp_measure;
    widget_class->size_allocate = orion_clamp_size_allocate;
    widget_class->get_request_mode = orion_clamp_get_request_mode;
    widget_class->compute_expand = orion_clamp_compute_expand;

    const GParamFlags rw = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
    props[PROP_CHILD] = g_param_spec_object("child", NULL, NULL, GTK_TYPE_WIDGET, rw);
    props[PROP_MAXIMUM_SIZE] = g_param_spec_int("maximum-size", NULL, NULL, 0, G_MAXINT, 600, rw);
    props[PROP_TIGHTENING_THRESHOLD] = g_param_spec_int("tightening-threshold", NULL, NULL, 0, G_MAXINT, 400, rw);
    g_object_class_install_properties(object_class, PROP_ORIENTATION, props);
    g_object_class_override_property(object_class, PROP_ORIENTATION, "orientation");

    gtk_widget_class_set_css_name(widget_class, "clamp");
}

static void
orion_clamp_init(OrionClamp* self)
{
    self->orientation = GTK_ORIENTATION_HORIZONTAL;
    self->maximum_size = 600;
    self->tightening_threshold = 400;
}

static void
orion_clamp_buildable_add_child(GtkBuildable* buildable, GtkBuilder* builder, GObject* child, const char* type)
{
    if (!type && GTK_IS_WIDGET(child)) {
        orion_clamp_set_child(ORION_CLAMP(buildable), GTK_WIDGET(child));
    } else {
        parent_buildable_iface->add_child(buildable, builder, child, type);
    }
}

static void
orion_clamp_buildable_init(GtkBuildableIface* iface)
{
    parent_buildable_iface = (GtkBuildableIface*)g_type_interface_peek_parent(iface);
    iface->add_child = orion_clamp_buildable_add_child;
}

GtkWidget*
orion_clamp_new(void)
{
    return GTK_WIDGET(g_object_new(ORION_TYPE_CLAMP, NULL));
}

GtkWidget*
orion_clamp_get_child(OrionClamp* self)
{
    g_return_val_if_fail(ORION_IS_CLAMP(self), NULL);
    return self->child;
}

void
orion_clamp_set_child(OrionClamp* self, GtkWidget* child)
{
    g_return_if_fail(ORION_IS_CLAMP(self));
    if (self->child == child) return;
    if (self->child) gtk_widget_unparent(self->child);
    self->child = child;
    if (child) gtk_widget_set_parent(child, GTK_WIDGET(self));
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_CHILD]);
}
