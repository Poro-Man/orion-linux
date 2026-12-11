#include "widget/orion_toolbar_view.h"

struct _OrionToolbarView
{
    GtkWidget parent;

    GtkWidget* top_bars;     // vertical GtkBox, css class "top-bar"
    GtkWidget* bottom_bars;  // vertical GtkBox, css class "bottom-bar"
    GtkWidget* content;

    OrionToolbarStyle top_style;
    OrionToolbarStyle bottom_style;
    gboolean extend_content_to_top_edge;
};

static void orion_toolbar_view_buildable_init(GtkBuildableIface* iface);
static GtkBuildableIface* parent_buildable_iface;

G_DEFINE_FINAL_TYPE_WITH_CODE(OrionToolbarView, orion_toolbar_view, GTK_TYPE_WIDGET,
    G_IMPLEMENT_INTERFACE(GTK_TYPE_BUILDABLE, orion_toolbar_view_buildable_init))

enum {
    PROP_0,
    PROP_CONTENT,
    PROP_TOP_BAR_STYLE,
    PROP_BOTTOM_BAR_STYLE,
    PROP_EXTEND_CONTENT_TO_TOP_EDGE,
    N_PROPS,
};

static GParamSpec* props[N_PROPS];

GType
orion_toolbar_style_get_type(void)
{
    static gsize type_id = 0;
    if (g_once_init_enter(&type_id)) {
        // Nicks match AdwToolbarStyle; names accept the Blueprint spelling.
        static const GEnumValue values[] = {
            { ORION_TOOLBAR_FLAT, "flat", "flat" },
            { ORION_TOOLBAR_RAISED, "raised", "raised" },
            { ORION_TOOLBAR_RAISED_BORDER, "raised_border", "raised-border" },
            { 0, NULL, NULL },
        };
        g_once_init_leave(&type_id, g_enum_register_static("OrionToolbarStyle", values));
    }
    return type_id;
}

static void
apply_style(GtkWidget* bars, OrionToolbarStyle style)
{
    gtk_widget_remove_css_class(bars, "raised");
    gtk_widget_remove_css_class(bars, "border");
    if (style != ORION_TOOLBAR_FLAT) gtk_widget_add_css_class(bars, "raised");
    if (style == ORION_TOOLBAR_RAISED_BORDER) gtk_widget_add_css_class(bars, "border");
}

// --- layout ---------------------------------------------------------------

static void
measure_child(GtkWidget* child, GtkOrientation orientation, int for_size, int* min, int* nat)
{
    *min = *nat = 0;
    if (child && gtk_widget_should_layout(child)) {
        gtk_widget_measure(child, orientation, for_size, min, nat, NULL, NULL);
    }
}

static void
orion_toolbar_view_measure(GtkWidget* widget, GtkOrientation orientation, int for_size,
                           int* minimum, int* natural, int* minimum_baseline, int* natural_baseline)
{
    OrionToolbarView* self = ORION_TOOLBAR_VIEW(widget);
    int top_min, top_nat, content_min, content_nat, bottom_min, bottom_nat;
    measure_child(self->top_bars, orientation, for_size, &top_min, &top_nat);
    measure_child(self->content, orientation, for_size, &content_min, &content_nat);
    measure_child(self->bottom_bars, orientation, for_size, &bottom_min, &bottom_nat);

    if (orientation == GTK_ORIENTATION_HORIZONTAL) {
        *minimum = MAX(top_min, MAX(content_min, bottom_min));
        *natural = MAX(top_nat, MAX(content_nat, bottom_nat));
    } else if (self->extend_content_to_top_edge) {
        *minimum = MAX(top_min, content_min) + bottom_min;
        *natural = MAX(top_nat, content_nat) + bottom_nat;
    } else {
        *minimum = top_min + content_min + bottom_min;
        *natural = top_nat + content_nat + bottom_nat;
    }
    *minimum_baseline = *natural_baseline = -1;
}

static int
bar_height(GtkWidget* bars, int width, int available)
{
    if (!gtk_widget_should_layout(bars)) return 0;
    int min, nat;
    gtk_widget_measure(bars, GTK_ORIENTATION_VERTICAL, width, &min, &nat, NULL, NULL);
    return CLAMP(nat, min, MAX(min, available));
}

static void
orion_toolbar_view_size_allocate(GtkWidget* widget, int width, int height, int baseline)
{
    OrionToolbarView* self = ORION_TOOLBAR_VIEW(widget);

    int top_h = bar_height(self->top_bars, width, height);
    int bottom_h = bar_height(self->bottom_bars, width, MAX(0, height - top_h));

    if (self->content && gtk_widget_should_layout(self->content)) {
        int y = self->extend_content_to_top_edge ? 0 : top_h;
        GtkAllocation alloc = { 0, y, width, MAX(0, height - y - bottom_h) };
        gtk_widget_size_allocate(self->content, &alloc, -1);
    }
    if (gtk_widget_should_layout(self->top_bars)) {
        GtkAllocation alloc = { 0, 0, width, top_h };
        gtk_widget_size_allocate(self->top_bars, &alloc, -1);
    }
    if (gtk_widget_should_layout(self->bottom_bars)) {
        GtkAllocation alloc = { 0, height - bottom_h, width, bottom_h };
        gtk_widget_size_allocate(self->bottom_bars, &alloc, -1);
    }
}

