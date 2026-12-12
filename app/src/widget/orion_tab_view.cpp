#include "widget/orion_tab_view.h"

namespace {
const GParamFlags rw = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY);
const GParamFlags ro = (GParamFlags)(G_PARAM_READABLE | G_PARAM_STATIC_STRINGS);
}

// ===========================================================================
// OrionTabPage
// ===========================================================================

struct _OrionTabPage
{
    GObject parent_instance;
    GtkWidget* child;
    OrionTabPage* parent_page;  // weak
    char* title;
    char* tooltip;
    GIcon* icon;
    gboolean loading;
    gboolean selected;
    gboolean pinned;
    GdkPaintable* thumbnail;
    GtkWidget* last_focus;      // weak, inside child
};

G_DEFINE_FINAL_TYPE(OrionTabPage, orion_tab_page, G_TYPE_OBJECT)

enum {
    P_PROP_0, P_PROP_CHILD, P_PROP_PARENT, P_PROP_SELECTED, P_PROP_PINNED, P_PROP_TITLE,
    P_PROP_TOOLTIP, P_PROP_ICON, P_PROP_LOADING, P_PROP_THUMBNAIL, P_N_PROPS
};
static GParamSpec* p_props[P_N_PROPS];

static void
page_set_last_focus(OrionTabPage* self, GtkWidget* focus)
{
    if (self->last_focus == focus) return;
    if (self->last_focus) g_object_remove_weak_pointer(G_OBJECT(self->last_focus), (gpointer*)&self->last_focus);
    self->last_focus = focus;
    if (focus) g_object_add_weak_pointer(G_OBJECT(focus), (gpointer*)&self->last_focus);
}

static void
orion_tab_page_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionTabPage* self = ORION_TAB_PAGE(object);
    switch (id) {
        case P_PROP_CHILD: g_value_set_object(value, self->child); break;
        case P_PROP_PARENT: g_value_set_object(value, self->parent_page); break;
        case P_PROP_SELECTED: g_value_set_boolean(value, self->selected); break;
        case P_PROP_PINNED: g_value_set_boolean(value, self->pinned); break;
        case P_PROP_TITLE: g_value_set_string(value, self->title); break;
        case P_PROP_TOOLTIP: g_value_set_string(value, self->tooltip); break;
        case P_PROP_ICON: g_value_set_object(value, self->icon); break;
        case P_PROP_LOADING: g_value_set_boolean(value, self->loading); break;
        case P_PROP_THUMBNAIL: g_value_set_object(value, self->thumbnail); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_tab_page_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionTabPage* self = ORION_TAB_PAGE(object);
    switch (id) {
        case P_PROP_CHILD: g_set_object(&self->child, GTK_WIDGET(g_value_get_object(value))); break;
        case P_PROP_PARENT:
            self->parent_page = ORION_TAB_PAGE(g_value_get_object(value));
            if (self->parent_page) g_object_add_weak_pointer(G_OBJECT(self->parent_page), (gpointer*)&self->parent_page);
            break;
        case P_PROP_TITLE: orion_tab_page_set_title(self, g_value_get_string(value)); break;
        case P_PROP_TOOLTIP: orion_tab_page_set_tooltip(self, g_value_get_string(value)); break;
        case P_PROP_ICON: orion_tab_page_set_icon(self, G_ICON(g_value_get_object(value))); break;
        case P_PROP_LOADING: orion_tab_page_set_loading(self, g_value_get_boolean(value)); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_tab_page_dispose(GObject* object)
{
    OrionTabPage* self = ORION_TAB_PAGE(object);
    if (self->parent_page) {
        g_object_remove_weak_pointer(G_OBJECT(self->parent_page), (gpointer*)&self->parent_page);
        self->parent_page = NULL;
    }
    page_set_last_focus(self, NULL);
    g_clear_object(&self->child);
    g_clear_object(&self->icon);
    g_clear_object(&self->thumbnail);
    G_OBJECT_CLASS(orion_tab_page_parent_class)->dispose(object);
}

static void
orion_tab_page_finalize(GObject* object)
{
    OrionTabPage* self = ORION_TAB_PAGE(object);
    g_free(self->title);
    g_free(self->tooltip);
    G_OBJECT_CLASS(orion_tab_page_parent_class)->finalize(object);
}

static void
orion_tab_page_class_init(OrionTabPageClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    object_class->get_property = orion_tab_page_get_property;
    object_class->set_property = orion_tab_page_set_property;
    object_class->dispose = orion_tab_page_dispose;
    object_class->finalize = orion_tab_page_finalize;

    const GParamFlags construct_only = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_CONSTRUCT_ONLY | G_PARAM_STATIC_STRINGS);
    p_props[P_PROP_CHILD] = g_param_spec_object("child", NULL, NULL, GTK_TYPE_WIDGET, construct_only);
    p_props[P_PROP_PARENT] = g_param_spec_object("parent", NULL, NULL, ORION_TYPE_TAB_PAGE, construct_only);
    p_props[P_PROP_SELECTED] = g_param_spec_boolean("selected", NULL, NULL, FALSE, ro);
    p_props[P_PROP_PINNED] = g_param_spec_boolean("pinned", NULL, NULL, FALSE, ro);
    p_props[P_PROP_TITLE] = g_param_spec_string("title", NULL, NULL, "", rw);
    p_props[P_PROP_TOOLTIP] = g_param_spec_string("tooltip", NULL, NULL, "", rw);
    p_props[P_PROP_ICON] = g_param_spec_object("icon", NULL, NULL, G_TYPE_ICON, rw);
    p_props[P_PROP_LOADING] = g_param_spec_boolean("loading", NULL, NULL, FALSE, rw);
    p_props[P_PROP_THUMBNAIL] = g_param_spec_object("thumbnail", NULL, NULL, GDK_TYPE_PAINTABLE, ro);
    g_object_class_install_properties(object_class, P_N_PROPS, p_props);
}

static void
orion_tab_page_init(OrionTabPage* self)
{
    self->title = g_strdup("");
    self->tooltip = g_strdup("");
}

GtkWidget* orion_tab_page_get_child(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), NULL); return self->child; }
OrionTabPage* orion_tab_page_get_parent(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), NULL); return self->parent_page; }
gboolean orion_tab_page_get_selected(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), FALSE); return self->selected; }
gboolean orion_tab_page_get_pinned(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), FALSE); return self->pinned; }
const char* orion_tab_page_get_title(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), NULL); return self->title; }
const char* orion_tab_page_get_tooltip(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), NULL); return self->tooltip; }
GIcon* orion_tab_page_get_icon(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), NULL); return self->icon; }
gboolean orion_tab_page_get_loading(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), FALSE); return self->loading; }
GdkPaintable* orion_tab_page_get_thumbnail(OrionTabPage* self) { g_return_val_if_fail(ORION_IS_TAB_PAGE(self), NULL); return self->thumbnail; }

