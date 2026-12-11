#include <gtk/gtk.h>
#include "widget/orion_alert_dialog.h"
#include <glib/gi18n.h>

#include "set_default_search_engine_dialog.h"
#include "window/settings_dialog.h"

static void
on_yes(OrionAlertDialog* self, gchar* response, OrionWindow* win)
{
    if (g_strcmp0(response, "yes") == 0) {
        gtk_widget_activate_action(GTK_WIDGET(win), "win.orion-settings-on-page", "i", 7);
    }
}

OrionDialog*
set_default_search_engine_dialog_new(OrionWindow* parent)
{
    OrionDialog* dialog = orion_alert_dialog_new(NULL, NULL);

	orion_alert_dialog_format_body_markup(
		ORION_ALERT_DIALOG(dialog),
		_("<b>No default search engine selected.</b>\n\nWould you like to set one now?")
    );

	orion_alert_dialog_add_responses(
		ORION_ALERT_DIALOG(dialog),
		"no", _("_No"),
		"yes", _("_Yes"),
		NULL
    );

	orion_alert_dialog_set_response_appearance(
		ORION_ALERT_DIALOG(dialog),
		"yes",
		ORION_RESPONSE_SUGGESTED
    );

	orion_alert_dialog_set_default_response(ORION_ALERT_DIALOG(dialog), "yes");
	orion_alert_dialog_set_close_response(ORION_ALERT_DIALOG(dialog), "no");

    // GLib automatically pass NULL user_data to the callback if parent is destroyed/finalized
    // before the callback is called
	g_signal_connect_object(dialog, "response", G_CALLBACK(on_yes), parent, G_CONNECT_DEFAULT);
	return dialog;
}