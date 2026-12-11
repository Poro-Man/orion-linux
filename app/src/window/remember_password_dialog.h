#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"

#define REMEMBER_PASSWORD_DIALOG_TYPE (remember_password_dialog_get_type ())

G_DECLARE_FINAL_TYPE(RememberPasswordDialog, remember_password_dialog, REMEMBER_PASSWORD, DIALOG, OrionDialog)

struct RememberPasswordDialogArgs
{
    std::string url;
    std::string username;
    std::string password;
};

OrionDialog* remember_password_dialog_new(const RememberPasswordDialogArgs& args);