void
orion_tab_page_set_title(OrionTabPage* self, const char* title)
{
    g_return_if_fail(ORION_IS_TAB_PAGE(self));
    if (!title) title = "";
    if (g_strcmp0(self->title, title) == 0) return;
    g_free(self->title);
    self->title = g_strdup(title);
    g_object_notify_by_pspec(G_OBJECT(self), p_props[P_PROP_TITLE]);
}

void
orion_tab_page_set_tooltip(OrionTabPage* self, const char* tooltip)
{
    g_return_if_fail(ORION_IS_TAB_PAGE(self));
    if (!tooltip) tooltip = "";
    if (g_strcmp0(self->tooltip, tooltip) == 0) return;
    g_free(self->tooltip);
    self->tooltip = g_strdup(tooltip);
    g_object_notify_by_pspec(G_OBJECT(self), p_props[P_PROP_TOOLTIP]);
}

void
orion_tab_page_set_icon(OrionTabPage* self, GIcon* icon)
{
    g_return_if_fail(ORION_IS_TAB_PAGE(self));
    if (g_set_object(&self->icon, icon)) g_object_notify_by_pspec(G_OBJECT(self), p_props[P_PROP_ICON]);
}

void
orion_tab_page_set_loading(OrionTabPage* self, gboolean loading)
{
    g_return_if_fail(ORION_IS_TAB_PAGE(self));
    loading = !!loading;
    if (self->loading == loading) return;
    self->loading = loading;
    g_object_notify_by_pspec(G_OBJECT(self), p_props[P_PROP_LOADING]);
}

static void
page_set_selected(OrionTabPage* self, gboolean selected)
{
    if (self->selected == selected) return;
    self->selected = selected;
    g_object_notify_by_pspec(G_OBJECT(self), p_props[P_PROP_SELECTED]);
}

