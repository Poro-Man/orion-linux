#pragma once

// OrionBin: libadwaita-free replacement for AdwBin. A widget with one
// child, filling it. Derivable, as several Orion widgets subclass it.
// In Blueprint the child is the default child or the "child" property.

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define ORION_TYPE_BIN (orion_bin_get_type())
G_DECLARE_DERIVABLE_TYPE(OrionBin, orion_bin, ORION, BIN, GtkWidget)

struct _OrionBinClass
{
    GtkWidgetClass parent_class;
    gpointer padding[4];
};

GtkWidget* orion_bin_new(void);
GtkWidget* orion_bin_get_child(OrionBin* self);
void orion_bin_set_child(OrionBin* self, GtkWidget* child);

G_END_DECLS
