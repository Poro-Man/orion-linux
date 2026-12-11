#pragma once

// libadwaita-free replacements for AdwNavigationSplitView,
// AdwNavigationPage and AdwOverlaySplitView, with the parts Orion uses.
//
// OrionNavigationSplitView: a sidebar page beside a content page.
//   Properties: sidebar, content (OrionNavigationPage), min-sidebar-width
//   (180), max-sidebar-width (280), sidebar-width-fraction (0.25).
//
// OrionNavigationPage: holds one child, with a title.
//
// OrionOverlaySplitView: a sidebar that can be shown or hidden beside the
//   content, or, when collapsed, over it. Properties: sidebar, content,
//   show-sidebar, sidebar-position (start or end), collapsed, and the
//   sidebar width properties above. Showing and hiding slides the sidebar
//   (when animations are enabled). When collapsed, a click outside the
//   sidebar or Escape hides it, as in libadwaita.
//
// The sidebar gets the "sidebar-pane" CSS class and the content
// "content-pane", as in libadwaita, so existing styles apply.

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define ORION_TYPE_NAVIGATION_PAGE (orion_navigation_page_get_type())
G_DECLARE_FINAL_TYPE(OrionNavigationPage, orion_navigation_page, ORION, NAVIGATION_PAGE, GtkWidget)

GtkWidget* orion_navigation_page_new(GtkWidget* child, const char* title);
GtkWidget* orion_navigation_page_get_child(OrionNavigationPage* self);
void orion_navigation_page_set_child(OrionNavigationPage* self, GtkWidget* child);
const char* orion_navigation_page_get_title(OrionNavigationPage* self);
void orion_navigation_page_set_title(OrionNavigationPage* self, const char* title);

#define ORION_TYPE_NAVIGATION_SPLIT_VIEW (orion_navigation_split_view_get_type())
G_DECLARE_FINAL_TYPE(OrionNavigationSplitView, orion_navigation_split_view, ORION, NAVIGATION_SPLIT_VIEW, GtkWidget)

OrionNavigationPage* orion_navigation_split_view_get_sidebar(OrionNavigationSplitView* self);
void orion_navigation_split_view_set_sidebar(OrionNavigationSplitView* self, OrionNavigationPage* page);
OrionNavigationPage* orion_navigation_split_view_get_content(OrionNavigationSplitView* self);
void orion_navigation_split_view_set_content(OrionNavigationSplitView* self, OrionNavigationPage* page);

#define ORION_TYPE_OVERLAY_SPLIT_VIEW (orion_overlay_split_view_get_type())
G_DECLARE_FINAL_TYPE(OrionOverlaySplitView, orion_overlay_split_view, ORION, OVERLAY_SPLIT_VIEW, GtkWidget)

GtkWidget* orion_overlay_split_view_get_sidebar(OrionOverlaySplitView* self);
void orion_overlay_split_view_set_sidebar(OrionOverlaySplitView* self, GtkWidget* sidebar);
GtkWidget* orion_overlay_split_view_get_content(OrionOverlaySplitView* self);
void orion_overlay_split_view_set_content(OrionOverlaySplitView* self, GtkWidget* content);
gboolean orion_overlay_split_view_get_show_sidebar(OrionOverlaySplitView* self);
void orion_overlay_split_view_set_show_sidebar(OrionOverlaySplitView* self, gboolean show);
gboolean orion_overlay_split_view_get_collapsed(OrionOverlaySplitView* self);
void orion_overlay_split_view_set_collapsed(OrionOverlaySplitView* self, gboolean collapsed);
GtkPackType orion_overlay_split_view_get_sidebar_position(OrionOverlaySplitView* self);
void orion_overlay_split_view_set_sidebar_position(OrionOverlaySplitView* self, GtkPackType position);

G_END_DECLS