static void
page_set_pinned(OrionTabPage* self, gboolean pinned)
{
    if (self->pinned == pinned) return;
    self->pinned = pinned;
    g_object_notify_by_pspec(G_OBJECT(self), p_props[P_PROP_PINNED]);
}

// A still image of the child as it looks now, for the overview.
static void
page_take_thumbnail(OrionTabPage* self)
{
    if (!self->child || !gtk_widget_get_mapped(self->child)) return;
    if (gtk_widget_get_width(self->child) <= 0 || gtk_widget_get_height(self->child) <= 0) return;
    GdkPaintable* live = gtk_widget_paintable_new(self->child);
    GdkPaintable* still = gdk_paintable_get_current_image(live);
    g_object_unref(live);
    g_clear_object(&self->thumbnail);
    self->thumbnail = still;
    g_object_notify_by_pspec(G_OBJECT(self), p_props[P_PROP_THUMBNAIL]);
}

void
orion_tab_page_update_thumbnail(OrionTabPage* self)
{
    g_return_if_fail(ORION_IS_TAB_PAGE(self));
    page_take_thumbnail(self);
}

// ===========================================================================
// OrionTabPages: the GtkSelectionModel returned by get_pages()
// ===========================================================================

#define ORION_TYPE_TAB_PAGES (orion_tab_pages_get_type())
G_DECLARE_FINAL_TYPE(OrionTabPages, orion_tab_pages, ORION, TAB_PAGES, GObject)

struct _OrionTabPages
{
    GObject parent_instance;
    OrionTabView* view;  // weak
};

static void orion_tab_pages_list_model_init(GListModelInterface* iface);
static void orion_tab_pages_selection_model_init(GtkSelectionModelInterface* iface);

G_DEFINE_FINAL_TYPE_WITH_CODE(OrionTabPages, orion_tab_pages, G_TYPE_OBJECT,
    G_IMPLEMENT_INTERFACE(G_TYPE_LIST_MODEL, orion_tab_pages_list_model_init)
    G_IMPLEMENT_INTERFACE(GTK_TYPE_SELECTION_MODEL, orion_tab_pages_selection_model_init))

// ===========================================================================
// OrionTabView
// ===========================================================================

struct _OrionTabView
{
    GtkWidget parent_instance;
    GPtrArray* pages;  // OrionTabPage*, owned, pinned first
    int n_pinned;
    OrionTabPage* selected;
    GMenuModel* menu_model;
    OrionTabPages* pages_model;  // weak
    gboolean transferring;
};

G_DEFINE_FINAL_TYPE(OrionTabView, orion_tab_view, GTK_TYPE_WIDGET)

enum {
    V_PROP_0, V_PROP_N_PAGES, V_PROP_N_PINNED_PAGES, V_PROP_SELECTED_PAGE, V_PROP_IS_TRANSFERRING_PAGE,
    V_PROP_MENU_MODEL, V_N_PROPS
};
static GParamSpec* v_props[V_N_PROPS];

enum { SIG_PAGE_ATTACHED, SIG_PAGE_DETACHED, SIG_PAGE_REORDERED, SIG_CLOSE_PAGE, SIG_SETUP_MENU, SIG_CREATE_WINDOW, N_SIGNALS };
static guint signals[N_SIGNALS];

static OrionTabPage*
page_at(OrionTabView* self, int i)
{
    return ORION_TAB_PAGE(g_ptr_array_index(self->pages, i));
}

static int
index_of(OrionTabView* self, OrionTabPage* page)
{
    guint idx;
    return g_ptr_array_find(self->pages, page, &idx) ? (int)idx : -1;
}

static void
pages_items_changed(OrionTabView* self, guint position, guint removed, guint added)
{
    if (self->pages_model) g_list_model_items_changed(G_LIST_MODEL(self->pages_model), position, removed, added);
}

static void
pages_selection_changed(OrionTabView* self, int a, int b)
{
    if (!self->pages_model) return;
    int lo = MIN(a, b), hi = MAX(a, b);
    if (a < 0) lo = hi;
    if (b < 0) hi = lo;
    if (lo < 0) return;
    gtk_selection_model_selection_changed(GTK_SELECTION_MODEL(self->pages_model), lo, hi - lo + 1);
}

