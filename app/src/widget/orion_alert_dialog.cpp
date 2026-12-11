#include "widget/orion_alert_dialog.h"

struct _OrionAlertDialog
{
    OrionDialog parent;

    GtkWidget* heading_label;
    GtkWidget* body_label;
    GtkWidget* response_box;

    char* close_response;
    char* default_response;
    gboolean responded;
};

G_DEFINE_FINAL_TYPE(OrionAlertDialog, orion_alert_dialog, ORION_TYPE_DIALOG)

enum {
    SIGNAL_RESPONSE,
    N_SIGNALS,
};

static guint signals[N_SIGNALS];

static const char* response_id_key = "orion-alert-response-id";

static void
orion_alert_dialog_emit_response(OrionAlertDialog* self, const char* id)
{
    if (self->responded) return;
    self->responded = TRUE;
    g_object_ref(self);
    g_signal_emit(self, signals[SIGNAL_RESPONSE], g_quark_from_string(id), id);
    g_object_unref(self);
}

static void
on_response_button_clicked(GtkButton* button, gpointer user_data)
{
    OrionAlertDialog* self = ORION_ALERT_DIALOG(user_data);
    // Copy the id: a handler may destroy the button.
    char* id = g_strdup((const char*)g_object_get_data(G_OBJECT(button), response_id_key));
    g_object_ref(self);
    orion_alert_dialog_emit_response(self, id);
    orion_dialog_force_close(ORION_DIALOG(self));
    g_object_unref(self);
    g_free(id);
}

static GtkButton*
find_response_button(OrionAlertDialog* self, const char* id)
{
    for (GtkWidget* child = gtk_widget_get_first_child(self->response_box); child; child = gtk_widget_get_next_sibling(child)) {
        if (g_strcmp0((const char*)g_object_get_data(G_OBJECT(child), response_id_key), id) == 0) {
            return GTK_BUTTON(child);
        }
    }
    return NULL;
}

static gboolean
orion_alert_dialog_close_request(GtkWindow* window)
{
    OrionAlertDialog* self = ORION_ALERT_DIALOG(window);
    // Respond before "closed", in the order AdwAlertDialog uses.
    if (orion_dialog_get_can_close(ORION_DIALOG(self))) {
        orion_alert_dialog_emit_response(self, self->close_response);
    }
    return GTK_WINDOW_CLASS(orion_alert_dialog_parent_class)->close_request(window);
}

static void
orion_alert_dialog_finalize(GObject* object)
{
    OrionAlertDialog* self = ORION_ALERT_DIALOG(object);
    g_free(self->close_response);
    g_free(self->default_response);
    G_OBJECT_CLASS(orion_alert_dialog_parent_class)->finalize(object);
}

static void
orion_alert_dialog_class_init(OrionAlertDialogClass* klass)
{
    G_OBJECT_CLASS(klass)->finalize = orion_alert_dialog_finalize;
    GTK_WINDOW_CLASS(klass)->close_request = orion_alert_dialog_close_request;

    // Same signature as AdwAlertDialog::response.
    signals[SIGNAL_RESPONSE] = g_signal_new("response", G_TYPE_FROM_CLASS(klass),
        (GSignalFlags)(G_SIGNAL_RUN_LAST | G_SIGNAL_DETAILED), 0, NULL, NULL, NULL,
        G_TYPE_NONE, 1, G_TYPE_STRING);
}

static void
orion_alert_dialog_init(OrionAlertDialog* self)
{
    self->close_response = g_strdup("close");

    GtkWindow* window = GTK_WINDOW(self);
    gtk_window_set_title(window, "Orion");  // replaced by the heading, if any
    gtk_window_set_resizable(window, FALSE);
    gtk_widget_add_css_class(GTK_WIDGET(self), "message");
    gtk_widget_add_css_class(GTK_WIDGET(self), "alert");
    orion_dialog_set_content_width(ORION_DIALOG(self), 360);

    // No title bar: the heading is the title, as in a message dialog.
    GtkWidget* no_titlebar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_widget_set_visible(no_titlebar, FALSE);
    gtk_window_set_titlebar(window, no_titlebar);

    GtkWidget* box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);
    gtk_widget_set_margin_top(box, 24);
    gtk_widget_set_margin_bottom(box, 18);
    gtk_widget_set_margin_start(box, 24);
    gtk_widget_set_margin_end(box, 24);

    self->heading_label = gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(self->heading_label), TRUE);
    gtk_label_set_justify(GTK_LABEL(self->heading_label), GTK_JUSTIFY_CENTER);
    gtk_label_set_max_width_chars(GTK_LABEL(self->heading_label), 30);
    gtk_widget_add_css_class(self->heading_label, "title-2");
    gtk_widget_set_visible(self->heading_label, FALSE);
    gtk_box_append(GTK_BOX(box), self->heading_label);

    self->body_label = gtk_label_new(NULL);
    gtk_label_set_wrap(GTK_LABEL(self->body_label), TRUE);
    gtk_label_set_justify(GTK_LABEL(self->body_label), GTK_JUSTIFY_CENTER);
    gtk_label_set_max_width_chars(GTK_LABEL(self->body_label), 40);
    gtk_widget_add_css_class(self->body_label, "body");
    gtk_widget_set_visible(self->body_label, FALSE);
    gtk_box_append(GTK_BOX(box), self->body_label);

    self->response_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_box_set_homogeneous(GTK_BOX(self->response_box), TRUE);
    gtk_widget_set_margin_top(self->response_box, 12);
    gtk_box_append(GTK_BOX(box), self->response_box);

    gtk_window_set_child(window, box);
}

