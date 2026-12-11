#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"

#define UPDATE_PASSWORD_DIALOG_TYPE (update_password_dialog_get_type ())

G_DECLARE_FINAL_TYPE(UpdatePasswordDialog, update_password_dialog, UPDATE_PASSWORD, DIALOG, OrionDialog)

struct UpdatePasswordDialogArgs
{
    orion::PasswordItemId password_item_id;
    std::string url;
    std::string username;
    std::string new_password;
};

OrionDialog* update_password_dialog_new(const UpdatePasswordDialogArgs& args);