static void
view_set_selected(OrionTabView* self, OrionTabPage* page)
{
    if (self->selected == page) return;
    OrionTabPage* old = self->selected;
    GtkWidget* focus = NULL;
    if (GtkRoot* root = gtk_widget_get_root(GTK_WIDGET(self))) focus = gtk_root_get_focus(root);
    gboolean focus_in_old = old && old->child && focus && (focus == old->child || gtk_widget_is_ancestor(focus, old->child));

    if (old) {
        page_take_thumbnail(old);
        page_set_last_focus(old, focus_in_old ? focus : NULL);
        if (old->child) gtk_widget_set_child_visible(old->child, FALSE);
        page_set_selected(old, FALSE);
    }
    self->selected = page;
    if (page) {
        if (page->child) gtk_widget_set_child_visible(page->child, TRUE);
        page_set_selected(page, TRUE);
        if (focus_in_old && page->child) {
            if (page->last_focus && gtk_widget_is_ancestor(page->last_focus, page->child)) gtk_widget_grab_focus(page->last_focus);
            else gtk_widget_child_focus(page->child, GTK_DIR_TAB_FORWARD);
        }
    }
    gtk_widget_queue_resize(GTK_WIDGET(self));
    pages_selection_changed(self, old ? index_of(self, old) : -1, page ? index_of(self, page) : -1);
    g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_SELECTED_PAGE]);
}

static void
attach_page(OrionTabView* self, OrionTabPage* page, int position)
{
    int n = (int)self->pages->len;
    position = CLAMP(position, 0, n);
    g_ptr_array_insert(self->pages, position, g_object_ref(page));
    if (page->pinned) self->n_pinned++;

    GtkWidget* sibling = NULL;
    for (int i = position + 1; i < (int)self->pages->len && !sibling; i++) {
        GtkWidget* c = page_at(self, i)->child;
        if (c && gtk_widget_get_parent(c) == GTK_WIDGET(self)) sibling = c;
    }
    gtk_widget_set_child_visible(page->child, FALSE);
    gtk_widget_insert_before(page->child, GTK_WIDGET(self), sibling);

    pages_items_changed(self, position, 0, 1);
    g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_N_PAGES]);
    if (page->pinned) g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_N_PINNED_PAGES]);

    g_signal_emit(self, signals[SIG_PAGE_ATTACHED], 0, page, position);

    if (!self->selected) view_set_selected(self, page);
}

// The page to select when `page` (selected) goes away, as libadwaita does:
// its parent if the next page is not a sibling, else the next page, else
// the previous one.
static OrionTabPage*
page_to_select_after_removing(OrionTabView* self, OrionTabPage* page)
{
    int pos = index_of(self, page);
    OrionTabPage* next = pos + 1 < (int)self->pages->len ? page_at(self, pos + 1) : NULL;
    OrionTabPage* prev = pos > 0 ? page_at(self, pos - 1) : NULL;
    if (page->parent_page && index_of(self, page->parent_page) >= 0 && page->parent_page != page &&
        (!next || next->parent_page != page->parent_page)) {
        return page->parent_page;
    }
    return next ? next : prev;
}

// Removes the page (keeping it alive for the caller via `out_ref`).
static void
detach_page(OrionTabView* self, OrionTabPage* page, gboolean select_other)
{
    int pos = index_of(self, page);
    g_return_if_fail(pos >= 0);

    if (self->selected == page) {
        OrionTabPage* other = select_other ? page_to_select_after_removing(self, page) : NULL;
        view_set_selected(self, other);
    }
    g_object_ref(page);
    g_ptr_array_remove_index(self->pages, pos);
    if (page->pinned) self->n_pinned--;
    if (page->child && gtk_widget_get_parent(page->child) == GTK_WIDGET(self)) {
        gtk_widget_unparent(page->child);
    }
    pages_items_changed(self, pos, 1, 0);
    g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_N_PAGES]);
    if (page->pinned) g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_N_PINNED_PAGES]);

    g_signal_emit(self, signals[SIG_PAGE_DETACHED], 0, page, pos);
    g_object_unref(page);
}

static gboolean
orion_tab_view_real_close_page(OrionTabView* self, OrionTabPage* page)
{
    orion_tab_view_close_page_finish(self, page, !page->pinned);
    return GDK_EVENT_STOP;
}

static void
orion_tab_view_measure(GtkWidget* widget, GtkOrientation o, int for_size,
                       int* min, int* nat, int* min_baseline, int* nat_baseline)
{
    OrionTabView* self = ORION_TAB_VIEW(widget);
    *min = *nat = 0;
    *min_baseline = *nat_baseline = -1;
    if (self->selected && self->selected->child && gtk_widget_get_visible(self->selected->child)) {
        gtk_widget_measure(self->selected->child, o, for_size, min, nat, NULL, NULL);
    }
}

