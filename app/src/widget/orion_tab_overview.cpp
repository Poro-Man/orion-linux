#include "widget/orion_tab_overview.h"

#include <glib/gi18n.h>

struct _OrionTabOverview
{
    GtkWidget parent_instance;
    GtkWidget* child;
    GtkWidget* overview;   // covers the child when open
    GtkWidget* grid;       // GtkGridView of the pages
    GtkWidget* new_tab_button;
    OrionTabView* view;
    gboolean open;
};

G_DEFINE_FINAL_TYPE(OrionTabOverview, orion_tab_overview, GTK_TYPE_WIDGET)

enum { PROP_0, PROP_CHILD, PROP_VIEW, PROP_ENABLE_NEW_TAB, PROP_OPEN, N_PROPS };
static GParamSpec* props[N_PROPS];

enum { SIG_CREATE_TAB, N_SIGNALS };
static guint signals[N_SIGNALS];

// ---- cards ---------------------------------------------------------------

struct Card
{
    GtkWidget* picture;
    GtkWidget* icon;
    GtkWidget* title;
    GtkWidget* close;
    GPtrArray* bindings;
};

static void
card_free(gpointer data)
{
    Card* card = (Card*)data;
    g_ptr_array_unref(card->bindings);
    g_free(card);
}

static void
on_card_close_clicked(GtkButton* button, gpointer user_data)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(user_data);
    OrionTabPage* page = ORION_TAB_PAGE(g_object_get_data(G_OBJECT(button), "orion-tab-page"));
    if (self->view && page && orion_tab_view_get_page_position(self->view, page) >= 0) {
        orion_tab_view_close_page(self->view, page);
    }
}

static void
setup_card(GtkSignalListItemFactory*, GtkListItem* item, gpointer user_data)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(user_data);
    Card* card = g_new0(Card, 1);
    card->bindings = g_ptr_array_new_with_free_func((GDestroyNotify)g_binding_unbind);

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(box, "tab-overview-card");
    gtk_widget_set_margin_start(box, 6);
    gtk_widget_set_margin_end(box, 6);
    gtk_widget_set_margin_top(box, 6);
    gtk_widget_set_margin_bottom(box, 6);

    GtkWidget* overlay = gtk_overlay_new();
    GtkWidget* frame = gtk_frame_new(NULL);
    gtk_widget_add_css_class(frame, "card");
    gtk_widget_set_overflow(frame, GTK_OVERFLOW_HIDDEN);
    card->picture = gtk_picture_new();
    gtk_picture_set_content_fit(GTK_PICTURE(card->picture), GTK_CONTENT_FIT_COVER);
    gtk_widget_set_size_request(card->picture, 240, 150);
    gtk_frame_set_child(GTK_FRAME(frame), card->picture);
    gtk_overlay_set_child(GTK_OVERLAY(overlay), frame);

    card->close = gtk_button_new_from_icon_name("window-close-symbolic");
    gtk_widget_add_css_class(card->close, "circular");
    gtk_widget_add_css_class(card->close, "osd");
    gtk_widget_set_halign(card->close, GTK_ALIGN_END);
    gtk_widget_set_valign(card->close, GTK_ALIGN_START);
    gtk_widget_set_margin_top(card->close, 6);
    gtk_widget_set_margin_end(card->close, 6);
    gtk_widget_set_tooltip_text(card->close, _("Close Tab"));
    g_signal_connect(card->close, "clicked", G_CALLBACK(on_card_close_clicked), self);
    gtk_overlay_add_overlay(GTK_OVERLAY(overlay), card->close);
    gtk_box_append(GTK_BOX(box), overlay);

    GtkWidget* row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(row, GTK_ALIGN_CENTER);
    card->icon = gtk_image_new();
    card->title = gtk_label_new(NULL);
    gtk_label_set_ellipsize(GTK_LABEL(card->title), PANGO_ELLIPSIZE_END);
    gtk_label_set_max_width_chars(GTK_LABEL(card->title), 24);
    gtk_box_append(GTK_BOX(row), card->icon);
    gtk_box_append(GTK_BOX(row), card->title);
    gtk_box_append(GTK_BOX(box), row);

    gtk_list_item_set_child(item, box);
    g_object_set_data_full(G_OBJECT(item), "orion-card", card, card_free);
}

