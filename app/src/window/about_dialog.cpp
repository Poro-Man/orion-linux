#include <gtk/gtk.h>
#include <glib/gi18n.h>
#include <string>

#include "app.h"
#include "about_dialog.h"
#include "util/webkit_util.h"
#include "widget/orion_dialog.h"

namespace {

// Shown under "System Information" and copyable, for bug reports.
std::string
system_information()
{
    const char* session = g_getenv("XDG_SESSION_TYPE");
    const char* desktop = g_getenv("XDG_CURRENT_DESKTOP");
    char* gtk_version = g_strdup_printf("%u.%u.%u",
        gtk_get_major_version(), gtk_get_minor_version(), gtk_get_micro_version());

    std::string info;
    info += "Orion " APPLICATION_VERSION "\n";
    info += "WebKit " + orion::webkit::get_webkit_version() + "\n";
    info += std::string("GTK ") + gtk_version + "\n";
    info += std::string("Session: ") + (session ? session : "unknown") + "\n";
    info += std::string("Desktop: ") + (desktop ? desktop : "unknown") + "\n";
    g_free(gtk_version);
    return info;
}

} // namespace

void
about_dialog_present(GtkWidget* parent)
{
    GtkWindow* host = orion_dialog_get_host_window(parent);

    // One About window per browser window, hidden on close and reused.
    // Destroying a GtkAboutDialog that an accessibility client (a screen
    // reader, or AT-SPI tooling) has walked crashes GTK 4.24 in its AT-SPI
    // code; hiding it avoids that.
    static const char* about_key = "orion-about-window";
    if (host) {
        if (GtkWindow* existing = GTK_WINDOW(g_object_get_data(G_OBJECT(host), about_key))) {
            gtk_window_present(existing);
            return;
        }
    }

    std::string version = APPLICATION_VERSION " (WebKit " + orion::webkit::get_webkit_version() + ")";
    std::string info = system_information();

    GtkAboutDialog* about = GTK_ABOUT_DIALOG(gtk_about_dialog_new());
    gtk_about_dialog_set_program_name(about, "Orion");
    gtk_about_dialog_set_logo_icon_name(about, "orion-logo");
    gtk_about_dialog_set_version(about, version.c_str());
    gtk_about_dialog_set_comments(about, _("A fast, private browser."));
    gtk_about_dialog_set_website(about, "https://kagi.com/orion/");
    gtk_about_dialog_set_website_label(about, _("Website"));
    gtk_about_dialog_set_copyright(about, "© 2025-2026 Kagi");
    gtk_about_dialog_set_system_information(about, info.c_str());

    const char* support[] = {
        "Report an Issue https://github.com/kagisearch/orion-linux/issues/new",
        "Feedback https://orionfeedback.org/",
        NULL,
    };
    gtk_about_dialog_add_credit_section(about, _("Support"), support);

    GtkWindow* window = GTK_WINDOW(about);
    gtk_window_set_modal(window, TRUE);
    gtk_window_set_hide_on_close(window, TRUE);
    if (host) {
        gtk_window_set_transient_for(window, host);
        gtk_window_set_destroy_with_parent(window, TRUE);
        if (GtkApplication* app = gtk_window_get_application(host)) {
            gtk_window_set_application(window, app);
        }
        // Forget the window if it is destroyed with its host.
        g_object_set_data(G_OBJECT(host), about_key, window);
        g_signal_connect_object(window, "destroy", G_CALLBACK(+[](GtkWidget*, gpointer host_ptr) {
            g_object_set_data(G_OBJECT(host_ptr), "orion-about-window", NULL);
        }), host, G_CONNECT_DEFAULT);
    }
    gtk_window_present(window);
}
