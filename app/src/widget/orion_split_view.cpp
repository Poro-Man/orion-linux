#include "widget/orion_split_view.h"

#include <cmath>

namespace {

constexpr int default_min_sidebar_width = 180;
constexpr int default_max_sidebar_width = 280;
constexpr double default_sidebar_width_fraction = 0.25;
constexpr gint64 slide_duration_us = 250 * 1000;

const GParamFlags rw = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);

int
sidebar_width_for(int total, int min_w, int max_w, double fraction, int child_min)
{
    int w = (int)std::lround(total * fraction);
    w = CLAMP(w, min_w, MAX(min_w, max_w));
    return MAX(w, child_min);
}

void
measure_or_zero(GtkWidget* w, GtkOrientation o, int for_size, int* min, int* nat)
{
    *min = *nat = 0;
    if (w && gtk_widget_should_layout(w)) gtk_widget_measure(w, o, for_size, min, nat, NULL, NULL);
}

void
compute_expand_from_children(GtkWidget* widget, gboolean* hexpand, gboolean* vexpand)
{
    *hexpand = *vexpand = FALSE;
    for (GtkWidget* c = gtk_widget_get_first_child(widget); c; c = gtk_widget_get_next_sibling(c)) {
        *hexpand = *hexpand || gtk_widget_compute_expand(c, GTK_ORIENTATION_HORIZONTAL);
        *vexpand = *vexpand || gtk_widget_compute_expand(c, GTK_ORIENTATION_VERTICAL);
    }
}

void
replace_child(GtkWidget* parent, GtkWidget** slot, GtkWidget* child, GtkWidget* sibling_after, const char* css_class)
{
    if (*slot == child) return;
    if (*slot) {
        if (css_class) gtk_widget_remove_css_class(*slot, css_class);
        gtk_widget_unparent(*slot);
    }
    *slot = child;
    if (child) {
        if (sibling_after) gtk_widget_insert_before(child, parent, sibling_after);
        else gtk_widget_set_parent(child, parent);
        if (css_class) gtk_widget_add_css_class(child, css_class);
    }
}

} // namespace

// ===========================================================================
// OrionNavigationPage
// ===========================================================================

struct _OrionNavigationPage
{
    GtkWidget parent;
    GtkWidget* child;
    char* title;
};

static void orion_navigation_page_buildable_init(GtkBuildableIface* iface);
static GtkBuildableIface* page_parent_buildable;

G_DEFINE_FINAL_TYPE_WITH_CODE(OrionNavigationPage, orion_navigation_page, GTK_TYPE_WIDGET,
    G_IMPLEMENT_INTERFACE(GTK_TYPE_BUILDABLE, orion_navigation_page_buildable_init))

enum { PAGE_PROP_0, PAGE_PROP_CHILD, PAGE_PROP_TITLE, PAGE_N_PROPS };
static GParamSpec* page_props[PAGE_N_PROPS];

