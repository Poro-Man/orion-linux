#pragma once

#include <gtk/gtk.h>
#include "widget/orion_dialog.h"
#include "../app.h"
#include "orion_webview_tabview_widgets/permission_handler.h"

#define PERMISSIONS_REQUEST_DIALOG_TYPE (permissions_request_dialog_get_type ())

G_DECLARE_FINAL_TYPE(PermissionsRequestDialog, permissions_request_dialog, PERMISSIONS_REQUEST, DIALOG, OrionDialog)

OrionDialog* permissions_request_dialog_new(PermissionHandler* handler, const std::string& website, std::shared_ptr<orion::gtk::GObjectPtr> request_ultra_ptr);