static void
bind_card(GtkSignalListItemFactory*, GtkListItem* item, gpointer)
{
    Card* card = (Card*)g_object_get_data(G_OBJECT(item), "orion-card");
    OrionTabPage* page = ORION_TAB_PAGE(gtk_list_item_get_item(item));
    if (!card || !page) return;
    g_ptr_array_add(card->bindings, g_object_ref(g_object_bind_property(page, "thumbnail", card->picture, "paintable", G_BINDING_SYNC_CREATE)));
    g_ptr_array_add(card->bindings, g_object_ref(g_object_bind_property(page, "icon", card->icon, "gicon", G_BINDING_SYNC_CREATE)));
    g_ptr_array_add(card->bindings, g_object_ref(g_object_bind_property(page, "title", card->title, "label", G_BINDING_SYNC_CREATE)));
    g_ptr_array_add(card->bindings, g_object_ref(g_object_bind_property(page, "tooltip", card->title, "tooltip-text", G_BINDING_SYNC_CREATE)));
    g_object_set_data(G_OBJECT(card->close), "orion-tab-page", page);
    gtk_accessible_update_property(GTK_ACCESSIBLE(gtk_list_item_get_child(item)),
        GTK_ACCESSIBLE_PROPERTY_LABEL, orion_tab_page_get_title(page), -1);
}

static void
unbind_card(GtkSignalListItemFactory*, GtkListItem* item, gpointer)
{
    Card* card = (Card*)g_object_get_data(G_OBJECT(item), "orion-card");
    if (!card) return;
    g_ptr_array_set_size(card->bindings, 0);
    g_object_set_data(G_OBJECT(card->close), "orion-tab-page", NULL);
}

static void
on_grid_activate(GtkGridView*, guint position, gpointer user_data)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(user_data);
    if (self->view && (int)position < orion_tab_view_get_n_pages(self->view)) {
        orion_tab_view_set_selected_page(self->view, orion_tab_view_get_nth_page(self->view, (int)position));
    }
    orion_tab_overview_set_open(self, FALSE);
}

static void
on_new_tab_clicked(GtkButton*, gpointer user_data)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(user_data);
    OrionTabPage* page = NULL;
    g_signal_emit(self, signals[SIG_CREATE_TAB], 0, &page);
    if (page && self->view && orion_tab_view_get_page_position(self->view, page) >= 0) {
        orion_tab_view_set_selected_page(self->view, page);
    }
    orion_tab_overview_set_open(self, FALSE);
}

// ---- widget --------------------------------------------------------------

static void
action_open(GtkWidget* widget, const char*, GVariant*)
{
    orion_tab_overview_set_open(ORION_TAB_OVERVIEW(widget), TRUE);
}

static void
action_close(GtkWidget* widget, const char*, GVariant*)
{
    orion_tab_overview_set_open(ORION_TAB_OVERVIEW(widget), FALSE);
}

static gboolean
on_escape(GtkWidget* widget, GVariant*, gpointer)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(widget);
    if (!self->open) return FALSE;
    orion_tab_overview_set_open(self, FALSE);
    return TRUE;
}

static void
orion_tab_overview_get_property(GObject* object, guint id, GValue* value, GParamSpec* pspec)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(object);
    switch (id) {
        case PROP_CHILD: g_value_set_object(value, self->child); break;
        case PROP_VIEW: g_value_set_object(value, self->view); break;
        case PROP_ENABLE_NEW_TAB: g_value_set_boolean(value, gtk_widget_get_visible(self->new_tab_button)); break;
        case PROP_OPEN: g_value_set_boolean(value, self->open); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_tab_overview_set_property(GObject* object, guint id, const GValue* value, GParamSpec* pspec)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(object);
    switch (id) {
        case PROP_CHILD: orion_tab_overview_set_child(self, GTK_WIDGET(g_value_get_object(value))); break;
        case PROP_VIEW: orion_tab_overview_set_view(self, ORION_TAB_VIEW(g_value_get_object(value))); break;
        case PROP_ENABLE_NEW_TAB: gtk_widget_set_visible(self->new_tab_button, g_value_get_boolean(value)); break;
        case PROP_OPEN: orion_tab_overview_set_open(self, g_value_get_boolean(value)); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, id, pspec);
    }
}