static void
orion_navigation_page_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionNavigationPage* self = ORION_NAVIGATION_PAGE(object);
    switch (id) {
        case PAGE_PROP_CHILD: g_value_set_object(value, self->child); break;
        case PAGE_PROP_TITLE: g_value_set_string(value, self->title); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_navigation_page_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionNavigationPage* self = ORION_NAVIGATION_PAGE(object);
    switch (id) {
        case PAGE_PROP_CHILD: orion_navigation_page_set_child(self, GTK_WIDGET(g_value_get_object(value))); break;
        case PAGE_PROP_TITLE: orion_navigation_page_set_title(self, g_value_get_string(value)); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_navigation_page_dispose(GObject* object)
{
    OrionNavigationPage* self = ORION_NAVIGATION_PAGE(object);
    g_clear_pointer(&self->child, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_navigation_page_parent_class)->dispose(object);
}

static void
orion_navigation_page_finalize(GObject* object)
{
    g_free(ORION_NAVIGATION_PAGE(object)->title);
    G_OBJECT_CLASS(orion_navigation_page_parent_class)->finalize(object);
}

static void
orion_navigation_page_class_init(OrionNavigationPageClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    object_class->get_property = orion_navigation_page_get_property;
    object_class->set_property = orion_navigation_page_set_property;
    object_class->dispose = orion_navigation_page_dispose;
    object_class->finalize = orion_navigation_page_finalize;

    page_props[PAGE_PROP_CHILD] = g_param_spec_object("child", NULL, NULL, GTK_TYPE_WIDGET, rw);
    page_props[PAGE_PROP_TITLE] = g_param_spec_string("title", NULL, NULL, "", rw);
    g_object_class_install_properties(object_class, PAGE_N_PROPS, page_props);

    gtk_widget_class_set_layout_manager_type(GTK_WIDGET_CLASS(klass), GTK_TYPE_BIN_LAYOUT);
    gtk_widget_class_set_css_name(GTK_WIDGET_CLASS(klass), "navigation-view-page");
}

static void
orion_navigation_page_init(OrionNavigationPage* self)
{
    self->title = g_strdup("");
}

static void
orion_navigation_page_buildable_add_child(GtkBuildable* buildable, GtkBuilder* builder, GObject* child, const char* type)
{
    if (!type && GTK_IS_WIDGET(child)) {
        orion_navigation_page_set_child(ORION_NAVIGATION_PAGE(buildable), GTK_WIDGET(child));
    } else {
        page_parent_buildable->add_child(buildable, builder, child, type);
    }
}

static void
orion_navigation_page_buildable_init(GtkBuildableIface* iface)
{
    page_parent_buildable = (GtkBuildableIface*)g_type_interface_peek_parent(iface);
    iface->add_child = orion_navigation_page_buildable_add_child;
}

GtkWidget*
orion_navigation_page_new(GtkWidget* child, const char* title)
{
    return GTK_WIDGET(g_object_new(ORION_TYPE_NAVIGATION_PAGE, "child", child, "title", title, NULL));
}

GtkWidget*
orion_navigation_page_get_child(OrionNavigationPage* self)
{
    g_return_val_if_fail(ORION_IS_NAVIGATION_PAGE(self), NULL);
    return self->child;
}

void
orion_navigation_page_set_child(OrionNavigationPage* self, GtkWidget* child)
{
    g_return_if_fail(ORION_IS_NAVIGATION_PAGE(self));
    if (self->child == child) return;
    replace_child(GTK_WIDGET(self), &self->child, child, NULL, NULL);
    g_object_notify_by_pspec(G_OBJECT(self), page_props[PAGE_PROP_CHILD]);
}

const char*
orion_navigation_page_get_title(OrionNavigationPage* self)
{
    g_return_val_if_fail(ORION_IS_NAVIGATION_PAGE(self), NULL);
    return self->title;
}

void
orion_navigation_page_set_title(OrionNavigationPage* self, const char* title)
{
    g_return_if_fail(ORION_IS_NAVIGATION_PAGE(self));
    if (g_strcmp0(self->title, title) == 0) return;
    g_free(self->title);
    self->title = g_strdup(title ? title : "");
    g_object_notify_by_pspec(G_OBJECT(self), page_props[PAGE_PROP_TITLE]);
}

// ===========================================================================
// OrionNavigationSplitView
// ===========================================================================

struct _OrionNavigationSplitView
{
    GtkWidget parent;
    GtkWidget* sidebar;
    GtkWidget* content;
    int min_sidebar_width;
    int max_sidebar_width;
    double sidebar_width_fraction;
};

G_DEFINE_FINAL_TYPE(OrionNavigationSplitView, orion_navigation_split_view, GTK_TYPE_WIDGET)

enum {
    NSV_PROP_0, NSV_PROP_SIDEBAR, NSV_PROP_CONTENT,
    NSV_PROP_MIN_SIDEBAR_WIDTH, NSV_PROP_MAX_SIDEBAR_WIDTH, NSV_PROP_SIDEBAR_WIDTH_FRACTION,
    NSV_N_PROPS
};
static GParamSpec* nsv_props[NSV_N_PROPS];

static void
orion_navigation_split_view_measure(GtkWidget* widget, GtkOrientation o, int for_size,
                                    int* min, int* nat, int* min_baseline, int* nat_baseline)
{
    OrionNavigationSplitView* self = ORION_NAVIGATION_SPLIT_VIEW(widget);
    int s_min, s_nat, c_min, c_nat;
    if (o == GTK_ORIENTATION_HORIZONTAL) {
        measure_or_zero(self->sidebar, o, -1, &s_min, &s_nat);
        measure_or_zero(self->content, o, -1, &c_min, &c_nat);
        int sidebar_min = self->sidebar ? MAX(s_min, self->min_sidebar_width) : 0;
        int sidebar_nat = self->sidebar ? MAX(s_min, self->max_sidebar_width) : 0;
        *min = sidebar_min + c_min;
        *nat = sidebar_nat + c_nat;
    } else {
        measure_or_zero(self->sidebar, o, -1, &s_min, &s_nat);
        measure_or_zero(self->content, o, -1, &c_min, &c_nat);
        *min = MAX(s_min, c_min);
        *nat = MAX(s_nat, c_nat);
    }
    *min_baseline = *nat_baseline = -1;
}

static void
orion_navigation_split_view_size_allocate(GtkWidget* widget, int width, int height, int)
{
    OrionNavigationSplitView* self = ORION_NAVIGATION_SPLIT_VIEW(widget);
    int sidebar_w = 0;
    if (self->sidebar && gtk_widget_should_layout(self->sidebar)) {
        int s_min, s_nat;
        gtk_widget_measure(self->sidebar, GTK_ORIENTATION_HORIZONTAL, height, &s_min, &s_nat, NULL, NULL);
        sidebar_w = sidebar_width_for(width, self->min_sidebar_width, self->max_sidebar_width,
                                      self->sidebar_width_fraction, s_min);
        sidebar_w = MIN(sidebar_w, width);
        GtkAllocation a = { 0, 0, sidebar_w, height };
        gtk_widget_size_allocate(self->sidebar, &a, -1);
    }
    if (self->content && gtk_widget_should_layout(self->content)) {
        GtkAllocation a = { sidebar_w, 0, MAX(0, width - sidebar_w), height };
        gtk_widget_size_allocate(self->content, &a, -1);
    }
}

static void
orion_navigation_split_view_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionNavigationSplitView* self = ORION_NAVIGATION_SPLIT_VIEW(object);
    switch (id) {
        case NSV_PROP_SIDEBAR: g_value_set_object(value, self->sidebar); break;
        case NSV_PROP_CONTENT: g_value_set_object(value, self->content); break;
        case NSV_PROP_MIN_SIDEBAR_WIDTH: g_value_set_int(value, self->min_sidebar_width); break;
        case NSV_PROP_MAX_SIDEBAR_WIDTH: g_value_set_int(value, self->max_sidebar_width); break;
        case NSV_PROP_SIDEBAR_WIDTH_FRACTION: g_value_set_double(value, self->sidebar_width_fraction); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_navigation_split_view_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionNavigationSplitView* self = ORION_NAVIGATION_SPLIT_VIEW(object);
    switch (id) {
        case NSV_PROP_SIDEBAR: orion_navigation_split_view_set_sidebar(self, ORION_NAVIGATION_PAGE(g_value_get_object(value))); break;
        case NSV_PROP_CONTENT: orion_navigation_split_view_set_content(self, ORION_NAVIGATION_PAGE(g_value_get_object(value))); break;
        case NSV_PROP_MIN_SIDEBAR_WIDTH: self->min_sidebar_width = g_value_get_int(value); gtk_widget_queue_resize(GTK_WIDGET(self)); break;
        case NSV_PROP_MAX_SIDEBAR_WIDTH: self->max_sidebar_width = g_value_get_int(value); gtk_widget_queue_resize(GTK_WIDGET(self)); break;
        case NSV_PROP_SIDEBAR_WIDTH_FRACTION: self->sidebar_width_fraction = g_value_get_double(value); gtk_widget_queue_resize(GTK_WIDGET(self)); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_navigation_split_view_dispose(GObject* object)
{
    OrionNavigationSplitView* self = ORION_NAVIGATION_SPLIT_VIEW(object);
    g_clear_pointer(&self->sidebar, gtk_widget_unparent);
    g_clear_pointer(&self->content, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_navigation_split_view_parent_class)->dispose(object);
}

static void
orion_navigation_split_view_class_init(OrionNavigationSplitViewClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_navigation_split_view_get_property;
    object_class->set_property = orion_navigation_split_view_set_property;
    object_class->dispose = orion_navigation_split_view_dispose;
    widget_class->measure = orion_navigation_split_view_measure;
    widget_class->size_allocate = orion_navigation_split_view_size_allocate;
    widget_class->compute_expand = compute_expand_from_children;

    nsv_props[NSV_PROP_SIDEBAR] = g_param_spec_object("sidebar", NULL, NULL, ORION_TYPE_NAVIGATION_PAGE, rw);
    nsv_props[NSV_PROP_CONTENT] = g_param_spec_object("content", NULL, NULL, ORION_TYPE_NAVIGATION_PAGE, rw);
    nsv_props[NSV_PROP_MIN_SIDEBAR_WIDTH] = g_param_spec_int("min-sidebar-width", NULL, NULL, 0, G_MAXINT, default_min_sidebar_width, rw);
    nsv_props[NSV_PROP_MAX_SIDEBAR_WIDTH] = g_param_spec_int("max-sidebar-width", NULL, NULL, 0, G_MAXINT, default_max_sidebar_width, rw);
    nsv_props[NSV_PROP_SIDEBAR_WIDTH_FRACTION] = g_param_spec_double("sidebar-width-fraction", NULL, NULL, 0, 1, default_sidebar_width_fraction, rw);
    g_object_class_install_properties(object_class, NSV_N_PROPS, nsv_props);

    gtk_widget_class_set_css_name(widget_class, "navigation-split-view");
}

static void
orion_navigation_split_view_init(OrionNavigationSplitView* self)
{
    self->min_sidebar_width = default_min_sidebar_width;
    self->max_sidebar_width = default_max_sidebar_width;
    self->sidebar_width_fraction = default_sidebar_width_fraction;
}

OrionNavigationPage*
orion_navigation_split_view_get_sidebar(OrionNavigationSplitView* self)
{
    g_return_val_if_fail(ORION_IS_NAVIGATION_SPLIT_VIEW(self), NULL);
    return self->sidebar ? ORION_NAVIGATION_PAGE(self->sidebar) : NULL;
}

void
orion_navigation_split_view_set_sidebar(OrionNavigationSplitView* self, OrionNavigationPage* page)
{
    g_return_if_fail(ORION_IS_NAVIGATION_SPLIT_VIEW(self));
    if (self->sidebar == GTK_WIDGET(page)) return;
    replace_child(GTK_WIDGET(self), &self->sidebar, GTK_WIDGET(page), self->content, "sidebar-pane");
    g_object_notify_by_pspec(G_OBJECT(self), nsv_props[NSV_PROP_SIDEBAR]);
}

OrionNavigationPage*
orion_navigation_split_view_get_content(OrionNavigationSplitView* self)
{
    g_return_val_if_fail(ORION_IS_NAVIGATION_SPLIT_VIEW(self), NULL);
    return self->content ? ORION_NAVIGATION_PAGE(self->content) : NULL;
}

void
orion_navigation_split_view_set_content(OrionNavigationSplitView* self, OrionNavigationPage* page)
{
    g_return_if_fail(ORION_IS_NAVIGATION_SPLIT_VIEW(self));
    if (self->content == GTK_WIDGET(page)) return;
    replace_child(GTK_WIDGET(self), &self->content, GTK_WIDGET(page), NULL, "content-pane");
    g_object_notify_by_pspec(G_OBJECT(self), nsv_props[NSV_PROP_CONTENT]);
}

// ===========================================================================
// OrionOverlaySplitView
// ===========================================================================

struct _OrionOverlaySplitView
{
    GtkWidget parent;
    GtkWidget* sidebar;
    GtkWidget* content;

    gboolean show_sidebar;
    gboolean collapsed;
    GtkPackType sidebar_position;
    int min_sidebar_width;
    int max_sidebar_width;
    double sidebar_width_fraction;

    // How much of the sidebar is shown: 0 hidden, 1 shown. Animated.
    double progress;
    double anim_from;
    gint64 anim_start_us;
    guint tick_id;
    guint finish_timeout_id;  // ends the slide if no frames come (window not on screen)
};

G_DEFINE_FINAL_TYPE(OrionOverlaySplitView, orion_overlay_split_view, GTK_TYPE_WIDGET)

enum {
    OSV_PROP_0, OSV_PROP_SIDEBAR, OSV_PROP_CONTENT, OSV_PROP_SHOW_SIDEBAR, OSV_PROP_COLLAPSED,
    OSV_PROP_SIDEBAR_POSITION, OSV_PROP_MIN_SIDEBAR_WIDTH, OSV_PROP_MAX_SIDEBAR_WIDTH,
    OSV_PROP_SIDEBAR_WIDTH_FRACTION, OSV_N_PROPS
};
static GParamSpec* osv_props[OSV_N_PROPS];

static int
osv_sidebar_width(OrionOverlaySplitView* self, int total, int height)
{
    int s_min, s_nat;
    gtk_widget_measure(self->sidebar, GTK_ORIENTATION_HORIZONTAL, height, &s_min, &s_nat, NULL, NULL);
    return MIN(total, sidebar_width_for(total, self->min_sidebar_width, self->max_sidebar_width,
                                        self->sidebar_width_fraction, s_min));
}

static void
osv_update_sidebar_child_visible(OrionOverlaySplitView* self)
{
    if (self->sidebar) gtk_widget_set_child_visible(self->sidebar, self->progress > 0.0);
}

static void
orion_overlay_split_view_measure(GtkWidget* widget, GtkOrientation o, int for_size,
                                 int* min, int* nat, int* min_baseline, int* nat_baseline)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(widget);
    int s_min, s_nat, c_min, c_nat;
    measure_or_zero(self->sidebar, o, -1, &s_min, &s_nat);
    measure_or_zero(self->content, o, -1, &c_min, &c_nat);
    if (o == GTK_ORIENTATION_HORIZONTAL) {
        int sidebar_min = self->sidebar ? MAX(s_min, self->min_sidebar_width) : 0;
        int sidebar_nat = self->sidebar ? MAX(s_min, self->max_sidebar_width) : 0;
        if (self->collapsed || !self->show_sidebar) {
            *min = self->collapsed ? MAX(c_min, sidebar_min) : c_min;
            *nat = MAX(c_nat, self->collapsed ? sidebar_nat : 0);
        } else {
            *min = c_min + sidebar_min;
            *nat = c_nat + sidebar_nat;
        }
    } else {
        *min = MAX(s_min, c_min);
        *nat = MAX(s_nat, c_nat);
    }
    *min_baseline = *nat_baseline = -1;
}

static void
orion_overlay_split_view_size_allocate(GtkWidget* widget, int width, int height, int)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(widget);
    gboolean at_start = self->sidebar_position == GTK_PACK_START;

    int sidebar_w = 0;
    int shown_w = 0;
    if (self->sidebar && gtk_widget_get_visible(self->sidebar)) {
        sidebar_w = osv_sidebar_width(self, width, height);
        shown_w = (int)std::lround(sidebar_w * self->progress);
    }

    // Content: beside the shown part of the sidebar, or under it when collapsed.
    // Never narrower than its minimum: while the sidebar slides, the
    // content may be overlapped instead.
    if (self->content && gtk_widget_should_layout(self->content)) {
        int reserved = self->collapsed ? 0 : shown_w;
        int c_min, c_nat;
        gtk_widget_measure(self->content, GTK_ORIENTATION_HORIZONTAL, height, &c_min, &c_nat, NULL, NULL);
        int content_w = MAX(width - reserved, MIN(c_min, width));
        GtkAllocation a = { at_start ? width - content_w : 0, 0, content_w, height };
        gtk_widget_size_allocate(self->content, &a, -1);
    }

    // Sidebar: full width, slid in by `progress`.
    if (self->sidebar && gtk_widget_get_visible(self->sidebar)) {
        int x = at_start ? shown_w - sidebar_w : width - shown_w;
        GtkAllocation a = { x, 0, sidebar_w, height };
        gtk_widget_size_allocate(self->sidebar, &a, -1);
    }
}

static void
osv_stop_animation(OrionOverlaySplitView* self)
{
    if (self->tick_id) {
        gtk_widget_remove_tick_callback(GTK_WIDGET(self), self->tick_id);
        self->tick_id = 0;
    }
    g_clear_handle_id(&self->finish_timeout_id, g_source_remove);
}

static gboolean
osv_finish_timeout(gpointer user_data)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(user_data);
    self->finish_timeout_id = 0;
    if (self->tick_id) {
        gtk_widget_remove_tick_callback(GTK_WIDGET(self), self->tick_id);
        self->tick_id = 0;
    }
    self->progress = self->show_sidebar ? 1.0 : 0.0;
    osv_update_sidebar_child_visible(self);
    gtk_widget_queue_resize(GTK_WIDGET(self));
    return G_SOURCE_REMOVE;
}

static gboolean
osv_tick(GtkWidget* widget, GdkFrameClock* clock, gpointer)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(widget);
    double target = self->show_sidebar ? 1.0 : 0.0;
    double t = (double)(gdk_frame_clock_get_frame_time(clock) - self->anim_start_us) / slide_duration_us;
    if (t >= 1.0) {
        self->progress = target;
        self->tick_id = 0;
        g_clear_handle_id(&self->finish_timeout_id, g_source_remove);
        osv_update_sidebar_child_visible(self);
        gtk_widget_queue_resize(widget);
        return G_SOURCE_REMOVE;
    }
    double eased = 1.0 - std::pow(1.0 - t, 3.0);  // ease-out cubic
    self->progress = self->anim_from + (target - self->anim_from) * eased;
    osv_update_sidebar_child_visible(self);
    gtk_widget_queue_resize(widget);
    return G_SOURCE_CONTINUE;
}

