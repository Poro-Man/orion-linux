#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"
#include <functional>
#include "../app.h"

#define PROFILE_DIALOG_TYPE (profile_dialog_get_type ())

G_DECLARE_FINAL_TYPE(ProfileDialog, profile_dialog, PROFILE, DIALOG, OrionDialog)

using ProfileDialogCreateDoneCb = std::function<void(orion::CreateProfileReply)>;

OrionDialog* profile_dialog_new_create(ProfileDialogCreateDoneCb done_cb = nullptr);
OrionDialog* profile_dialog_new_import(ProfileDialogCreateDoneCb done_cb = nullptr);
OrionDialog* profile_dialog_new_edit(orion::ProfileId id);
