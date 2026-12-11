#pragma once

// OrionToolbarView: libadwaita-free replacement for AdwToolbarView.
//
// Top bars, a content widget and bottom bars, stacked vertically. In
// Blueprint:
//
//   $OrionToolbarView {
//     [top]    Gtk.HeaderBar {}
//     Gtk.Box  { ... }          // content
//     [bottom] Gtk.ActionBar {}
//   }
//
// Properties: content, top-bar-style, bottom-bar-style ("flat", "raised",
// "raised-border"), extend-content-to-top-edge (content runs under the top
// bars, which are drawn over it: used for the auto-hiding toolbar in
// fullscreen).

#include <gtk/gtk.h>

G_BEGIN_DECLS

typedef enum {
    ORION_TOOLBAR_FLAT,
    ORION_TOOLBAR_RAISED,
    ORION_TOOLBAR_RAISED_BORDER,
} OrionToolbarStyle;

#define ORION_TYPE_TOOLBAR_STYLE (orion_toolbar_style_get_type())
GType orion_toolbar_style_get_type(void);

#define ORION_TYPE_TOOLBAR_VIEW (orion_toolbar_view_get_type())
G_DECLARE_FINAL_TYPE(OrionToolbarView, orion_toolbar_view, ORION, TOOLBAR_VIEW, GtkWidget)

GtkWidget* orion_toolbar_view_new(void);

void orion_toolbar_view_set_content(OrionToolbarView* self, GtkWidget* content);
GtkWidget* orion_toolbar_view_get_content(OrionToolbarView* self);

void orion_toolbar_view_add_top_bar(OrionToolbarView* self, GtkWidget* widget);
void orion_toolbar_view_add_bottom_bar(OrionToolbarView* self, GtkWidget* widget);

void orion_toolbar_view_set_top_bar_style(OrionToolbarView* self, OrionToolbarStyle style);
void orion_toolbar_view_set_bottom_bar_style(OrionToolbarView* self, OrionToolbarStyle style);

void orion_toolbar_view_set_extend_content_to_top_edge(OrionToolbarView* self, gboolean extend);
gboolean orion_toolbar_view_get_extend_content_to_top_edge(OrionToolbarView* self);

G_END_DECLS