static void
osv_animate_to_target(OrionOverlaySplitView* self)
{
    GtkWidget* widget = GTK_WIDGET(self);
    double target = self->show_sidebar ? 1.0 : 0.0;

    gboolean animate = FALSE;
    g_object_get(gtk_widget_get_settings(widget), "gtk-enable-animations", &animate, NULL);
    animate = animate && gtk_widget_get_mapped(widget) && self->sidebar;

    osv_stop_animation(self);
    if (!animate || self->progress == target) {
        self->progress = target;
        osv_update_sidebar_child_visible(self);
        gtk_widget_queue_resize(widget);
        return;
    }
    self->anim_from = self->progress;
    self->anim_start_us = g_get_monotonic_time();
    if (GdkFrameClock* clock = gtk_widget_get_frame_clock(widget)) {
        self->anim_start_us = gdk_frame_clock_get_frame_time(clock);
    }
    osv_update_sidebar_child_visible(self);
    self->tick_id = gtk_widget_add_tick_callback(widget, osv_tick, NULL, NULL);
    self->finish_timeout_id = g_timeout_add(slide_duration_us / 1000 + 100, osv_finish_timeout, self);
}

// When collapsed, a click outside the shown sidebar hides it.
static void
osv_on_click_pressed(GtkGestureClick* gesture, int, double x, double y, gpointer user_data)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(user_data);
    if (!self->collapsed || !self->show_sidebar || !self->sidebar) return;
    graphene_rect_t bounds;
    if (gtk_widget_compute_bounds(self->sidebar, GTK_WIDGET(self), &bounds)) {
        graphene_point_t p = GRAPHENE_POINT_INIT((float)x, (float)y);
        if (graphene_rect_contains_point(&bounds, &p)) return;
    }
    orion_overlay_split_view_set_show_sidebar(self, FALSE);
}