static void
orion_tab_overview_dispose(GObject* object)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(object);
    g_clear_object(&self->view);
    g_clear_pointer(&self->child, gtk_widget_unparent);
    g_clear_pointer(&self->overview, gtk_widget_unparent);
    G_OBJECT_CLASS(orion_tab_overview_parent_class)->dispose(object);
}

static void
orion_tab_overview_compute_expand(GtkWidget* widget, gboolean* hexpand, gboolean* vexpand)
{
    OrionTabOverview* self = ORION_TAB_OVERVIEW(widget);
    *hexpand = self->child && gtk_widget_compute_expand(self->child, GTK_ORIENTATION_HORIZONTAL);
    *vexpand = self->child && gtk_widget_compute_expand(self->child, GTK_ORIENTATION_VERTICAL);
}

static void
orion_tab_overview_class_init(OrionTabOverviewClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    object_class->get_property = orion_tab_overview_get_property;
    object_class->set_property = orion_tab_overview_set_property;
    object_class->dispose = orion_tab_overview_dispose;
    widget_class->compute_expand = orion_tab_overview_compute_expand;

    const GParamFlags rw = (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS);
    props[PROP_CHILD] = g_param_spec_object("child", NULL, NULL, GTK_TYPE_WIDGET, rw);
    props[PROP_VIEW] = g_param_spec_object("view", NULL, NULL, ORION_TYPE_TAB_VIEW, rw);
    props[PROP_ENABLE_NEW_TAB] = g_param_spec_boolean("enable-new-tab", NULL, NULL, FALSE, rw);
    props[PROP_OPEN] = g_param_spec_boolean("open", NULL, NULL, FALSE, (GParamFlags)(rw | G_PARAM_EXPLICIT_NOTIFY));
    g_object_class_install_properties(object_class, N_PROPS, props);

    signals[SIG_CREATE_TAB] = g_signal_new("create-tab", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        0, g_signal_accumulator_first_wins, NULL, NULL, ORION_TYPE_TAB_PAGE, 0);

    gtk_widget_class_install_action(widget_class, "overview.open", NULL, action_open);
    gtk_widget_class_install_action(widget_class, "overview.close", NULL, action_close);
    gtk_widget_class_add_binding(widget_class, GDK_KEY_Escape, (GdkModifierType)0, on_escape, NULL);

    gtk_widget_class_set_layout_manager_type(widget_class, GTK_TYPE_BIN_LAYOUT);
    gtk_widget_class_set_css_name(widget_class, "taboverview");
}

static void
orion_tab_overview_init(OrionTabOverview* self)
{
    self->overview = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_widget_add_css_class(self->overview, "tab-overview");
    gtk_widget_add_css_class(self->overview, "view");
    gtk_widget_set_visible(self->overview, FALSE);

    GtkListItemFactory* factory = gtk_signal_list_item_factory_new();
    g_signal_connect(factory, "setup", G_CALLBACK(setup_card), self);
    g_signal_connect(factory, "bind", G_CALLBACK(bind_card), self);
    g_signal_connect(factory, "unbind", G_CALLBACK(unbind_card), self);
    self->grid = gtk_grid_view_new(NULL, factory);
    gtk_grid_view_set_single_click_activate(GTK_GRID_VIEW(self->grid), TRUE);
    gtk_grid_view_set_max_columns(GTK_GRID_VIEW(self->grid), 6);
    gtk_widget_add_css_class(self->grid, "tab-overview-grid");
    gtk_accessible_update_property(GTK_ACCESSIBLE(self->grid), GTK_ACCESSIBLE_PROPERTY_LABEL, _("Open Tabs"), -1);
    g_signal_connect(self->grid, "activate", G_CALLBACK(on_grid_activate), self);

    GtkWidget* scrolled = gtk_scrolled_window_new();
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_widget_set_vexpand(scrolled, TRUE);
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), self->grid);
    gtk_box_append(GTK_BOX(self->overview), scrolled);

    GtkWidget* bar = gtk_center_box_new();
    gtk_widget_add_css_class(bar, "toolbar");
    self->new_tab_button = gtk_button_new_with_mnemonic(_("_New Tab"));
    gtk_widget_add_css_class(self->new_tab_button, "pill");
    gtk_widget_add_css_class(self->new_tab_button, "suggested-action");
    gtk_widget_set_margin_top(self->new_tab_button, 6);
    gtk_widget_set_margin_bottom(self->new_tab_button, 12);
    gtk_widget_set_visible(self->new_tab_button, FALSE);
    g_signal_connect(self->new_tab_button, "clicked", G_CALLBACK(on_new_tab_clicked), self);
    gtk_center_box_set_center_widget(GTK_CENTER_BOX(bar), self->new_tab_button);
    gtk_box_append(GTK_BOX(self->overview), bar);

    gtk_widget_set_parent(self->overview, GTK_WIDGET(self));
    gtk_widget_action_set_enabled(GTK_WIDGET(self), "overview.close", FALSE);
}

