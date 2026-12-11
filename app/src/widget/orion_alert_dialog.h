#pragma once

// OrionAlertDialog: libadwaita-free replacement for AdwAlertDialog.
//
// An OrionDialog with a heading, a body and a row of response buttons,
// with the parts of AdwAlertDialog's API Orion uses. Each button emits
// "response" with its id (detailed by the id) and closes the dialog.
// Closing the dialog any other way (Escape, the window manager) emits
// "response" with the close response, "close" unless set otherwise.

#include "widget/orion_dialog.h"

G_BEGIN_DECLS

typedef enum {
    ORION_RESPONSE_DEFAULT,
    ORION_RESPONSE_SUGGESTED,
    ORION_RESPONSE_DESTRUCTIVE,
} OrionResponseAppearance;

#define ORION_TYPE_ALERT_DIALOG (orion_alert_dialog_get_type())
G_DECLARE_FINAL_TYPE(OrionAlertDialog, orion_alert_dialog, ORION, ALERT_DIALOG, OrionDialog)

// heading and body may be NULL.
OrionDialog* orion_alert_dialog_new(const char* heading, const char* body);

void orion_alert_dialog_set_heading(OrionAlertDialog* self, const char* heading);
void orion_alert_dialog_format_heading(OrionAlertDialog* self, const char* format, ...) G_GNUC_PRINTF(2, 3);
void orion_alert_dialog_set_body(OrionAlertDialog* self, const char* body);
void orion_alert_dialog_format_body_markup(OrionAlertDialog* self, const char* format, ...) G_GNUC_PRINTF(2, 3);

// Labels may use an underline for the mnemonic ("_Yes").
void orion_alert_dialog_add_response(OrionAlertDialog* self, const char* id, const char* label);
// Pairs of id and label, ending with NULL.
void orion_alert_dialog_add_responses(OrionAlertDialog* self, const char* first_id, ...) G_GNUC_NULL_TERMINATED;
void orion_alert_dialog_set_response_appearance(OrionAlertDialog* self, const char* id, OrionResponseAppearance appearance);
void orion_alert_dialog_set_default_response(OrionAlertDialog* self, const char* id);
void orion_alert_dialog_set_close_response(OrionAlertDialog* self, const char* id);

G_END_DECLS