static gboolean
osv_on_escape(GtkWidget* widget, GVariant*, gpointer)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(widget);
    if (!self->collapsed || !self->show_sidebar) return FALSE;
    orion_overlay_split_view_set_show_sidebar(self, FALSE);
    return TRUE;
}

static void
orion_overlay_split_view_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(object);
    switch (id) {
        case OSV_PROP_SIDEBAR: g_value_set_object(value, self->sidebar); break;
        case OSV_PROP_CONTENT: g_value_set_object(value, self->content); break;
        case OSV_PROP_SHOW_SIDEBAR: g_value_set_boolean(value, self->show_sidebar); break;
        case OSV_PROP_COLLAPSED: g_value_set_boolean(value, self->collapsed); break;
        case OSV_PROP_SIDEBAR_POSITION: g_value_set_enum(value, self->sidebar_position); break;
        case OSV_PROP_MIN_SIDEBAR_WIDTH: g_value_set_int(value, self->min_sidebar_width); break;
        case OSV_PROP_MAX_SIDEBAR_WIDTH: g_value_set_int(value, self->max_sidebar_width); break;
        case OSV_PROP_SIDEBAR_WIDTH_FRACTION: g_value_set_double(value, self->sidebar_width_fraction); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_overlay_split_view_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(object);
    switch (id) {
        case OSV_PROP_SIDEBAR: orion_overlay_split_view_set_sidebar(self, GTK_WIDGET(g_value_get_object(value))); break;
        case OSV_PROP_CONTENT: orion_overlay_split_view_set_content(self, GTK_WIDGET(g_value_get_object(value))); break;
        case OSV_PROP_SHOW_SIDEBAR: orion_overlay_split_view_set_show_sidebar(self, g_value_get_boolean(value)); break;
        case OSV_PROP_COLLAPSED: orion_overlay_split_view_set_collapsed(self, g_value_get_boolean(value)); break;
        case OSV_PROP_SIDEBAR_POSITION: orion_overlay_split_view_set_sidebar_position(self, (GtkPackType)g_value_get_enum(value)); break;
        case OSV_PROP_MIN_SIDEBAR_WIDTH: self->min_sidebar_width = g_value_get_int(value); gtk_widget_queue_resize(GTK_WIDGET(self)); break;
        case OSV_PROP_MAX_SIDEBAR_WIDTH: self->max_sidebar_width = g_value_get_int(value); gtk_widget_queue_resize(GTK_WIDGET(self)); break;
        case OSV_PROP_SIDEBAR_WIDTH_FRACTION: self->sidebar_width_fraction = g_value_get_double(value); gtk_widget_queue_resize(GTK_WIDGET(self)); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_overlay_split_view_dispose(GObject* object)
{
    OrionOverlaySplitView* self = ORION_OVERLAY_SPLIT_VIEW(object);
    osv_stop_animation(self);
    g_clear_pointer(&self->sidebar, gtk_widget_unparent);
    g_clear_pointer(&self->content, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_overlay_split_view_parent_class)->dispose(object);
}

static void
orion_overlay_split_view_class_init(OrionOverlaySplitViewClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_overlay_split_view_get_property;
    object_class->set_property = orion_overlay_split_view_set_property;
    object_class->dispose = orion_overlay_split_view_dispose;
    widget_class->measure = orion_overlay_split_view_measure;
    widget_class->size_allocate = orion_overlay_split_view_size_allocate;
    widget_class->compute_expand = compute_expand_from_children;

    osv_props[OSV_PROP_SIDEBAR] = g_param_spec_object("sidebar", NULL, NULL, GTK_TYPE_WIDGET, rw);
    osv_props[OSV_PROP_CONTENT] = g_param_spec_object("content", NULL, NULL, GTK_TYPE_WIDGET, rw);
    osv_props[OSV_PROP_SHOW_SIDEBAR] = g_param_spec_boolean("show-sidebar", NULL, NULL, TRUE, rw);
    osv_props[OSV_PROP_COLLAPSED] = g_param_spec_boolean("collapsed", NULL, NULL, FALSE, rw);
    osv_props[OSV_PROP_SIDEBAR_POSITION] = g_param_spec_enum("sidebar-position", NULL, NULL,
        GTK_TYPE_PACK_TYPE, GTK_PACK_START, rw);
    osv_props[OSV_PROP_MIN_SIDEBAR_WIDTH] = g_param_spec_int("min-sidebar-width", NULL, NULL, 0, G_MAXINT, default_min_sidebar_width, rw);
    osv_props[OSV_PROP_MAX_SIDEBAR_WIDTH] = g_param_spec_int("max-sidebar-width", NULL, NULL, 0, G_MAXINT, default_max_sidebar_width, rw);
    osv_props[OSV_PROP_SIDEBAR_WIDTH_FRACTION] = g_param_spec_double("sidebar-width-fraction", NULL, NULL, 0, 1, default_sidebar_width_fraction, rw);
    g_object_class_install_properties(object_class, OSV_N_PROPS, osv_props);

    gtk_widget_class_add_binding(widget_class, GDK_KEY_Escape, (GdkModifierType)0, osv_on_escape, NULL);
    gtk_widget_class_set_css_name(widget_class, "overlay-split-view");
}

static void
orion_overlay_split_view_init(OrionOverlaySplitView* self)
{
    self->show_sidebar = TRUE;
    self->progress = 1.0;
    self->sidebar_position = GTK_PACK_START;
    self->min_sidebar_width = default_min_sidebar_width;
    self->max_sidebar_width = default_max_sidebar_width;
    self->sidebar_width_fraction = default_sidebar_width_fraction;

    // Capture phase, without claiming: the click still reaches the content.
    GtkGesture* click = gtk_gesture_click_new();
    gtk_event_controller_set_propagation_phase(GTK_EVENT_CONTROLLER(click), GTK_PHASE_CAPTURE);
    g_signal_connect(click, "pressed", G_CALLBACK(osv_on_click_pressed), self);
    gtk_widget_add_controller(GTK_WIDGET(self), GTK_EVENT_CONTROLLER(click));
}

GtkWidget*
orion_overlay_split_view_get_sidebar(OrionOverlaySplitView* self)
{
    g_return_val_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self), NULL);
    return self->sidebar;
}

