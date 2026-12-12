#pragma once

// OrionClamp: libadwaita-free replacement for AdwClamp. Limits its child's
// size along one orientation to maximum-size, centring it, and eases
// towards that limit from tightening-threshold, as AdwClamp does.
// Properties: child, orientation (horizontal), maximum-size (600),
// tightening-threshold (400).

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define ORION_TYPE_CLAMP (orion_clamp_get_type())
G_DECLARE_FINAL_TYPE(OrionClamp, orion_clamp, ORION, CLAMP, GtkWidget)

GtkWidget* orion_clamp_new(void);
GtkWidget* orion_clamp_get_child(OrionClamp* self);
void orion_clamp_set_child(OrionClamp* self, GtkWidget* child);

G_END_DECLS
