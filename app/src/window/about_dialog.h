#pragma once

#include <gtk/gtk.h>

// Shows the About window, modal and transient for the browser window that
// `parent` belongs to. Uses GtkAboutDialog (no libadwaita).
void about_dialog_present(GtkWidget* parent);
