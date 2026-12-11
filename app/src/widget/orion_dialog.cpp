#include "widget/orion_dialog.h"

typedef struct
{
    gboolean can_close;
    gboolean follows_content_size;
    gboolean forcing_close;
    gboolean closed_emitted;
    int content_width;
    int content_height;
} OrionDialogPrivate;

G_DEFINE_TYPE_WITH_PRIVATE(OrionDialog, orion_dialog, GTK_TYPE_WINDOW)

enum {
    PROP_0,
    PROP_CAN_CLOSE,
    PROP_CONTENT_WIDTH,
    PROP_CONTENT_HEIGHT,
    PROP_FOLLOWS_CONTENT_SIZE,
    N_PROPS,
};

enum {
    SIGNAL_CLOSED,
    SIGNAL_CLOSE_ATTEMPT,
    N_SIGNALS,
};

static GParamSpec* props[N_PROPS];
static guint signals[N_SIGNALS];

static void
orion_dialog_update_default_size(OrionDialog* self)
{
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    if (priv->follows_content_size) {
        gtk_window_set_default_size(GTK_WINDOW(self), -1, -1);
    } else {
        gtk_window_set_default_size(GTK_WINDOW(self), priv->content_width, priv->content_height);
    }
}

// True if the dialog's content brings its own header bar (GtkHeaderBar or
// AdwHeaderBar, matched by type name so this file does not need libadwaita).
static gboolean
widget_has_header_bar(GtkWidget* widget)
{
    for (GtkWidget* child = gtk_widget_get_first_child(widget); child; child = gtk_widget_get_next_sibling(child)) {
        if (GTK_IS_HEADER_BAR(child) || g_strcmp0(G_OBJECT_TYPE_NAME(child), "AdwHeaderBar") == 0) {
            return TRUE;
        }
        if (widget_has_header_bar(child)) return TRUE;
    }
    return FALSE;
}

// Dialogs presented from this one move to this one's parent, so a dialog
// that opens the next step of a flow and then closes itself does not take
// the new dialog down with it.
static void
orion_dialog_hand_over_children(OrionDialog* self)
{
    GtkWindow* parent = gtk_window_get_transient_for(GTK_WINDOW(self));
    GList* toplevels = gtk_window_list_toplevels();
    for (GList* l = toplevels; l; l = l->next) {
        GtkWindow* window = GTK_WINDOW(l->data);
        if (window != GTK_WINDOW(self) && gtk_window_get_transient_for(window) == GTK_WINDOW(self)) {
            gtk_window_set_transient_for(window, parent);
        }
    }
    g_list_free(toplevels);
}

static void
orion_dialog_emit_closed(OrionDialog* self)
{
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    if (priv->closed_emitted) return;
    priv->closed_emitted = TRUE;
    g_signal_emit(self, signals[SIGNAL_CLOSED], 0);
}

static gboolean
orion_dialog_close_request(GtkWindow* window)
{
    OrionDialog* self = ORION_DIALOG(window);
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);

    if (!priv->can_close && !priv->forcing_close) {
        g_signal_emit(self, signals[SIGNAL_CLOSE_ATTEMPT], 0);
        return TRUE;  // keep the window
    }

    orion_dialog_hand_over_children(self);
    orion_dialog_emit_closed(self);
    return FALSE;  // let GtkWindow destroy it
}

static gboolean
on_escape(GtkWidget* widget, GVariant*, gpointer)
{
    orion_dialog_close(ORION_DIALOG(widget));
    return TRUE;
}

static void
orion_dialog_get_property(GObject* object, guint prop_id, GValue* value, GParamSpec* pspec)
{
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(ORION_DIALOG(object));
    switch (prop_id) {
        case PROP_CAN_CLOSE: g_value_set_boolean(value, priv->can_close); break;
        case PROP_CONTENT_WIDTH: g_value_set_int(value, priv->content_width); break;
        case PROP_CONTENT_HEIGHT: g_value_set_int(value, priv->content_height); break;
        case PROP_FOLLOWS_CONTENT_SIZE: g_value_set_boolean(value, priv->follows_content_size); break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    }
}

