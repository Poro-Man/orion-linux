#pragma once

// OrionTabOverview: libadwaita-free replacement for AdwTabOverview. Shows
// its child normally; when open, covers it with a grid of the tab view's
// pages (still image, icon, title, close button). Activating a card selects
// that page and closes the overview.
//
// Properties: child, view (OrionTabView), enable-new-tab, open.
// Signal: create-tab -> OrionTabPage* (the "New Tab" button).
// Actions: overview.open, overview.close. Escape closes it.

#include "widget/orion_tab_view.h"

G_BEGIN_DECLS

#define ORION_TYPE_TAB_OVERVIEW (orion_tab_overview_get_type())
G_DECLARE_FINAL_TYPE(OrionTabOverview, orion_tab_overview, ORION, TAB_OVERVIEW, GtkWidget)

GtkWidget* orion_tab_overview_get_child(OrionTabOverview* self);
void orion_tab_overview_set_child(OrionTabOverview* self, GtkWidget* child);
OrionTabView* orion_tab_overview_get_view(OrionTabOverview* self);
void orion_tab_overview_set_view(OrionTabOverview* self, OrionTabView* view);
gboolean orion_tab_overview_get_open(OrionTabOverview* self);
void orion_tab_overview_set_open(OrionTabOverview* self, gboolean open);

G_END_DECLS
