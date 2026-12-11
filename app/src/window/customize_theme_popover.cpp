#include <gtk/gtk.h>
#include <glib/gi18n.h>
#include <common/src/log.h>
#include <core/settings.h>

#include <array>
#include <cstddef>
#include <string>

#include "app.h"
#include "customize_theme_popover.h"
#include "platform/theme/palette.h"
#include "util/ref_util.h"

// Swatches in the same order as kTintNames. The stored value is the name
// (see orion::theme::resolve_tint), "#rrggbb" for a custom color, or "" for none.
static constexpr std::array<const char*, 15> kTintNames{
    "blue", "purple", "pink", "red", "orange", "yellow", "green", "gray",
    "light-blue", "light-purple", "light-pink", "light-red", "light-orange", "light-yellow", "light-green",
};

struct _CustomizeThemePopover
{
    OrionDialog parent;

    std::array<GtkCheckButton*, kTintNames.size()> named_buttons;
    GtkCheckButton* custom_color_button;
    GtkCheckButton* no_color_button;

    orion::ProfileId profile_id;
    std::string* current;  // last saved value
    gboolean updating;     // set while syncing buttons from the setting
};

G_DEFINE_TYPE(CustomizeThemePopover, customize_theme_popover, ORION_TYPE_DIALOG)

static void
customize_theme_popover_save(CustomizeThemePopover* self, const std::string& value)
{
    *self->current = value;
    global_core_api->set_setting(self->profile_id, orion::settings::appearance::tabs_title_bar_tint, value,
        [](orion::SetSettingReply<std::string> reply){ VERIFY_LOG(reply.err); });
}

static void
customize_theme_popover_select(CustomizeThemePopover* self, const std::string& value)
{
    self->updating = TRUE;
    GtkCheckButton* target = self->no_color_button;
    if (orion::theme::parse_hex_rgb(value)) {
        target = self->custom_color_button;
    } else {
        for (size_t i = 0; i < kTintNames.size(); ++i) {
            if (value == kTintNames[i]) target = self->named_buttons[i];
        }
    }
    gtk_check_button_set_active(target, TRUE);
    self->updating = FALSE;
}

static void
on_named_button_toggled(GtkCheckButton* button, gpointer user_data)
{
    auto* self = CUSTOMIZE_THEME_POPOVER(user_data);
    if (self->updating || !gtk_check_button_get_active(button)) return;

    if (button == self->no_color_button) {
        customize_theme_popover_save(self, "");
        return;
    }
    for (size_t i = 0; i < kTintNames.size(); ++i) {
        if (button == self->named_buttons[i]) customize_theme_popover_save(self, kTintNames[i]);
    }
}

static void
on_color_chosen(GObject* source, GAsyncResult* result, gpointer user_data)
{
    auto* self = CUSTOMIZE_THEME_POPOVER(user_data);
    GError* error = nullptr;
    GdkRGBA* rgba = gtk_color_dialog_choose_rgba_finish(GTK_COLOR_DIALOG(source), result, &error);
    if (rgba) {
        const orion::theme::Rgb color{
            static_cast<uint8_t>(rgba->red * 255 + 0.5),
            static_cast<uint8_t>(rgba->green * 255 + 0.5),
            static_cast<uint8_t>(rgba->blue * 255 + 0.5),
        };
        gdk_rgba_free(rgba);
        customize_theme_popover_save(self, color.to_hex());
    } else {
        // Cancelled: go back to whatever was selected before.
        g_clear_error(&error);
        customize_theme_popover_select(self, *self->current);
    }
    g_object_unref(self);
}

static void
on_custom_color_button_toggled(GtkCheckButton* button, gpointer user_data)
{
    auto* self = CUSTOMIZE_THEME_POPOVER(user_data);
    if (self->updating || !gtk_check_button_get_active(button)) return;

    GtkColorDialog* color_dialog = gtk_color_dialog_new();
    gtk_color_dialog_set_with_alpha(color_dialog, FALSE);
    gtk_color_dialog_set_title(color_dialog, _("Tint Color"));

    GdkRGBA initial{0.15f, 0.28f, 0.87f, 1.0f};
    if (auto current = orion::theme::parse_hex_rgb(*self->current)) {
        initial = GdkRGBA{current->r / 255.0f, current->g / 255.0f, current->b / 255.0f, 1.0f};
    }

    GtkRoot* root = gtk_widget_get_root(GTK_WIDGET(self));
    gtk_color_dialog_choose_rgba(color_dialog, GTK_IS_WINDOW(root) ? GTK_WINDOW(root) : nullptr,
        &initial, nullptr, on_color_chosen, g_object_ref(self));
    g_object_unref(color_dialog);
}

OrionDialog*
customize_theme_popover_new(orion::ProfileId profile_id)
{
    auto* self = CUSTOMIZE_THEME_POPOVER(g_object_new(CUSTOMIZE_THEME_POPOVER_TYPE, NULL));
    self->profile_id = profile_id;

    global_core_api->get_setting(profile_id, orion::settings::appearance::tabs_title_bar_tint,
        [weak = orion::gtk::WeakRefWrapper(self)](orion::GetSettingReply<std::string> reply){
            VERIFY_LOG(reply.err);
            auto ref = weak.lock();
            if (!ref) return;
            auto* self = CUSTOMIZE_THEME_POPOVER(ref.get());
            *self->current = reply.value;
            customize_theme_popover_select(self, reply.value);
        });

    return ORION_DIALOG(self);
}

static void
customize_theme_popover_finalize(GObject* object)
{
    delete CUSTOMIZE_THEME_POPOVER(object)->current;
    G_OBJECT_CLASS(customize_theme_popover_parent_class)->finalize(object);
}

static void
customize_theme_popover_init(CustomizeThemePopover* self)
{
    self->current = new std::string();
    gtk_widget_init_template(GTK_WIDGET(self));

    for (GtkCheckButton* button : self->named_buttons) {
        g_signal_connect(button, "toggled", G_CALLBACK(on_named_button_toggled), self);
    }
    g_signal_connect(self->no_color_button, "toggled", G_CALLBACK(on_named_button_toggled), self);
}

static void
customize_theme_popover_class_init(CustomizeThemePopoverClass* klass)
{
    G_OBJECT_CLASS(klass)->finalize = customize_theme_popover_finalize;

    GtkWidgetClass* widget_class = GTK_WIDGET_CLASS(klass);
    gtk_widget_class_set_template_from_resource(widget_class, GRESOURCE_PREFIX "/src/window/customize_theme_popover.ui");

    for (size_t i = 0; i < kTintNames.size(); ++i) {
        // Template ids follow the swatch names: "light-blue" -> "light_blue_button".
        std::string id = std::string(kTintNames[i]) + "_button";
        for (char& c : id) if (c == '-') c = '_';
        gtk_widget_class_bind_template_child_full(widget_class, id.c_str(), FALSE,
            offsetof(CustomizeThemePopover, named_buttons) + i * sizeof(GtkCheckButton*));
    }
    gtk_widget_class_bind_template_child(widget_class, CustomizeThemePopover, custom_color_button);
    gtk_widget_class_bind_template_child(widget_class, CustomizeThemePopover, no_color_button);

    gtk_widget_class_bind_template_callback(widget_class, on_custom_color_button_toggled);
}