static void
orion_dialog_set_property(GObject* object, guint prop_id, const GValue* value, GParamSpec* pspec)
{
    OrionDialog* self = ORION_DIALOG(object);
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    switch (prop_id) {
        case PROP_CAN_CLOSE: orion_dialog_set_can_close(self, g_value_get_boolean(value)); break;
        case PROP_CONTENT_WIDTH: orion_dialog_set_content_width(self, g_value_get_int(value)); break;
        case PROP_CONTENT_HEIGHT: orion_dialog_set_content_height(self, g_value_get_int(value)); break;
        case PROP_FOLLOWS_CONTENT_SIZE:
            priv->follows_content_size = g_value_get_boolean(value);
            orion_dialog_update_default_size(self);
            break;
        default: G_OBJECT_WARN_INVALID_PROPERTY_ID(object, prop_id, pspec);
    }
}

static void
orion_dialog_dispose(GObject* object)
{
    // Covers gtk_window_destroy() without a close request.
    orion_dialog_hand_over_children(ORION_DIALOG(object));
    orion_dialog_emit_closed(ORION_DIALOG(object));
    G_OBJECT_CLASS(orion_dialog_parent_class)->dispose(object);
}

static void
orion_dialog_class_init(OrionDialogClass* klass)
{
    GObjectClass* object_class = G_OBJECT_CLASS(klass);
    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    GtkWindowClass* window_class = GTK_WINDOW_CLASS(klass);

    object_class->get_property = orion_dialog_get_property;
    object_class->set_property = orion_dialog_set_property;
    object_class->dispose = orion_dialog_dispose;
    window_class->close_request = orion_dialog_close_request;

    props[PROP_CAN_CLOSE] = g_param_spec_boolean("can-close", NULL, NULL, TRUE,
        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));
    props[PROP_CONTENT_WIDTH] = g_param_spec_int("content-width", NULL, NULL, -1, G_MAXINT, -1,
        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));
    props[PROP_CONTENT_HEIGHT] = g_param_spec_int("content-height", NULL, NULL, -1, G_MAXINT, -1,
        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS | G_PARAM_EXPLICIT_NOTIFY));
    props[PROP_FOLLOWS_CONTENT_SIZE] = g_param_spec_boolean("follows-content-size", NULL, NULL, FALSE,
        (GParamFlags)(G_PARAM_READWRITE | G_PARAM_STATIC_STRINGS));
    g_object_class_install_properties(object_class, N_PROPS, props);

    signals[SIGNAL_CLOSED] = g_signal_new("closed", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        G_STRUCT_OFFSET(OrionDialogClass, closed), NULL, NULL, NULL, G_TYPE_NONE, 0);
    signals[SIGNAL_CLOSE_ATTEMPT] = g_signal_new("close-attempt", G_TYPE_FROM_CLASS(klass), G_SIGNAL_RUN_LAST,
        0, NULL, NULL, NULL, G_TYPE_NONE, 0);

    gtk_widget_class_add_binding(widget_class, GDK_KEY_Escape, (GdkModifierType)0, on_escape, NULL);
    gtk_widget_class_set_css_name(widget_class, "window");
}

static void
orion_dialog_init(OrionDialog* self)
{
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    priv->can_close = TRUE;
    priv->content_width = -1;
    priv->content_height = -1;

    gtk_window_set_modal(GTK_WINDOW(self), TRUE);
    gtk_widget_add_css_class(GTK_WIDGET(self), "dialog");
}

OrionDialog*
orion_dialog_new(void)
{
    return ORION_DIALOG(g_object_new(ORION_TYPE_DIALOG, NULL));
}