static void
orion_tab_view_size_allocate(GtkWidget* widget, int width, int height, int baseline)
{
    OrionTabView* self = ORION_TAB_VIEW(widget);
    if (self->selected && self->selected->child && gtk_widget_get_visible(self->selected->child)) {
        GtkAllocation a = { 0, 0, width, height };
        gtk_widget_size_allocate(self->selected->child, &a, baseline);
    }
}

static void
orion_tab_view_snapshot(GtkWidget* widget, GtkSnapshot* snapshot)
{
    OrionTabView* self = ORION_TAB_VIEW(widget);
    if (self->selected && self->selected->child) gtk_widget_snapshot_child(widget, self->selected->child, snapshot);
}

static void
orion_tab_view_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionTabView* self = ORION_TAB_VIEW(object);
    switch (id) {
        case V_PROP_N_PAGES: g_value_set_int(value, (int)self->pages->len); break;
        case V_PROP_N_PINNED_PAGES: g_value_set_int(value, self->n_pinned); break;
        case V_PROP_SELECTED_PAGE: g_value_set_object(value, self->selected); break;
        case V_PROP_IS_TRANSFERRING_PAGE: g_value_set_boolean(value, self->transferring); break;
        case V_PROP_MENU_MODEL: g_value_set_object(value, self->menu_model); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_tab_view_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionTabView* self = ORION_TAB_VIEW(object);
    switch (id) {
        case V_PROP_SELECTED_PAGE: orion_tab_view_set_selected_page(self, ORION_TAB_PAGE(g_value_get_object(value))); break;
        case V_PROP_MENU_MODEL: orion_tab_view_set_menu_model(self, G_MENU_MODEL(g_value_get_object(value))); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_tab_view_dispose(GObject* object)
{
    OrionTabView* self = ORION_TAB_VIEW(object);
    if (self->pages_model) {
        self->pages_model->view = NULL;
        self->pages_model = NULL;
    }
    self->selected = NULL;
    if (self->pages) {
        for (guint i = 0; i < self->pages->len; i++) {
            OrionTabPage* page = page_at(self, i);
            if (page->child && gtk_widget_get_parent(page->child) == GTK_WIDGET(self)) gtk_widget_unparent(page->child);
        }
        g_clear_pointer(&self->pages, g_ptr_array_unref);
    }
    g_clear_object(&self->menu_model);
    G_OBJECT_CLASS(orion_tab_view_parent_class)->dispose(object);
}

static void
orion_tab_view_compute_expand(GtkWidget*, gboolean* hexpand, gboolean* vexpand)
{
    *hexpand = TRUE;
    *vexpand = TRUE;
}

static void
orion_tab_view_class_init(OrionTabViewClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_tab_view_get_property;
    object_class->set_property = orion_tab_view_set_property;
    object_class->dispose = orion_tab_view_dispose;
    widget_class->measure = orion_tab_view_measure;
    widget_class->size_allocate = orion_tab_view_size_allocate;
    widget_class->snapshot = orion_tab_view_snapshot;
    widget_class->compute_expand = orion_tab_view_compute_expand;

    v_props[V_PROP_N_PAGES] = g_param_spec_int("n-pages", NULL, NULL, 0, G_MAXINT, 0, ro);
    v_props[V_PROP_N_PINNED_PAGES] = g_param_spec_int("n-pinned-pages", NULL, NULL, 0, G_MAXINT, 0, ro);
    v_props[V_PROP_SELECTED_PAGE] = g_param_spec_object("selected-page", NULL, NULL, ORION_TYPE_TAB_PAGE, rw);
    v_props[V_PROP_IS_TRANSFERRING_PAGE] = g_param_spec_boolean("is-transferring-page", NULL, NULL, FALSE, ro);
    v_props[V_PROP_MENU_MODEL] = g_param_spec_object("menu-model", NULL, NULL, G_TYPE_MENU_MODEL, rw);
    g_object_class_install_properties(object_class, V_N_PROPS, v_props);

    signals[SIG_PAGE_ATTACHED] = g_signal_new("page-attached", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        0, NULL, NULL, NULL, G_TYPE_NONE, 2, ORION_TYPE_TAB_PAGE, G_TYPE_INT);
    signals[SIG_PAGE_DETACHED] = g_signal_new("page-detached", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        0, NULL, NULL, NULL, G_TYPE_NONE, 2, ORION_TYPE_TAB_PAGE, G_TYPE_INT);
    signals[SIG_PAGE_REORDERED] = g_signal_new("page-reordered", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        0, NULL, NULL, NULL, G_TYPE_NONE, 2, ORION_TYPE_TAB_PAGE, G_TYPE_INT);
    signals[SIG_CLOSE_PAGE] = g_signal_new_class_handler("close-page", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        G_CALLBACK(orion_tab_view_real_close_page), g_signal_accumulator_true_handled, NULL, NULL,
        G_TYPE_BOOLEAN, 1, ORION_TYPE_TAB_PAGE);
    signals[SIG_SETUP_MENU] = g_signal_new("setup-menu", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        0, NULL, NULL, NULL, G_TYPE_NONE, 1, ORION_TYPE_TAB_PAGE);
    signals[SIG_CREATE_WINDOW] = g_signal_new("create-window", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        0, g_signal_accumulator_first_wins, NULL, NULL, ORION_TYPE_TAB_VIEW, 0);

    gtk_widget_class_set_css_name(widget_class, "tabview");
}

static void
orion_tab_view_init(OrionTabView* self)
{
    self->pages = g_ptr_array_new_with_free_func(g_object_unref);
    gtk_widget_set_overflow(GTK_WIDGET(self), GTK_OVERFLOW_HIDDEN);
}

OrionTabView*
orion_tab_view_new(void)
{
    return ORION_TAB_VIEW(g_object_new(ORION_TYPE_TAB_VIEW, NULL));
}

static OrionTabPage*
create_and_attach(OrionTabView* self, GtkWidget* child, OrionTabPage* parent, int position, gboolean pinned)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), NULL);
    g_return_val_if_fail(GTK_IS_WIDGET(child) && gtk_widget_get_parent(child) == NULL, NULL);
    OrionTabPage* page = ORION_TAB_PAGE(g_object_new(ORION_TYPE_TAB_PAGE, "child", child, "parent", parent, NULL));
    page->pinned = pinned;
    if (pinned) position = CLAMP(position, 0, self->n_pinned);
    else position = CLAMP(position, self->n_pinned, (int)self->pages->len);
    attach_page(self, page, position);
    g_object_unref(page);  // the view holds it
    return page;
}

