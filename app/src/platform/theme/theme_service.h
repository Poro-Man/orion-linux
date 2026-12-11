#pragma once

// ThemeService: one place that decides the browser's colors.
//
// Inputs, highest priority first:
//   1. The user's choice in Settings > Appearance (light / dark / system)
//      and the header/sidebar tint from Customize Theme.
//   2. KDE's color scheme from ~/.config/kdeglobals (full palette), used on
//      Plasma and on any other compositor when its light/dark matches.
//   3. The org.freedesktop.appearance portal keys (color-scheme,
//      accent-color, contrast), which work on any Wayland compositor with a
//      portal backend.
//   4. GtkSettings, then built-in defaults.
//
// Output: a CSS provider on the default display with the --orion-* color
// variables (and libadwaita's, when a KDE palette is active), the
// libadwaita color scheme while libadwaita is still linked, and change
// notifications for code that needs colors outside CSS (internal pages).
//
// Environment override for testing: ORION_THEME_SOURCE=auto|kde|none.

#include "platform/theme/palette.h"

#include <functional>
#include <map>
#include <optional>
#include <string>

#include <gtk/gtk.h>

namespace orion::theme {

enum class UserScheme {
    system,
    light,
    dark,
};

class ThemeService {
public:
    using Listener = std::function<void(const Palette&)>;

    static ThemeService& get();

    // Installs the CSS provider and starts reading the portal and
    // kdeglobals. Call once, after GTK is initialized.
    void start();

    void set_user_scheme(UserScheme scheme);
    // Value of appearance.tabs_title_bar_tint; see resolve_tint().
    void set_tint(const std::string& tint);

    const Palette& palette() const { return m_palette; }

    // Returns an id for remove_listener(). Listeners run on the GTK main
    // thread after every palette change.
    int add_listener(Listener listener);
    void remove_listener(int id);

    ThemeService(const ThemeService&) = delete;
    ThemeService& operator=(const ThemeService&) = delete;

private:
    ThemeService() = default;

    void recompute();
    void apply();

    void load_kdeglobals();
    void watch_kdeglobals();
    void schedule_kdeglobals_reload();

    void connect_portal();
    void handle_portal_value(const char* key, GVariant* value);

    bool gtk_settings_prefer_dark() const;

    static void on_portal_setting_changed(GDBusConnection* connection, const char* sender, const char* path,
        const char* interface, const char* signal, GVariant* parameters, gpointer self);
    static void on_kdeglobals_changed(GFileMonitor* monitor, GFile* file, GFile* other, GFileMonitorEvent event, gpointer self);

    enum class SourceMode { automatic, kde, none };

    bool m_started = false;
    SourceMode m_source_mode = SourceMode::automatic;

    // User preferences.
    UserScheme m_user_scheme = UserScheme::system;
    std::string m_tint;

    // Portal state; empty when the portal does not report the key.
    std::optional<uint32_t> m_portal_color_scheme;  // 0 none, 1 dark, 2 light
    std::optional<Rgb> m_portal_accent;
    uint32_t m_portal_contrast = 0;                 // 1 = high contrast

    std::optional<Palette> m_kde_palette;

    Palette m_palette;
    std::string m_last_css;
    std::optional<bool> m_last_dark;

    GtkCssProvider* m_provider = nullptr;
    GDBusConnection* m_bus = nullptr;
    unsigned m_portal_signal_id = 0;
    GFileMonitor* m_kde_monitor = nullptr;
    unsigned m_kde_reload_source = 0;

    std::map<int, Listener> m_listeners;
    int m_next_listener_id = 1;
};

} // namespace orion::theme