void
orion_overlay_split_view_set_sidebar(OrionOverlaySplitView* self, GtkWidget* sidebar)
{
    g_return_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self));
    if (self->sidebar == sidebar) return;
    // Sidebar last, so it is drawn over the content when collapsed.
    replace_child(GTK_WIDGET(self), &self->sidebar, sidebar, NULL, "sidebar-pane");
    osv_update_sidebar_child_visible(self);
    g_object_notify_by_pspec(G_OBJECT(self), osv_props[OSV_PROP_SIDEBAR]);
}

GtkWidget*
orion_overlay_split_view_get_content(OrionOverlaySplitView* self)
{
    g_return_val_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self), NULL);
    return self->content;
}

void
orion_overlay_split_view_set_content(OrionOverlaySplitView* self, GtkWidget* content)
{
    g_return_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self));
    if (self->content == content) return;
    replace_child(GTK_WIDGET(self), &self->content, content, self->sidebar, "content-pane");
    g_object_notify_by_pspec(G_OBJECT(self), osv_props[OSV_PROP_CONTENT]);
}

gboolean
orion_overlay_split_view_get_show_sidebar(OrionOverlaySplitView* self)
{
    g_return_val_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self), FALSE);
    return self->show_sidebar;
}

void
orion_overlay_split_view_set_show_sidebar(OrionOverlaySplitView* self, gboolean show)
{
    g_return_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self));
    show = !!show;
    if (self->show_sidebar == show) return;
    self->show_sidebar = show;
    osv_animate_to_target(self);
    g_object_notify_by_pspec(G_OBJECT(self), osv_props[OSV_PROP_SHOW_SIDEBAR]);
}