OrionTabPage*
orion_tab_view_insert(OrionTabView* self, GtkWidget* child, int position)
{
    return create_and_attach(self, child, NULL, position, FALSE);
}

OrionTabPage*
orion_tab_view_insert_pinned(OrionTabView* self, GtkWidget* child, int position)
{
    return create_and_attach(self, child, NULL, position, TRUE);
}

OrionTabPage*
orion_tab_view_append(OrionTabView* self, GtkWidget* child)
{
    return create_and_attach(self, child, NULL, G_MAXINT, FALSE);
}

OrionTabPage*
orion_tab_view_add_page(OrionTabView* self, GtkWidget* child, OrionTabPage* parent)
{
    int position = G_MAXINT;
    if (parent) {
        // After the parent and its existing children, as libadwaita does.
        int p = index_of(self, parent);
        if (p >= 0) {
            position = p + 1;
            while (position < (int)self->pages->len && page_at(self, position)->parent_page == parent) position++;
        }
    }
    return create_and_attach(self, child, parent, position, FALSE);
}

void
orion_tab_view_close_page(OrionTabView* self, OrionTabPage* page)
{
    g_return_if_fail(ORION_IS_TAB_VIEW(self));
    g_return_if_fail(ORION_IS_TAB_PAGE(page) && index_of(self, page) >= 0);
    gboolean handled = FALSE;
    g_object_ref(page);
    g_signal_emit(self, signals[SIG_CLOSE_PAGE], 0, page, &handled);
    g_object_unref(page);
}

void
orion_tab_view_close_page_finish(OrionTabView* self, OrionTabPage* page, gboolean confirm)
{
    g_return_if_fail(ORION_IS_TAB_VIEW(self));
    g_return_if_fail(ORION_IS_TAB_PAGE(page));
    if (!confirm || index_of(self, page) < 0) return;
    detach_page(self, page, TRUE);
}

