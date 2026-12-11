#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"
#include "app.h"

#define DOWNLOADS_DIALOG_TYPE (downloads_dialog_get_type())

G_DECLARE_FINAL_TYPE(DownloadsDialog, downloads_dialog, DOWNLOADS, DIALOG, OrionDialog)

OrionDialog* downloads_dialog_new();