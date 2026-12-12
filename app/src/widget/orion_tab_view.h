#pragma once

// libadwaita-free replacements for AdwTabView and AdwTabPage, with the API
// Orion uses. Orion draws its own tab bar and sidebar tab list from the
// pages model, so this only manages pages and shows the selected one.
//
// OrionTabPage: one page. Properties: child, parent (both construct-only),
//   title, tooltip, icon, loading, pinned and selected (read-only), and
//   thumbnail (a still image of the page, taken when it is deselected, for
//   the tab overview).
//
// OrionTabView: holds pages in order, pinned pages first, and shows the
//   selected page's child. Properties: selected-page, n-pages,
//   n-pinned-pages, is-transferring-page, menu-model.
//   Signals, as in libadwaita:
//     page-attached(page, position), page-detached(page, position),
//     page-reordered(page, position),
//     close-page(page) -> gboolean: return TRUE to finish later with
//       orion_tab_view_close_page_finish(); the default handler closes
//       unpinned pages and keeps pinned ones;
//     setup-menu(page): before a page's context menu is shown (page may be
//       NULL when it is hidden);
//     create-window -> OrionTabView*: kept for compatibility, not emitted.
//   orion_tab_view_get_pages() returns a GtkSelectionModel of the pages
//   (transfer full), selecting the selected page.

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define ORION_TYPE_TAB_PAGE (orion_tab_page_get_type())
G_DECLARE_FINAL_TYPE(OrionTabPage, orion_tab_page, ORION, TAB_PAGE, GObject)

GtkWidget* orion_tab_page_get_child(OrionTabPage* self);
OrionTabPage* orion_tab_page_get_parent(OrionTabPage* self);
gboolean orion_tab_page_get_selected(OrionTabPage* self);
gboolean orion_tab_page_get_pinned(OrionTabPage* self);
const char* orion_tab_page_get_title(OrionTabPage* self);
void orion_tab_page_set_title(OrionTabPage* self, const char* title);
const char* orion_tab_page_get_tooltip(OrionTabPage* self);
void orion_tab_page_set_tooltip(OrionTabPage* self, const char* tooltip);
GIcon* orion_tab_page_get_icon(OrionTabPage* self);
void orion_tab_page_set_icon(OrionTabPage* self, GIcon* icon);
gboolean orion_tab_page_get_loading(OrionTabPage* self);
void orion_tab_page_set_loading(OrionTabPage* self, gboolean loading);
GdkPaintable* orion_tab_page_get_thumbnail(OrionTabPage* self);
// Takes a new still image of the page's child, if it is on screen.
void orion_tab_page_update_thumbnail(OrionTabPage* self);

#define ORION_TYPE_TAB_VIEW (orion_tab_view_get_type())
G_DECLARE_FINAL_TYPE(OrionTabView, orion_tab_view, ORION, TAB_VIEW, GtkWidget)

OrionTabView* orion_tab_view_new(void);

OrionTabPage* orion_tab_view_insert(OrionTabView* self, GtkWidget* child, int position);
OrionTabPage* orion_tab_view_insert_pinned(OrionTabView* self, GtkWidget* child, int position);
OrionTabPage* orion_tab_view_append(OrionTabView* self, GtkWidget* child);
OrionTabPage* orion_tab_view_add_page(OrionTabView* self, GtkWidget* child, OrionTabPage* parent);

void orion_tab_view_close_page(OrionTabView* self, OrionTabPage* page);
void orion_tab_view_close_page_finish(OrionTabView* self, OrionTabPage* page, gboolean confirm);

int orion_tab_view_get_n_pages(OrionTabView* self);
int orion_tab_view_get_n_pinned_pages(OrionTabView* self);
OrionTabPage* orion_tab_view_get_nth_page(OrionTabView* self, int position);
OrionTabPage* orion_tab_view_get_page(OrionTabView* self, GtkWidget* child);
int orion_tab_view_get_page_position(OrionTabView* self, OrionTabPage* page);
gboolean orion_tab_view_get_is_transferring_page(OrionTabView* self);

OrionTabPage* orion_tab_view_get_selected_page(OrionTabView* self);
void orion_tab_view_set_selected_page(OrionTabView* self, OrionTabPage* page);
gboolean orion_tab_view_select_next_page(OrionTabView* self);
gboolean orion_tab_view_select_previous_page(OrionTabView* self);

void orion_tab_view_set_page_pinned(OrionTabView* self, OrionTabPage* page, gboolean pinned);
gboolean orion_tab_view_reorder_page(OrionTabView* self, OrionTabPage* page, int position);
void orion_tab_view_transfer_page(OrionTabView* self, OrionTabPage* page, OrionTabView* other_view, int position);

GMenuModel* orion_tab_view_get_menu_model(OrionTabView* self);
void orion_tab_view_set_menu_model(OrionTabView* self, GMenuModel* menu_model);
// Emits setup-menu; for whoever shows a page's context menu.
void orion_tab_view_setup_menu(OrionTabView* self, OrionTabPage* page);

GtkSelectionModel* orion_tab_view_get_pages(OrionTabView* self);

G_END_DECLS
