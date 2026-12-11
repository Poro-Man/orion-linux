#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"
#include "app.h"

#define MOVE_DOWNLOADS_TO_TRASH_DIALOG_TYPE (move_downloads_to_trash_dialog_get_type())

G_DECLARE_FINAL_TYPE(MoveDownloadsToTrashDialog, move_downloads_to_trash, MOVE_DOWNLOADS_TO_TRASH, DIALOG, OrionDialog)

enum class MoveDownloadsToTrashDialogResult{
    confirm,
    cancel,
};

OrionDialog* move_downloads_to_trash_dialog_new();