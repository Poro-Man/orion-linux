#pragma once

// OrionWrapBox: libadwaita-free replacement for AdwWrapBox, with the parts
// Orion uses. Lays children out left to right (right to left in RTL),
// starting a new line when the next child does not fit. Children are
// direct children of the box, in order. Properties: child-spacing (between
// children on a line), line-spacing (between lines).

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define ORION_TYPE_WRAP_BOX (orion_wrap_box_get_type())
G_DECLARE_FINAL_TYPE(OrionWrapBox, orion_wrap_box, ORION, WRAP_BOX, GtkWidget)

GtkWidget* orion_wrap_box_new(void);
void orion_wrap_box_append(OrionWrapBox* self, GtkWidget* child);
void orion_wrap_box_remove(OrionWrapBox* self, GtkWidget* child);
void orion_wrap_box_remove_all(OrionWrapBox* self);

G_END_DECLS
