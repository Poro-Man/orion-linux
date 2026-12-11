#include "widget/header_bar_util.h"

#include "widget/orion_split_view.h"
#include <string>

namespace orion::gtk {

namespace {

enum class Side { none, start, end };

// Which side of a split view a widget is on.
Side
side_of(GtkWidget* widget)
{
    GtkWidget* split = gtk_widget_get_ancestor(widget, ORION_TYPE_NAVIGATION_SPLIT_VIEW);
    if (!split) return Side::none;
    OrionNavigationPage* sidebar = orion_navigation_split_view_get_sidebar(ORION_NAVIGATION_SPLIT_VIEW(split));
    OrionNavigationPage* content = orion_navigation_split_view_get_content(ORION_NAVIGATION_SPLIT_VIEW(split));
    if (sidebar && gtk_widget_is_ancestor(widget, GTK_WIDGET(sidebar))) return Side::start;
    if (content && gtk_widget_is_ancestor(widget, GTK_WIDGET(content))) return Side::end;
    return Side::none;
}

void
apply(GtkHeaderBar* bar, Side side)
{
    char* layout = NULL;
    g_object_get(gtk_widget_get_settings(GTK_WIDGET(bar)), "gtk-decoration-layout", &layout, NULL);
    std::string full = layout ? layout : ":close";
    g_free(layout);

    size_t colon = full.find(':');
    std::string left = colon == std::string::npos ? full : full.substr(0, colon);
    std::string right = colon == std::string::npos ? "" : full.substr(colon + 1);
    std::string mine = side == Side::start ? left + ":" : ":" + right;
    gtk_header_bar_set_decoration_layout(bar, mine.c_str());
}

void
collect(GtkWidget* widget, GPtrArray* out)
{
    for (GtkWidget* c = gtk_widget_get_first_child(widget); c; c = gtk_widget_get_next_sibling(c)) {
        if (GTK_IS_HEADER_BAR(c)) g_ptr_array_add(out, c);
        collect(c, out);
    }
}

} // namespace

void
split_header_bar_decorations(GtkWidget* root)
{
    GPtrArray* bars = g_ptr_array_new();
    collect(root, bars);
    for (guint i = 0; i < bars->len; i++) {
        GtkHeaderBar* bar = GTK_HEADER_BAR(g_ptr_array_index(bars, i));
        Side side = side_of(GTK_WIDGET(bar));
        if (side == Side::none) continue;
        apply(bar, side);
        g_signal_connect_object(gtk_widget_get_settings(GTK_WIDGET(bar)), "notify::gtk-decoration-layout",
            G_CALLBACK(+[](GObject*, GParamSpec*, gpointer data) {
                GtkHeaderBar* bar = GTK_HEADER_BAR(data);
                apply(bar, side_of(GTK_WIDGET(bar)));
            }), bar, G_CONNECT_DEFAULT);
    }
    g_ptr_array_free(bars, TRUE);
}

}
