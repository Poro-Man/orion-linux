#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"
#include "app.h"
#include <string>

#define POPULAR_EXTENSIONS_DIALOG_TYPE (popular_extensions_dialog_get_type ())

G_DECLARE_FINAL_TYPE(PopularExtensionsDialog, popular_extensions_dialog, POPULAR_EXTENSIONS, DIALOG, OrionDialog)

OrionDialog* popular_extensions_dialog_new();