void
orion_dialog_present(OrionDialog* self, GtkWidget* parent)
{
    g_return_if_fail(ORION_IS_DIALOG(self));

    if (parent) {
        GtkRoot* root = gtk_widget_get_root(parent);
        if (GTK_IS_WINDOW(root) && GTK_WINDOW(root) != GTK_WINDOW(self)) {
            gtk_window_set_transient_for(GTK_WINDOW(self), GTK_WINDOW(root));
            if (GtkApplication* app = gtk_window_get_application(GTK_WINDOW(root))) {
                gtk_window_set_application(GTK_WINDOW(self), app);
            }
        }
    }

    // Widgets inside the dialog use the browser window's "win." actions
    // (menus, buttons). They were reachable when the dialog lived inside the
    // window; forward them now that it is its own window.
    if (GtkWindow* host = orion_dialog_get_host_window(parent)) {
        if (G_IS_ACTION_GROUP(host)) {
            gtk_widget_insert_action_group(GTK_WIDGET(self), "win", G_ACTION_GROUP(host));
        }
    }

    // Avoid a second title bar when the content brings its own header bar.
    // An empty, hidden titlebar widget turns off GTK's default one.
    if (!gtk_window_get_titlebar(GTK_WINDOW(self))) {
        GtkWidget* child = gtk_window_get_child(GTK_WINDOW(self));
        if (child && (GTK_IS_HEADER_BAR(child) || widget_has_header_bar(child))) {
            GtkWidget* empty = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
            gtk_widget_set_visible(empty, FALSE);
            gtk_window_set_titlebar(GTK_WINDOW(self), empty);
        }
    }

    gtk_window_present(GTK_WINDOW(self));
}

gboolean
orion_dialog_close(OrionDialog* self)
{
    g_return_val_if_fail(ORION_IS_DIALOG(self), FALSE);
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    if (!priv->can_close) {
        g_signal_emit(self, signals[SIGNAL_CLOSE_ATTEMPT], 0);
        return FALSE;
    }
    gtk_window_close(GTK_WINDOW(self));
    return TRUE;
}

void
orion_dialog_force_close(OrionDialog* self)
{
    g_return_if_fail(ORION_IS_DIALOG(self));
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    priv->forcing_close = TRUE;
    gtk_window_close(GTK_WINDOW(self));
}

void
orion_dialog_set_can_close(OrionDialog* self, gboolean can_close)
{
    g_return_if_fail(ORION_IS_DIALOG(self));
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    can_close = !!can_close;
    if (priv->can_close == can_close) return;
    priv->can_close = can_close;
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_CAN_CLOSE]);
}

gboolean
orion_dialog_get_can_close(OrionDialog* self)
{
    g_return_val_if_fail(ORION_IS_DIALOG(self), TRUE);
    return ((OrionDialogPrivate*)orion_dialog_get_instance_private(self))->can_close;
}

void
orion_dialog_set_content_width(OrionDialog* self, int width)
{
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    if (priv->content_width == width) return;
    priv->content_width = width;
    orion_dialog_update_default_size(self);
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_CONTENT_WIDTH]);
}

void
orion_dialog_set_content_height(OrionDialog* self, int height)
{
    OrionDialogPrivate* priv = (OrionDialogPrivate*)orion_dialog_get_instance_private(self);
    if (priv->content_height == height) return;
    priv->content_height = height;
    orion_dialog_update_default_size(self);
    g_object_notify_by_pspec(G_OBJECT(self), props[PROP_CONTENT_HEIGHT]);
}

GtkWindow*
orion_dialog_get_host_window(GtkWidget* widget)
{
    if (!widget) return NULL;
    GtkRoot* root = gtk_widget_get_root(widget);
    GtkWindow* window = GTK_IS_WINDOW(root) ? GTK_WINDOW(root) : NULL;
    // A dialog that has not been presented yet has no host: return NULL,
    // as gtk_widget_get_root() did for a widget inside an unpresented
    // AdwDialog (callers check for that).
    while (window && ORION_IS_DIALOG(window)) {
        window = gtk_window_get_transient_for(window);
    }
    return window;
}