static GtkSizeRequestMode
orion_toolbar_view_get_request_mode(GtkWidget*)
{
    return GTK_SIZE_REQUEST_HEIGHT_FOR_WIDTH;
}

// Expand when any child wants to, as a box would.
static void
orion_toolbar_view_compute_expand(GtkWidget* widget, gboolean* hexpand, gboolean* vexpand)
{
    *hexpand = *vexpand = FALSE;
    for (GtkWidget* c = gtk_widget_get_first_child(widget); c; c = gtk_widget_get_next_sibling(c)) {
        *hexpand = *hexpand || gtk_widget_compute_expand(c, GTK_ORIENTATION_HORIZONTAL);
        *vexpand = *vexpand || gtk_widget_compute_expand(c, GTK_ORIENTATION_VERTICAL);
    }
}

// Bars without visible children take no space.
static void
update_bars_visibility(GtkWidget* bars)
{
    gboolean any = FALSE;
    for (GtkWidget* c = gtk_widget_get_first_child(bars); c && !any; c = gtk_widget_get_next_sibling(c)) {
        any = gtk_widget_get_visible(c);
    }
    gtk_widget_set_visible(bars, any);
}

static void
on_bar_child_visible(GObject* child, GParamSpec*, gpointer)
{
    GtkWidget* bars = gtk_widget_get_parent(GTK_WIDGET(child));
    if (bars) update_bars_visibility(bars);
}

static void
add_bar(GtkWidget* bars, GtkWidget* widget)
{
    gtk_box_append(GTK_BOX(bars), widget);
    g_signal_connect(widget, "notify::visible", G_CALLBACK(on_bar_child_visible), NULL);
    update_bars_visibility(bars);
}

// --- GObject --------------------------------------------------------------

static void
orion_toolbar_view_get_property(GObject* object, guint prop_id, GValue* value, GParamSpec* pspec)
{
    OrionToolbarView* self = ORION_TOOLBAR_VIEW(object);
    switch (prop_id) {
        case PROP_CONTENT: g_value_set_object(value, self->content); break;
        case PROP_TOP_BAR_STYLE: g_value_set_enum(value, self->top_style); break;
        case PROP_BOTTOM_BAR_STYLE: g_value_set_enum(value, self->bottom_style); break;
        case PROP_EXTEND_CONTENT_TO_TOP_EDGE: g_value_set_boolean(value, self->extend_content_to_top_edge); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    }
}

static void
orion_toolbar_view_set_property(GObject* object, guint prop_id, const GValue* value, GParamSpec* pspec)
{
    OrionToolbarView* self = ORION_TOOLBAR_VIEW(object);
    switch (prop_id) {
        case PROP_CONTENT: orion_toolbar_view_set_content(self, GTK_WIDGET(g_value_get_object(value))); break;
        case PROP_TOP_BAR_STYLE: orion_toolbar_view_set_top_bar_style(self, (OrionToolbarStyle)g_value_get_enum(value)); break;
        case PROP_BOTTOM_BAR_STYLE: orion_toolbar_view_set_bottom_bar_style(self, (OrionToolbarStyle)g_value_get_enum(value)); break;
        case PROP_EXTEND_CONTENT_TO_TOP_EDGE: orion_toolbar_view_set_extend_content_to_top_edge(self, g_value_get_boolean(value)); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    }
}

static void
orion_toolbar_view_dispose(GObject* object)
{
    OrionToolbarView* self = ORION_TOOLBAR_VIEW(object);
    g_clear_pointer(&self->content, gtk_widget_unparent);
    g_clear_pointer(&self->top_bars, gtk_widget_unparent);
    g_clear_pointer(&self->bottom_bars, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_toolbar_view_parent_class)->dispose(object);
}

static void
orion_toolbar_view_class_init(OrionToolbarViewClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);

    object_class->get_property = orion_toolbar_view_get_property;
    object_class->set_property = orion_toolbar_view_set_property;
    object_class->dispose = orion_toolbar_view_dispose;

    widget_class->measure = orion_toolbar_view_measure;
    widget_class->size_allocate = orion_toolbar_view_size_allocate;
    widget_class->get_request_mode = orion_toolbar_view_get_request_mode;
    widget_class->compute_expand = orion_toolbar_view_compute_expand;

    const GParamFlags rw = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);
    props[PROP_CONTENT] = g_param_spec_object("content", NULL, NULL, GTK_TYPE_WIDGET, rw);
    props[PROP_TOP_BAR_STYLE] = g_param_spec_enum("top-bar-style", NULL, NULL,
        ORION_TYPE_TOOLBAR_STYLE, ORION_TOOLBAR_FLAT, rw);
    props[PROP_BOTTOM_BAR_STYLE] = g_param_spec_enum("bottom-bar-style", NULL, NULL,
        ORION_TYPE_TOOLBAR_STYLE, ORION_TOOLBAR_FLAT, rw);
    props[PROP_EXTEND_CONTENT_TO_TOP_EDGE] = g_param_spec_boolean("extend-content-to-top-edge", NULL, NULL, FALSE, rw);
    g_object_class_install_properties(object_class, N_PROPS, props);

    // Same CSS node name as AdwToolbarView, so existing styles keep applying.
    gtk_widget_class_set_css_name(widget_class, "toolbarview");
}

