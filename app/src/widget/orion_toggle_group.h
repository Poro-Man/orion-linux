#pragma once

// libadwaita-free replacements for AdwToggleGroup and AdwToggle.
//
// OrionToggleGroup is a row of linked toggle buttons, one of which is
// active (a segmented control). It behaves like AdwToggleGroup: the first
// toggle added becomes active, clicking the active toggle keeps it active,
// and setting an index out of range clears the selection
// (GTK_INVALID_LIST_POSITION). Properties: active, active-name,
// homogeneous, can-shrink, n-toggles.
//
// OrionToggle is not a widget; it describes one button: label (with
// use-underline), icon-name, child, name, tooltip, enabled. Changing it
// updates its button. In Blueprint toggles are children of the group.

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define ORION_TYPE_TOGGLE (orion_toggle_get_type())
G_DECLARE_FINAL_TYPE(OrionToggle, orion_toggle, ORION, TOGGLE, GObject)

OrionToggle* orion_toggle_new(void);
const char* orion_toggle_get_label(OrionToggle* self);
void orion_toggle_set_label(OrionToggle* self, const char* label);
const char* orion_toggle_get_icon_name(OrionToggle* self);
void orion_toggle_set_icon_name(OrionToggle* self, const char* icon_name);
GtkWidget* orion_toggle_get_child(OrionToggle* self);
void orion_toggle_set_child(OrionToggle* self, GtkWidget* child);
const char* orion_toggle_get_name(OrionToggle* self);
void orion_toggle_set_name(OrionToggle* self, const char* name);
guint orion_toggle_get_index(OrionToggle* self);

#define ORION_TYPE_TOGGLE_GROUP (orion_toggle_group_get_type())
G_DECLARE_FINAL_TYPE(OrionToggleGroup, orion_toggle_group, ORION, TOGGLE_GROUP, GtkWidget)

GtkWidget* orion_toggle_group_new(void);
void orion_toggle_group_add(OrionToggleGroup* self, OrionToggle* toggle);
void orion_toggle_group_remove(OrionToggleGroup* self, OrionToggle* toggle);
void orion_toggle_group_remove_all(OrionToggleGroup* self);
OrionToggle* orion_toggle_group_get_toggle(OrionToggleGroup* self, guint index);
OrionToggle* orion_toggle_group_get_toggle_by_name(OrionToggleGroup* self, const char* name);
guint orion_toggle_group_get_n_toggles(OrionToggleGroup* self);
guint orion_toggle_group_get_active(OrionToggleGroup* self);
void orion_toggle_group_set_active(OrionToggleGroup* self, guint index);
const char* orion_toggle_group_get_active_name(OrionToggleGroup* self);
void orion_toggle_group_set_active_name(OrionToggleGroup* self, const char* name);

G_END_DECLS
