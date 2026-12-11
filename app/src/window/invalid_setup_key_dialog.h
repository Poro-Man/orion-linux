#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"
#include "../app.h"

#define INVALID_SETUP_KEY_DIALOG_TYPE (invalid_setup_key_dialog_get_type ())

G_DECLARE_FINAL_TYPE(InvalidSetupKeyDialog, invalid_setup_key_dialog, INVALID_SETUP_KEY, DIALOG, OrionDialog)

OrionDialog* invalid_setup_key_dialog_new();