static void
orion_toolbar_view_init(OrionToolbarView* self)
{
    self->top_bars = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(self->top_bars, "top-bar");
    gtk_widget_set_visible(self->top_bars, FALSE);
    gtk_widget_set_parent(self->top_bars, GTK_WIDGET(self));

    self->bottom_bars = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(self->bottom_bars, "bottom-bar");
    gtk_widget_set_visible(self->bottom_bars, FALSE);
    gtk_widget_set_parent(self->bottom_bars, GTK_WIDGET(self));
}

// --- GtkBuildable: [top], [bottom], and the content as default child -------

static void
orion_toolbar_view_buildable_add_child(GtkBuildable* buildable, GtkBuilder* builder, GObject* child, const char* type)
{
    OrionToolbarView* self = ORION_TOOLBAR_VIEW(buildable);
    if (g_strcmp0(type, "top") == 0) {
        orion_toolbar_view_add_top_bar(self, GTK_WIDGET(child));
    } else if (g_strcmp0(type, "bottom") == 0) {
        orion_toolbar_view_add_bottom_bar(self, GTK_WIDGET(child));
    } else if (!type && GTK_IS_WIDGET(child)) {
        orion_toolbar_view_set_content(self, GTK_WIDGET(child));
    } else {
        parent_buildable_iface->add_child(buildable, builder, child, type);
    }
}

static void
orion_toolbar_view_buildable_init(GtkBuildableIface* iface)
{
    parent_buildable_iface = (GtkBuildableIface*)g_type_interface_peek_parent(iface);
    iface->add_child = orion_toolbar_view_buildable_add_child;
}

// --- public API -------------------------------------------------------------

GtkWidget*
orion_toolbar_view_new(void)
{
    return GTK_WIDGET(g_object_new(ORION_TYPE_TOOLBAR_VIEW, NULL));
}

void
orion_toolbar_view_set_content(OrionToolbarView* self, GtkWidget* content)
{
    g_return_if_fail(ORION_IS_TOOLBAR_VIEW(self));
    if (self->content == content) return;
    if (self->content) gtk_widget_unparent(self->content);
    self->content = content;
    if (content) {
        // First child, so the top bars are drawn over it when extended.
        gtk_widget_insert_after(content, GTK_WIDGET(self), NULL);
    }
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_CONTENT]);
}

GtkWidget*
orion_toolbar_view_get_content(OrionToolbarView* self)
{
    g_return_val_if_fail(ORION_IS_TOOLBAR_VIEW(self), NULL);
    return self->content;
}

void
orion_toolbar_view_add_top_bar(OrionToolbarView* self, GtkWidget* widget)
{
    g_return_if_fail(ORION_IS_TOOLBAR_VIEW(self));
    add_bar(self->top_bars, widget);
}

void
orion_toolbar_view_add_bottom_bar(OrionToolbarView* self, GtkWidget* widget)
{
    g_return_if_fail(ORION_IS_TOOLBAR_VIEW(self));
    add_bar(self->bottom_bars, widget);
}

void
orion_toolbar_view_set_top_bar_style(OrionToolbarView* self, OrionToolbarStyle style)
{
    g_return_if_fail(ORION_IS_TOOLBAR_VIEW(self));
    if (self->top_style == style) return;
    self->top_style = style;
    apply_style(self->top_bars, style);
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_TOP_BAR_STYLE]);
}

void
orion_toolbar_view_set_bottom_bar_style(OrionToolbarView* self, OrionToolbarStyle style)
{
    g_return_if_fail(ORION_IS_TOOLBAR_VIEW(self));
    if (self->bottom_style == style) return;
    self->bottom_style = style;
    apply_style(self->bottom_bars, style);
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_BOTTOM_BAR_STYLE]);
}

void
orion_toolbar_view_set_extend_content_to_top_edge(OrionToolbarView* self, gboolean extend)
{
    g_return_if_fail(ORION_IS_TOOLBAR_VIEW(self));
    extend = !!extend;
    if (self->extend_content_to_top_edge == extend) return;
    self->extend_content_to_top_edge = extend;
    gtk_widget_queue_resize(GTK_WIDGET(self));
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_EXTEND_CONTENT_TO_TOP_EDGE]);
}

gboolean
orion_toolbar_view_get_extend_content_to_top_edge(OrionToolbarView* self)
{
    g_return_val_if_fail(ORION_IS_TOOLBAR_VIEW(self), FALSE);
    return self->extend_content_to_top_edge;
}