gboolean
orion_overlay_split_view_get_collapsed(OrionOverlaySplitView* self)
{
    g_return_val_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self), FALSE);
    return self->collapsed;
}

void
orion_overlay_split_view_set_collapsed(OrionOverlaySplitView* self, gboolean collapsed)
{
    g_return_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self));
    collapsed = !!collapsed;
    if (self->collapsed == collapsed) return;
    self->collapsed = collapsed;
    if (collapsed) gtk_widget_add_css_class(GTK_WIDGET(self), "collapsed");
    else gtk_widget_remove_css_class(GTK_WIDGET(self), "collapsed");
    gtk_widget_queue_resize(GTK_WIDGET(self));
    g_object_notify_by_pspec(G_OBJECT(self), osv_props[OSV_PROP_COLLAPSED]);
}

GtkPackType
orion_overlay_split_view_get_sidebar_position(OrionOverlaySplitView* self)
{
    g_return_val_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self), GTK_PACK_START);
    return self->sidebar_position;
}

void
orion_overlay_split_view_set_sidebar_position(OrionOverlaySplitView* self, GtkPackType position)
{
    g_return_if_fail(ORION_IS_OVERLAY_SPLIT_VIEW(self));
    if (self->sidebar_position == position) return;
    self->sidebar_position = position;
    gtk_widget_queue_resize(GTK_WIDGET(self));
    g_object_notify_by_pspec(G_OBJECT(self), osv_props[OSV_PROP_SIDEBAR_POSITION]);
}