GtkWidget*
orion_tab_overview_get_child(OrionTabOverview* self)
{
    g_return_val_if_fail(ORION_IS_TAB_OVERVIEW(self), NULL);
    return self->child;
}

void
orion_tab_overview_set_child(OrionTabOverview* self, GtkWidget* child)
{
    g_return_if_fail(ORION_IS_TAB_OVERVIEW(self));
    if (self->child == child) return;
    if (self->child) gtk_widget_unparent(self->child);
    self->child = child;
    if (child) {
        gtk_widget_insert_before(child, GTK_WIDGET(self), self->overview);  // under the overview
        gtk_widget_set_child_visible(child, !self->open);
    }
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_CHILD]);
}

OrionTabView*
orion_tab_overview_get_view(OrionTabOverview* self)
{
    g_return_val_if_fail(ORION_IS_TAB_OVERVIEW(self), NULL);
    return self->view;
}

void
orion_tab_overview_set_view(OrionTabOverview* self, OrionTabView* view)
{
    g_return_if_fail(ORION_IS_TAB_OVERVIEW(self));
    if (self->view == view) return;
    g_set_object(&self->view, view);
    GtkSelectionModel* pages = view ? orion_tab_view_get_pages(view) : NULL;
    gtk_grid_view_set_model(GTK_GRID_VIEW(self->grid), pages);
    if (pages) g_object_unref(pages);
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_VIEW]);
}

gboolean
orion_tab_overview_get_open(OrionTabOverview* self)
{
    g_return_val_if_fail(ORION_IS_TAB_OVERVIEW(self), FALSE);
    return self->open;
}

void
orion_tab_overview_set_open(OrionTabOverview* self, gboolean open)
{
    g_return_if_fail(ORION_IS_TAB_OVERVIEW(self));
    open = !!open;
    if (self->open == open) return;

    OrionTabPage* selected = self->view ? orion_tab_view_get_selected_page(self->view) : NULL;
    if (open && selected) orion_tab_page_update_thumbnail(selected);  // before the child is hidden

    self->open = open;
    if (self->child) gtk_widget_set_child_visible(self->child, !open);
    gtk_widget_set_visible(self->overview, open);
    gtk_widget_action_set_enabled(GTK_WIDGET(self), "overview.open", !open);
    gtk_widget_action_set_enabled(GTK_WIDGET(self), "overview.close", open);

    if (open) {
        if (selected) {
            int pos = orion_tab_view_get_page_position(self->view, selected);
            if (pos >= 0) gtk_grid_view_scroll_to(GTK_GRID_VIEW(self->grid), (guint)pos, GTK_LIST_SCROLL_FOCUS, NULL);
        }
        gtk_widget_grab_focus(self->grid);
    } else if (selected && orion_tab_page_get_child(selected)) {
        gtk_widget_child_focus(orion_tab_page_get_child(selected), GTK_DIR_TAB_FORWARD);
    }
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_OPEN]);
}
