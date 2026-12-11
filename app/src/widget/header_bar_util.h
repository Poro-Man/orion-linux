#pragma once

#include <gtk/gtk.h>

namespace orion::gtk {

// GtkHeaderBar shows all window buttons wherever it is. In a split view
// that puts them on both the sidebar header and the content header. This
// gives every GtkHeaderBar under `root` only its side's half of the
// desktop's decoration layout (sidebar: the left half, content: the right
// half), as AdwHeaderBar did, and follows changes to the setting.
// Header bars outside a split view are left alone.
void split_header_bar_decorations(GtkWidget* root);

}
