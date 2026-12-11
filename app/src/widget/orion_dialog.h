#pragma once

// OrionDialog: libadwaita-free replacement for AdwDialog.
//
// A modal GtkWindow, transient for the window it is presented from, with
// the parts of AdwDialog's API Orion uses:
//   - properties: title (GtkWindow), child (GtkWindow), content-width,
//     content-height, can-close, follows-content-size
//   - signals: "closed" (once, when the dialog goes away),
//     "close-attempt" (close requested while can-close is FALSE)
//   - orion_dialog_present / _close / _force_close
// Escape closes the dialog. If the dialog's content has its own header bar,
// no default title bar is added, so there is never a double title bar.
//
// Unlike AdwDialog, the dialog is its own toplevel: gtk_widget_get_root()
// on a widget inside it returns the dialog, not the browser window. Use
// orion_dialog_get_host_window() to reach the window it was presented from.

#include <gtk/gtk.h>

G_BEGIN_DECLS

#define ORION_TYPE_DIALOG (orion_dialog_get_type())
G_DECLARE_DERIVABLE_TYPE(OrionDialog, orion_dialog, ORION, DIALOG, GtkWindow)

struct _OrionDialogClass
{
    GtkWindowClass parent_class;

    // Default handler for "closed".
    void (*closed)(OrionDialog* self);

    gpointer padding[4];
};

OrionDialog* orion_dialog_new(void);

// Shows the dialog modal and transient for the toplevel window of `parent`
// (any widget inside it; NULL for no parent).
void orion_dialog_present(OrionDialog* self, GtkWidget* parent);

// Closes the dialog. Returns FALSE (and emits "close-attempt") if
// can-close is FALSE.
gboolean orion_dialog_close(OrionDialog* self);

// Closes the dialog even if can-close is FALSE.
void orion_dialog_force_close(OrionDialog* self);

void orion_dialog_set_can_close(OrionDialog* self, gboolean can_close);
gboolean orion_dialog_get_can_close(OrionDialog* self);

void orion_dialog_set_content_width(OrionDialog* self, int width);
void orion_dialog_set_content_height(OrionDialog* self, int height);

// The browser window a widget belongs to: its toplevel, or, when that
// toplevel is an OrionDialog, the window the dialog was presented from
// (following nested dialogs). NULL if there is none, including for a
// dialog that has not been presented yet.
GtkWindow* orion_dialog_get_host_window(GtkWidget* widget);

G_END_DECLS
