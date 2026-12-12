#include "widget/orion_bin.h"

typedef struct
{
    GtkWidget* child;
} OrionBinPrivate;

static void orion_bin_buildable_init(GtkBuildableIface* iface);
static GtkBuildableIface* parent_buildable_iface;

G_DEFINE_TYPE_WITH_CODE(OrionBin, orion_bin, GTK_TYPE_WIDGET,
    G_ADD_PRIVATE(OrionBin)
    G_IMPLEMENT_INTERFACE(GTK_TYPE_BUILDABLE, orion_bin_buildable_init))

enum { PROP_0, PROP_CHILD, N_PROPS };
static GParamSpec* props[N_PROPS];

static void
orion_bin_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    switch (id) {
        case PROP_CHILD: g_value_set_object(value, orion_bin_get_child(ORION_BIN(object))); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_bin_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    switch (id) {
        case PROP_CHILD: orion_bin_set_child(ORION_BIN(object), GTK_WIDGET(g_value_get_object(value))); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_bin_dispose(GObject* object)
{
    OrionBinPrivate* priv = (OrionBinPrivate*)orion_bin_get_instance_private(ORION_BIN(object));
    g_clear_pointer(&priv->child, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_bin_parent_class)->dispose(object);
}

static void
orion_bin_compute_expand(GtkWidget* widget, gboolean* hexpand, gboolean* vexpand)
{
    OrionBinPrivate* priv = (OrionBinPrivate*)orion_bin_get_instance_private(ORION_BIN(widget));
    *hexpand = priv->child && gtk_widget_compute_expand(priv->child, GTK_ORIENTATION_HORIZONTAL);
    *vexpand = priv->child && gtk_widget_compute_expand(priv->child, GTK_ORIENTATION_VERTICAL);
}

static void
orion_bin_class_init(OrionBinClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_bin_get_property;
    object_class->set_property = orion_bin_set_property;
    object_class->dispose = orion_bin_dispose;
    widget_class->compute_expand = orion_bin_compute_expand;

    props[PROP_CHILD] = g_param_spec_object("child", NULL, NULL, GTK_TYPE_WIDGET,
        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));
    g_object_class_install_properties(object_class, N_PROPS, props);

    gtk_widget_class_set_layout_manager_type(widget_class, GTK_TYPE_BIN_LAYOUT);
}

static void
orion_bin_init(OrionBin*)
{
}

static void
orion_bin_buildable_add_child(GtkBuildable* buildable, GtkBuilder* builder, GObject* child, const char* type)
{
    if (!type && GTK_IS_WIDGET(child)) {
        orion_bin_set_child(ORION_BIN(buildable), GTK_WIDGET(child));
    } else {
        parent_buildable_iface->add_child(buildable, builder, child, type);
    }
}

static void
orion_bin_buildable_init(GtkBuildableIface* iface)
{
    parent_buildable_iface = (GtkBuildableIface*)g_type_interface_peek_parent(iface);
    iface->add_child = orion_bin_buildable_add_child;
}

GtkWidget*
orion_bin_new(void)
{
    return GTK_WIDGET(g_object_new(ORION_TYPE_BIN, NULL));
}

GtkWidget*
orion_bin_get_child(OrionBin* self)
{
    g_return_val_if_fail(ORION_IS_BIN(self), NULL);
    return ((OrionBinPrivate*)orion_bin_get_instance_private(self))->child;
}

void
orion_bin_set_child(OrionBin* self, GtkWidget* child)
{
    g_return_if_fail(ORION_IS_BIN(self));
    OrionBinPrivate* priv = (OrionBinPrivate*)orion_bin_get_instance_private(self);
    if (priv->child == child) return;
    if (priv->child) gtk_widget_unparent(priv->child);
    priv->child = child;
    if (child) gtk_widget_set_parent(child, GTK_WIDGET(self));
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_CHILD]);
}