int orion_tab_view_get_n_pages(OrionTabView* self) { g_return_val_if_fail(ORION_IS_TAB_VIEW(self), 0); return (int)self->pages->len; }
int orion_tab_view_get_n_pinned_pages(OrionTabView* self) { g_return_val_if_fail(ORION_IS_TAB_VIEW(self), 0); return self->n_pinned; }
gboolean orion_tab_view_get_is_transferring_page(OrionTabView* self) { g_return_val_if_fail(ORION_IS_TAB_VIEW(self), FALSE); return self->transferring; }

OrionTabPage*
orion_tab_view_get_nth_page(OrionTabView* self, int position)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), NULL);
    g_return_val_if_fail(position >= 0 && position < (int)self->pages->len, NULL);
    return page_at(self, position);
}

OrionTabPage*
orion_tab_view_get_page(OrionTabView* self, GtkWidget* child)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), NULL);
    for (guint i = 0; i < self->pages->len; i++) {
        if (page_at(self, i)->child == child) return page_at(self, i);
    }
    return NULL;
}

int
orion_tab_view_get_page_position(OrionTabView* self, OrionTabPage* page)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), -1);
    g_return_val_if_fail(ORION_IS_TAB_PAGE(page), -1);
    return index_of(self, page);
}

OrionTabPage*
orion_tab_view_get_selected_page(OrionTabView* self)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), NULL);
    return self->selected;
}

void
orion_tab_view_set_selected_page(OrionTabView* self, OrionTabPage* page)
{
    g_return_if_fail(ORION_IS_TAB_VIEW(self));
    g_return_if_fail(!page || index_of(self, page) >= 0);
    view_set_selected(self, page);
}

gboolean
orion_tab_view_select_next_page(OrionTabView* self)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), FALSE);
    if (!self->selected) return FALSE;
    int pos = index_of(self, self->selected);
    if (pos + 1 >= (int)self->pages->len) return FALSE;
    view_set_selected(self, page_at(self, pos + 1));
    return TRUE;
}

gboolean
orion_tab_view_select_previous_page(OrionTabView* self)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), FALSE);
    if (!self->selected) return FALSE;
    int pos = index_of(self, self->selected);
    if (pos <= 0) return FALSE;
    view_set_selected(self, page_at(self, pos - 1));
    return TRUE;
}

// Moves a page to `position` without other changes; emits the model change.
static void
move_page(OrionTabView* self, OrionTabPage* page, int position)
{
    int old = index_of(self, page);
    if (old == position) return;
    g_object_ref(page);
    g_ptr_array_remove_index(self->pages, old);
    g_ptr_array_insert(self->pages, position, page);  // takes our ref
    int lo = MIN(old, position), hi = MAX(old, position);
    pages_items_changed(self, lo, hi - lo + 1, hi - lo + 1);
}

void
orion_tab_view_set_page_pinned(OrionTabView* self, OrionTabPage* page, gboolean pinned)
{
    g_return_if_fail(ORION_IS_TAB_VIEW(self));
    g_return_if_fail(ORION_IS_TAB_PAGE(page) && index_of(self, page) >= 0);
    pinned = !!pinned;
    if (page->pinned == pinned) return;
    // Pinning moves the page to the end of the pinned pages; unpinning to
    // the start of the unpinned ones.
    int target = pinned ? self->n_pinned : self->n_pinned - 1;
    move_page(self, page, target);
    self->n_pinned += pinned ? 1 : -1;
    page_set_pinned(page, pinned);
    g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_N_PINNED_PAGES]);
}

gboolean
orion_tab_view_reorder_page(OrionTabView* self, OrionTabPage* page, int position)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), FALSE);
    g_return_val_if_fail(ORION_IS_TAB_PAGE(page) && index_of(self, page) >= 0, FALSE);
    if (page->pinned) position = CLAMP(position, 0, self->n_pinned - 1);
    else position = CLAMP(position, self->n_pinned, (int)self->pages->len - 1);
    if (index_of(self, page) == position) return FALSE;
    move_page(self, page, position);
    g_signal_emit(self, signals[SIG_PAGE_REORDERED], 0, page, position);
    return TRUE;
}