OrionDialog*
orion_alert_dialog_new(const char* heading, const char* body)
{
    OrionAlertDialog* self = ORION_ALERT_DIALOG(g_object_new(ORION_TYPE_ALERT_DIALOG, NULL));
    if (heading) orion_alert_dialog_set_heading(self, heading);
    if (body) orion_alert_dialog_set_body(self, body);
    return ORION_DIALOG(self);
}

void
orion_alert_dialog_set_heading(OrionAlertDialog* self, const char* heading)
{
    g_return_if_fail(ORION_IS_ALERT_DIALOG(self));
    gtk_label_set_text(GTK_LABEL(self->heading_label), heading ? heading : "");
    gtk_widget_set_visible(self->heading_label, heading && *heading);
    gtk_window_set_title(GTK_WINDOW(self), heading && *heading ? heading : "Orion");
}

void
orion_alert_dialog_format_heading(OrionAlertDialog* self, const char* format, ...)
{
    va_list args;
    va_start(args, format);
    char* heading = g_strdup_vprintf(format, args);
    va_end(args);
    orion_alert_dialog_set_heading(self, heading);
    g_free(heading);
}

void
orion_alert_dialog_set_body(OrionAlertDialog* self, const char* body)
{
    g_return_if_fail(ORION_IS_ALERT_DIALOG(self));
    gtk_label_set_use_markup(GTK_LABEL(self->body_label), FALSE);
    gtk_label_set_text(GTK_LABEL(self->body_label), body ? body : "");
    gtk_widget_set_visible(self->body_label, body && *body);
}

void
orion_alert_dialog_format_body_markup(OrionAlertDialog* self, const char* format, ...)
{
    g_return_if_fail(ORION_IS_ALERT_DIALOG(self));
    va_list args;
    va_start(args, format);
    // Escapes the arguments, as AdwAlertDialog does.
    char* markup = g_markup_vprintf_escaped(format, args);
    va_end(args);
    gtk_label_set_markup(GTK_LABEL(self->body_label), markup);
    gtk_widget_set_visible(self->body_label, *markup != '\0');
    g_free(markup);
}

void
orion_alert_dialog_add_response(OrionAlertDialog* self, const char* id, const char* label)
{
    g_return_if_fail(ORION_IS_ALERT_DIALOG(self));
    g_return_if_fail(id != NULL);
    GtkWidget* button = gtk_button_new_with_mnemonic(label);
    g_object_set_data_full(G_OBJECT(button), response_id_key, g_strdup(id), g_free);
    gtk_widget_set_hexpand(button, TRUE);
    g_signal_connect(button, "clicked", G_CALLBACK(on_response_button_clicked), self);
    gtk_box_append(GTK_BOX(self->response_box), button);
    if (g_strcmp0(self->default_response, id) == 0) {
        gtk_window_set_default_widget(GTK_WINDOW(self), button);
    }
}

void
orion_alert_dialog_add_responses(OrionAlertDialog* self, const char* first_id, ...)
{
    va_list args;
    va_start(args, first_id);
    for (const char* id = first_id; id; id = va_arg(args, const char*)) {
        const char* label = va_arg(args, const char*);
        orion_alert_dialog_add_response(self, id, label);
    }
    va_end(args);
}

void
orion_alert_dialog_set_response_appearance(OrionAlertDialog* self, const char* id, OrionResponseAppearance appearance)
{
    g_return_if_fail(ORION_IS_ALERT_DIALOG(self));
    GtkButton* button = find_response_button(self, id);
    if (!button) return;
    gtk_widget_remove_css_class(GTK_WIDGET(button), "suggested-action");
    gtk_widget_remove_css_class(GTK_WIDGET(button), "destructive-action");
    if (appearance == ORION_RESPONSE_SUGGESTED) gtk_widget_add_css_class(GTK_WIDGET(button), "suggested-action");
    if (appearance == ORION_RESPONSE_DESTRUCTIVE) gtk_widget_add_css_class(GTK_WIDGET(button), "destructive-action");
}

void
orion_alert_dialog_set_default_response(OrionAlertDialog* self, const char* id)
{
    g_return_if_fail(ORION_IS_ALERT_DIALOG(self));
    g_free(self->default_response);
    self->default_response = g_strdup(id);
    GtkButton* button = find_response_button(self, id);
    gtk_window_set_default_widget(GTK_WINDOW(self), button ? GTK_WIDGET(button) : NULL);
    if (button) gtk_window_set_focus(GTK_WINDOW(self), GTK_WIDGET(button));
}

void
orion_alert_dialog_set_close_response(OrionAlertDialog* self, const char* id)
{
    g_return_if_fail(ORION_IS_ALERT_DIALOG(self));
    g_free(self->close_response);
    self->close_response = g_strdup(id ? id : "close");
}
