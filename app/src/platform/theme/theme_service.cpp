#include "platform/theme/theme_service.h"

#include <adwaita.h>
#include <common/src/log.h>

#include <cmath>
#include <cstring>

namespace orion::theme {

namespace {

constexpr const char* kPortalBus = "org.freedesktop.portal.Desktop";
constexpr const char* kPortalPath = "/org/freedesktop/portal/desktop";
constexpr const char* kPortalSettings = "org.freedesktop.portal.Settings";
constexpr const char* kAppearance = "org.freedesktop.appearance";

// Portal values arrive as "v", sometimes double-wrapped by older backends.
GVariant*
unbox(GVariant* value)
{
    GVariant* v = g_variant_ref(value);
    while (g_variant_is_of_type(v, G_VARIANT_TYPE_VARIANT)) {
        GVariant* inner = g_variant_get_variant(v);
        g_variant_unref(v);
        v = inner;
    }
    return v;
}

std::string
kdeglobals_path()
{
    gchar* path = g_build_filename(g_get_user_config_dir(), "kdeglobals", nullptr);
    std::string result(path);
    g_free(path);
    return result;
}

} // namespace

ThemeService&
ThemeService::get()
{
    static ThemeService instance;
    return instance;
}

void
ThemeService::start()
{
    if (m_started) return;
    m_started = true;

    if (const char* mode = g_getenv("ORION_THEME_SOURCE")) {
        if (g_strcmp0(mode, "kde") == 0) m_source_mode = SourceMode::kde;
        else if (g_strcmp0(mode, "none") == 0) m_source_mode = SourceMode::none;
    }

    GdkDisplay* display = gdk_display_get_default();
    if (!display) {
        orion::log_error("ThemeService: no default display");
        return;
    }

    // APPLICATION priority: above libadwaita and GTK themes (THEME), below the
    // user's own ~/.config/gtk-4.0/gtk.css (USER), so personal overrides win.
    m_provider = gtk_css_provider_new();
    gtk_style_context_add_provider_for_display(display, GTK_STYLE_PROVIDER(m_provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);

    if (m_source_mode != SourceMode::none) {
        load_kdeglobals();
        watch_kdeglobals();
    }

    g_signal_connect_swapped(gtk_settings_get_default(), "notify::gtk-application-prefer-dark-theme",
        G_CALLBACK(+[](ThemeService* self) { self->recompute(); }), this);

    connect_portal();
    recompute();
}

void
ThemeService::set_user_scheme(UserScheme scheme)
{
    if (scheme == m_user_scheme) return;
    m_user_scheme = scheme;
    if (m_started) recompute();
}

void
ThemeService::set_tint(const std::string& tint)
{
    if (tint == m_tint) return;
    m_tint = tint;
    if (m_started) recompute();
}

int
ThemeService::add_listener(Listener listener)
{
    const int id = m_next_listener_id++;
    m_listeners.emplace(id, std::move(listener));
    return id;
}

void
ThemeService::remove_listener(int id)
{
    m_listeners.erase(id);
}

bool
ThemeService::gtk_settings_prefer_dark() const
{
    GtkSettings* settings = gtk_settings_get_default();
    if (!settings) return false;
    gboolean prefer_dark = FALSE;
    gchar* theme_name = nullptr;
    g_object_get(settings,
        "gtk-application-prefer-dark-theme", &prefer_dark,
        "gtk-theme-name", &theme_name,
        nullptr);
    const bool dark_name = theme_name && (g_str_has_suffix(theme_name, "-dark") || g_str_has_suffix(theme_name, ":dark")
        || g_str_has_suffix(theme_name, "-Dark"));
    g_free(theme_name);
    return prefer_dark || dark_name;
}

void
ThemeService::recompute()
{
    // What light/dark does the user or the system ask for, before KDE?
    std::optional<bool> wanted_dark;
    if (m_user_scheme == UserScheme::light) wanted_dark = false;
    else if (m_user_scheme == UserScheme::dark) wanted_dark = true;
    else if (m_portal_color_scheme == 1u) wanted_dark = true;
    else if (m_portal_color_scheme == 2u) wanted_dark = false;

    bool use_kde = false;
    if (m_kde_palette && m_source_mode != SourceMode::none) {
        const bool matches = !wanted_dark || *wanted_dark == m_kde_palette->is_dark;
        if (m_source_mode == SourceMode::kde) {
            // Forced: follow KDE unless the user explicitly picked the other variant.
            use_kde = m_user_scheme == UserScheme::system || matches;
        } else {
            // Automatic: use the scheme whenever it agrees with the light/dark
            // the user or system asks for. On Plasma the portal follows the
            // scheme, so this always holds there; on other compositors a
            // leftover kdeglobals of the wrong variant is ignored.
            use_kde = matches;
        }
    }

    Palette p;
    if (use_kde) {
        p = *m_kde_palette;
    } else {
        p.source = Source::defaults;
        p.is_dark = wanted_dark.value_or(gtk_settings_prefer_dark());
        p.accent_bg = m_portal_accent.value_or(default_accent());
        p.accent_fg = accent_fg_for(p.accent_bg);
    }
    p.high_contrast = m_portal_contrast == 1;

    if (auto tint = resolve_tint(m_tint)) {
        p.tint = tint->first;
        p.tint_amount = tint->second;
    }

    m_palette = p;
    apply();
}

void
ThemeService::apply()
{
    if (!m_last_dark || *m_last_dark != m_palette.is_dark) {
        m_last_dark = m_palette.is_dark;
        // Force, not "prefer": the palette already resolved user and system choices.
        adw_style_manager_set_color_scheme(adw_style_manager_get_default(),
            m_palette.is_dark ? ADW_COLOR_SCHEME_FORCE_DARK : ADW_COLOR_SCHEME_FORCE_LIGHT);
    }

    std::string css = palette_to_css(m_palette);
    if (m_provider && css != m_last_css) {
        gtk_css_provider_load_from_string(m_provider, css.c_str());
        m_last_css = std::move(css);
        orion::log_info("ThemeService: source=%s dark=%d accent=%s tint=%s",
            m_palette.source == Source::kde ? "kde" : "defaults", m_palette.is_dark,
            m_palette.accent_bg.to_hex().c_str(), m_palette.tint ? m_palette.tint->to_hex().c_str() : "none");
    }

    // Copy: a listener may add or remove listeners.
    auto listeners = m_listeners;
    for (auto& [id, listener] : listeners) listener(m_palette);
}

// ---- kdeglobals ----------------------------------------------------------

void
ThemeService::load_kdeglobals()
{
    gchar* contents = nullptr;
    gsize length = 0;
    std::optional<Palette> palette;
    if (g_file_get_contents(kdeglobals_path().c_str(), &contents, &length, nullptr)) {
        palette = palette_from_kdeglobals(parse_ini(std::string_view(contents, length)));
        g_free(contents);
    }
    m_kde_palette = palette;
}

void
ThemeService::watch_kdeglobals()
{
    GFile* file = g_file_new_for_path(kdeglobals_path().c_str());
    GError* error = nullptr;
    // KDE saves by writing a temp file and renaming it over the original;
    // a file monitor watches the parent directory, so renames are reported.
    m_kde_monitor = g_file_monitor_file(file, G_FILE_MONITOR_WATCH_MOVES, nullptr, &error);
    g_object_unref(file);
    if (!m_kde_monitor) {
        orion::log_error("ThemeService: cannot watch kdeglobals: %s", error ? error->message : "unknown");
        g_clear_error(&error);
        return;
    }
    g_signal_connect(m_kde_monitor, "changed", G_CALLBACK(on_kdeglobals_changed), this);
}

void
ThemeService::on_kdeglobals_changed(GFileMonitor*, GFile*, GFile*, GFileMonitorEvent event, gpointer user_data)
{
    switch (event) {
        case G_FILE_MONITOR_EVENT_CHANGES_DONE_HINT:
        case G_FILE_MONITOR_EVENT_CREATED:
        case G_FILE_MONITOR_EVENT_DELETED:
        case G_FILE_MONITOR_EVENT_MOVED_IN:
        case G_FILE_MONITOR_EVENT_MOVED_OUT:
        case G_FILE_MONITOR_EVENT_RENAMED:
            static_cast<ThemeService*>(user_data)->schedule_kdeglobals_reload();
            break;
        default:
            break;
    }
}

void
ThemeService::schedule_kdeglobals_reload()
{
    // KDE often writes several times in a row when the scheme changes.
    if (m_kde_reload_source) return;
    m_kde_reload_source = g_timeout_add_once(250, +[](gpointer user_data) {
        auto* self = static_cast<ThemeService*>(user_data);
        self->m_kde_reload_source = 0;
        self->load_kdeglobals();
        self->recompute();
    }, this);
}

// ---- portal --------------------------------------------------------------

void
ThemeService::connect_portal()
{
    GError* error = nullptr;
    m_bus = g_bus_get_sync(G_BUS_TYPE_SESSION, nullptr, &error);
    if (!m_bus) {
        orion::log_error("ThemeService: no session bus: %s", error ? error->message : "unknown");
        g_clear_error(&error);
        return;
    }

    m_portal_signal_id = g_dbus_connection_signal_subscribe(m_bus,
        kPortalBus, kPortalSettings, "SettingChanged", kPortalPath, kAppearance,
        G_DBUS_SIGNAL_FLAGS_NONE, on_portal_setting_changed, this, nullptr);

    // Read the initial values synchronously, so the first window is painted
    // with the right light/dark instead of flashing. Short timeout: without a
    // portal we fall back to kdeglobals / GtkSettings / defaults.
    const char* namespaces[] = {kAppearance, nullptr};
    GVariant* reply = g_dbus_connection_call_sync(m_bus, kPortalBus, kPortalPath, kPortalSettings, "ReadAll",
        g_variant_new("(^as)", namespaces), G_VARIANT_TYPE("(a{sa{sv}})"),
        G_DBUS_CALL_FLAGS_NONE, 500, nullptr, &error);
    if (!reply) {
        orion::log_info("ThemeService: settings portal unavailable: %s", error ? error->message : "unknown");
        g_clear_error(&error);
        return;
    }

    GVariant* all = g_variant_get_child_value(reply, 0);
    if (GVariant* appearance = g_variant_lookup_value(all, kAppearance, G_VARIANT_TYPE("a{sv}"))) {
        GVariantIter iter;
        const char* key = nullptr;
        GVariant* value = nullptr;
        g_variant_iter_init(&iter, appearance);
        while (g_variant_iter_loop(&iter, "{&sv}", &key, &value)) {
            handle_portal_value(key, value);
        }
        g_variant_unref(appearance);
    }
    g_variant_unref(all);
    g_variant_unref(reply);
}

void
ThemeService::on_portal_setting_changed(GDBusConnection*, const char*, const char*, const char*, const char*,
    GVariant* parameters, gpointer user_data)
{
    auto* self = static_cast<ThemeService*>(user_data);
    const char* ns = nullptr;
    const char* key = nullptr;
    GVariant* value = nullptr;
    g_variant_get(parameters, "(&s&sv)", &ns, &key, &value);
    if (g_strcmp0(ns, kAppearance) == 0) {
        self->handle_portal_value(key, value);
        self->recompute();
    }
    g_variant_unref(value);
}

void
ThemeService::handle_portal_value(const char* key, GVariant* boxed)
{
    GVariant* value = unbox(boxed);

    if (g_strcmp0(key, "color-scheme") == 0 && g_variant_is_of_type(value, G_VARIANT_TYPE_UINT32)) {
        m_portal_color_scheme = g_variant_get_uint32(value);
    } else if (g_strcmp0(key, "contrast") == 0 && g_variant_is_of_type(value, G_VARIANT_TYPE_UINT32)) {
        m_portal_contrast = g_variant_get_uint32(value);
    } else if (g_strcmp0(key, "accent-color") == 0 && g_variant_is_of_type(value, G_VARIANT_TYPE("(ddd)"))) {
        double r = 0, g = 0, b = 0;
        g_variant_get(value, "(ddd)", &r, &g, &b);
        // Out-of-range values mean "no accent set".
        if (r >= 0 && r <= 1 && g >= 0 && g <= 1 && b >= 0 && b <= 1) {
            m_portal_accent = Rgb{static_cast<uint8_t>(std::lround(r * 255)), static_cast<uint8_t>(std::lround(g * 255)),
                static_cast<uint8_t>(std::lround(b * 255))};
        } else {
            m_portal_accent.reset();
        }
    }

    g_variant_unref(value);
}

} // namespace orion::theme