void
orion_tab_view_transfer_page(OrionTabView* self, OrionTabPage* page, OrionTabView* other_view, int position)
{
    g_return_if_fail(ORION_IS_TAB_VIEW(self));
    g_return_if_fail(ORION_IS_TAB_VIEW(other_view));
    g_return_if_fail(ORION_IS_TAB_PAGE(page) && index_of(self, page) >= 0);

    g_object_ref(page);
    g_object_ref(page->child);
    self->transferring = TRUE;
    other_view->transferring = TRUE;
    g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_IS_TRANSFERRING_PAGE]);
    if (other_view != self) g_object_notify_by_pspec(G_OBJECT(other_view), v_props[V_PROP_IS_TRANSFERRING_PAGE]);

    detach_page(self, page, TRUE);
    page_set_selected(page, FALSE);
    if (page->pinned) position = CLAMP(position, 0, other_view->n_pinned);
    else position = CLAMP(position, other_view->n_pinned, (int)other_view->pages->len);
    attach_page(other_view, page, position);
    // As in libadwaita, the transferred page becomes the selected one.
    view_set_selected(other_view, page);

    self->transferring = FALSE;
    other_view->transferring = FALSE;
    g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_IS_TRANSFERRING_PAGE]);
    if (other_view != self) g_object_notify_by_pspec(G_OBJECT(other_view), v_props[V_PROP_IS_TRANSFERRING_PAGE]);
    g_object_unref(page->child);
    g_object_unref(page);
}

GMenuModel*
orion_tab_view_get_menu_model(OrionTabView* self)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), NULL);
    return self->menu_model;
}

void
orion_tab_view_set_menu_model(OrionTabView* self, GMenuModel* menu_model)
{
    g_return_if_fail(ORION_IS_TAB_VIEW(self));
    if (g_set_object(&self->menu_model, menu_model)) g_object_notify_by_pspec(G_OBJECT(self), v_props[V_PROP_MENU_MODEL]);
}

void
orion_tab_view_setup_menu(OrionTabView* self, OrionTabPage* page)
{
    g_return_if_fail(ORION_IS_TAB_VIEW(self));
    g_signal_emit(self, signals[SIG_SETUP_MENU], 0, page);
}

GtkSelectionModel*
orion_tab_view_get_pages(OrionTabView* self)
{
    g_return_val_if_fail(ORION_IS_TAB_VIEW(self), NULL);
    if (self->pages_model) return GTK_SELECTION_MODEL(g_object_ref(self->pages_model));
    OrionTabPages* model = ORION_TAB_PAGES(g_object_new(ORION_TYPE_TAB_PAGES, NULL));
    model->view = self;
    self->pages_model = model;  // cleared by either side's dispose
    return GTK_SELECTION_MODEL(model);
}

// ===========================================================================
// OrionTabPages implementation
// ===========================================================================

static GType
pages_get_item_type(GListModel*)
{
    return ORION_TYPE_TAB_PAGE;
}

static guint
pages_get_n_items(GListModel* model)
{
    OrionTabPages* self = ORION_TAB_PAGES(model);
    return self->view ? self->view->pages->len : 0;
}

static gpointer
pages_get_item(GListModel* model, guint position)
{
    OrionTabPages* self = ORION_TAB_PAGES(model);
    if (!self->view || position >= self->view->pages->len) return NULL;
    return g_object_ref(page_at(self->view, (int)position));
}

static void
orion_tab_pages_list_model_init(GListModelInterface* iface)
{
    iface->get_item_type = pages_get_item_type;
    iface->get_n_items = pages_get_n_items;
    iface->get_item = pages_get_item;
}

static gboolean
pages_is_selected(GtkSelectionModel* model, guint position)
{
    OrionTabPages* self = ORION_TAB_PAGES(model);
    return self->view && position < self->view->pages->len && page_at(self->view, (int)position) == self->view->selected;
}

static gboolean
pages_select_item(GtkSelectionModel* model, guint position, gboolean)
{
    OrionTabPages* self = ORION_TAB_PAGES(model);
    if (!self->view || position >= self->view->pages->len) return FALSE;
    view_set_selected(self->view, page_at(self->view, (int)position));
    return TRUE;
}

static void
orion_tab_pages_selection_model_init(GtkSelectionModelInterface* iface)
{
    iface->is_selected = pages_is_selected;
    iface->select_item = pages_select_item;
}

static void
orion_tab_pages_dispose(GObject* object)
{
    OrionTabPages* self = ORION_TAB_PAGES(object);
    if (self->view) {
        self->view->pages_model = NULL;
        self->view = NULL;
    }
    G_OBJECT_CLASS(orion_tab_pages_parent_class)->dispose(object);
}

static void
orion_tab_pages_class_init(OrionTabPagesClass* klass)
{
    G_OBJECT_CLASS(klass)->dispose = orion_tab_pages_dispose;
}

static void
orion_tab_pages_init(OrionTabPages*)
{
}
