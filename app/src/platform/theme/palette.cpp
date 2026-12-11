#include "palette.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <format>

namespace orion::theme {

namespace {

std::string_view
trim(std::string_view s)
{
    const auto is_space = [](char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; };
    while (!s.empty() && is_space(s.front())) s.remove_prefix(1);
    while (!s.empty() && is_space(s.back())) s.remove_suffix(1);
    return s;
}

double
channel_to_linear(uint8_t c)
{
    const double v = c / 255.0;
    return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
}

std::optional<Rgb>
lookup(const IniData& ini, const std::string& section, const std::string& key)
{
    const auto sec = ini.find(section);
    if (sec == ini.end()) return std::nullopt;
    const auto val = sec->second.find(key);
    if (val == sec->second.end()) return std::nullopt;
    return parse_kde_rgb(val->second);
}

std::string
css(Rgb c)
{
    return c.to_hex();
}

} // namespace

double
Rgb::luminance() const
{
    return 0.2126 * channel_to_linear(r) + 0.7152 * channel_to_linear(g) + 0.0722 * channel_to_linear(b);
}

std::string
Rgb::to_hex() const
{
    return std::format("#{:02x}{:02x}{:02x}", r, g, b);
}

std::optional<Rgb>
parse_kde_rgb(std::string_view text)
{
    std::array<int, 4> parts{};
    size_t count = 0;
    text = trim(text);
    while (!text.empty()) {
        if (count == parts.size()) return std::nullopt;
        const size_t comma = text.find(',');
        std::string_view item = trim(text.substr(0, comma));
        int value = 0;
        const auto [ptr, ec] = std::from_chars(item.data(), item.data() + item.size(), value);
        if (ec != std::errc{} || ptr != item.data() + item.size() || value < 0 || value > 255) {
            return std::nullopt;
        }
        parts[count++] = value;
        if (comma == std::string_view::npos) break;
        text.remove_prefix(comma + 1);
    }
    // KDE writes "r,g,b" and occasionally "r,g,b,a"; alpha is ignored.
    if (count != 3 && count != 4) return std::nullopt;
    return Rgb{static_cast<uint8_t>(parts[0]), static_cast<uint8_t>(parts[1]), static_cast<uint8_t>(parts[2])};
}

std::optional<Rgb>
parse_hex_rgb(std::string_view text)
{
    text = trim(text);
    if (text.size() != 7 || text[0] != '#') return std::nullopt;
    unsigned value = 0;
    const auto [ptr, ec] = std::from_chars(text.data() + 1, text.data() + 7, value, 16);
    if (ec != std::errc{} || ptr != text.data() + 7) return std::nullopt;
    return Rgb{static_cast<uint8_t>(value >> 16), static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value)};
}

Rgb
mix(Rgb a, Rgb b, double amount)
{
    amount = std::clamp(amount, 0.0, 1.0);
    const auto m = [amount](uint8_t x, uint8_t y) {
        return static_cast<uint8_t>(std::lround(x + (y - x) * amount));
    };
    return Rgb{m(a.r, b.r), m(a.g, b.g), m(a.b, b.b)};
}

IniData
parse_ini(std::string_view text)
{
    IniData data;
    std::string section;
    while (!text.empty()) {
        const size_t nl = text.find('\n');
        std::string_view line = trim(text.substr(0, nl));
        text.remove_prefix(nl == std::string_view::npos ? text.size() : nl + 1);

        if (line.empty() || line.front() == '#' || line.front() == ';') continue;

        if (line.front() == '[') {
            const size_t close = line.rfind(']');
            if (close == std::string_view::npos || close == 0) continue;
            section = std::string(line.substr(1, close - 1));
            continue;
        }

        const size_t eq = line.find('=');
        if (eq == std::string_view::npos || section.empty()) continue;
        std::string_view key = trim(line.substr(0, eq));
        // Drop KDE modifiers such as "Key[$e]" or "Key[$i]".
        if (const size_t mod = key.find("[$"); mod != std::string_view::npos) {
            key = trim(key.substr(0, mod));
        }
        if (key.empty()) continue;
        data[section][std::string(key)] = std::string(trim(line.substr(eq + 1)));
    }
    return data;
}

Rgb
default_accent()
{
    return Rgb{0x35, 0x84, 0xe4};
}

Rgb
accent_fg_for(Rgb accent_bg)
{
    // White text unless the accent is light enough for black to read better.
    const double l = accent_bg.luminance();
    const double contrast_white = 1.05 / (l + 0.05);
    const double contrast_black = (l + 0.05) / 0.05;
    return contrast_white >= contrast_black ? Rgb{255, 255, 255} : Rgb{0, 0, 0};
}

std::optional<Palette>
palette_from_kdeglobals(const IniData& ini)
{
    const auto window_bg = lookup(ini, "Colors:Window", "BackgroundNormal");
    const auto window_fg = lookup(ini, "Colors:Window", "ForegroundNormal");
    const auto view_bg = lookup(ini, "Colors:View", "BackgroundNormal");
    const auto view_fg = lookup(ini, "Colors:View", "ForegroundNormal");
    if (!window_bg || !window_fg || !view_bg || !view_fg) return std::nullopt;

    Palette p;
    p.source = Source::kde;
    p.window_bg = *window_bg;
    p.window_fg = *window_fg;
    p.view_bg = *view_bg;
    p.view_fg = *view_fg;
    p.is_dark = window_bg->is_dark();

    // [Colors:Header] exists since Plasma 5.25; older schemes fall back to Window.
    p.header_bg = lookup(ini, "Colors:Header", "BackgroundNormal").value_or(p.window_bg);
    p.header_fg = lookup(ini, "Colors:Header", "ForegroundNormal").value_or(p.window_fg);
    p.header_inactive_bg = lookup(ini, "Colors:Header][Inactive", "BackgroundNormal").value_or(p.header_bg);

    p.button_bg = lookup(ini, "Colors:Button", "BackgroundNormal").value_or(mix(p.window_bg, p.window_fg, 0.1));
    p.button_fg = lookup(ini, "Colors:Button", "ForegroundNormal").value_or(p.window_fg);
    p.tooltip_bg = lookup(ini, "Colors:Tooltip", "BackgroundNormal").value_or(p.view_bg);
    p.tooltip_fg = lookup(ini, "Colors:Tooltip", "ForegroundNormal").value_or(p.view_fg);
    p.destructive = lookup(ini, "Colors:View", "ForegroundNegative").value_or(Rgb{0xda, 0x44, 0x53});

    // Plasma 5.25+ stores a user-picked accent in [General] AccentColor; the
    // scheme's own accent is the selection color.
    const auto general_accent = lookup(ini, "General", "AccentColor");
    const auto selection_bg = lookup(ini, "Colors:Selection", "BackgroundNormal");
    const auto selection_fg = lookup(ini, "Colors:Selection", "ForegroundNormal");
    p.accent_bg = general_accent.value_or(selection_bg.value_or(default_accent()));
    p.accent_fg = (!general_accent && selection_fg) ? *selection_fg : accent_fg_for(p.accent_bg);

    return p;
}

std::optional<std::pair<Rgb, double>>
resolve_tint(std::string_view setting)
{
    setting = trim(setting);
    if (setting.empty() || setting == "none") return std::nullopt;

    if (auto custom = parse_hex_rgb(setting)) return std::pair{*custom, 0.25};

    struct Named { std::string_view name; Rgb color; };
    // Same colors as the swatches in the Customize Theme dialog (themes.css).
    static constexpr std::array<Named, 8> named{{
        {"blue",   {38, 72, 222}},
        {"purple", {135, 26, 214}},
        {"pink",   {255, 117, 204}},
        {"red",    {255, 64, 64}},
        {"orange", {255, 144, 50}},
        {"yellow", {255, 227, 64}},
        {"green",  {89, 194, 20}},
        {"gray",   {133, 133, 133}},
    }};

    double amount = 0.25;
    if (setting.starts_with("light-")) {
        setting.remove_prefix(6);
        amount = 0.12;
    }
    for (const auto& n : named) {
        if (n.name == setting) return std::pair{n.color, amount};
    }
    return std::nullopt;
}

std::string
palette_to_css(const Palette& p)
{
    std::string out;
    out.reserve(2048);
    out += "/* Generated by orion::theme::ThemeService. */\n:root {\n";
    const auto var = [&out](std::string_view name, const std::string& value) {
        out += std::format("  {}: {};\n", name, value);
    };
    const auto tint_mix = [&p](const std::string& base) {
        if (!p.tint) return base;
        return std::format("color-mix(in srgb, {} {}%, {})",
            p.tint->to_hex(), static_cast<int>(std::lround(p.tint_amount * 100)), base);
    };

    if (p.source == Source::kde) {
        const Rgb header = p.tint ? mix(p.header_bg, *p.tint, p.tint_amount) : p.header_bg;
        const Rgb header_inactive = p.tint ? mix(p.header_inactive_bg, *p.tint, p.tint_amount) : p.header_inactive_bg;
        const Rgb sidebar = p.tint ? mix(p.window_bg, *p.tint, p.tint_amount) : p.window_bg;

        // Stable names for Orion's own stylesheet.
        var("--orion-window-bg", css(p.window_bg));
        var("--orion-window-fg", css(p.window_fg));
        var("--orion-view-bg", css(p.view_bg));
        var("--orion-view-fg", css(p.view_fg));
        var("--orion-header-bg", css(header));
        var("--orion-header-fg", css(p.header_fg));
        var("--orion-sidebar-bg", css(sidebar));
        var("--orion-sidebar-fg", css(p.window_fg));
        var("--orion-button-bg", css(p.button_bg));
        var("--orion-button-fg", css(p.button_fg));
        var("--orion-button-hover-bg", css(mix(p.button_bg, p.button_fg, 0.08)));
        var("--orion-button-pressed-bg", css(mix(p.button_bg, p.button_fg, 0.16)));
        var("--orion-toggle-active-bg", css(p.is_dark ? mix(p.view_bg, p.view_fg, 0.15) : p.view_bg));
        var("--orion-toggle-active-fg", css(p.view_fg));
        var("--orion-accent", css(p.accent_bg));
        var("--orion-accent-bg", css(p.accent_bg));
        var("--orion-accent-fg", css(p.accent_fg));
        var("--orion-border", std::format("color-mix(in srgb, {} 15%, transparent)", css(p.window_fg)));
        var("--orion-sidebar-border", std::format("color-mix(in srgb, {} 10%, transparent)", css(p.window_fg)));
        var("--orion-destructive", css(p.destructive));

        // libadwaita's variables, so Adw widgets follow the KDE scheme until
        // libadwaita is removed (MIGRATION_PLAN.md phase 3).
        var("--window-bg-color", css(p.window_bg));
        var("--window-fg-color", css(p.window_fg));
        var("--view-bg-color", css(p.view_bg));
        var("--view-fg-color", css(p.view_fg));
        var("--headerbar-bg-color", css(header));
        var("--headerbar-fg-color", css(p.header_fg));
        var("--headerbar-backdrop-color", css(header_inactive));
        var("--sidebar-bg-color", css(sidebar));
        var("--sidebar-fg-color", css(p.window_fg));
        var("--sidebar-backdrop-color", css(sidebar));
        var("--secondary-sidebar-bg-color", css(sidebar));
        var("--secondary-sidebar-fg-color", css(p.window_fg));
        var("--secondary-sidebar-backdrop-color", css(sidebar));
        var("--card-bg-color", css(p.view_bg));
        var("--card-fg-color", css(p.view_fg));
        var("--thumbnail-bg-color", css(p.view_bg));
        var("--thumbnail-fg-color", css(p.view_fg));
        var("--dialog-bg-color", css(p.window_bg));
        var("--dialog-fg-color", css(p.window_fg));
        var("--popover-bg-color", css(p.window_bg));
        var("--popover-fg-color", css(p.window_fg));
        var("--accent-bg-color", css(p.accent_bg));
        var("--accent-fg-color", css(p.accent_fg));
        var("--accent-color", css(p.accent_bg));
        var("--destructive-bg-color", css(p.destructive));
        var("--destructive-fg-color", css(accent_fg_for(p.destructive)));
        var("--destructive-color", css(p.destructive));
    } else {
        // No system palette: point Orion's names at whatever the active
        // theme provides, and only apply the tint.
        var("--orion-window-bg", "var(--window-bg-color)");
        var("--orion-window-fg", "var(--window-fg-color)");
        var("--orion-view-bg", "var(--view-bg-color)");
        var("--orion-view-fg", "var(--view-fg-color)");
        // These already include the tint (overridden below).
        var("--orion-header-bg", "var(--headerbar-bg-color)");
        var("--orion-header-fg", "var(--headerbar-fg-color)");
        var("--orion-sidebar-bg", "var(--sidebar-bg-color)");
        var("--orion-sidebar-fg", "var(--sidebar-fg-color)");
        // Close to libadwaita's own button colors (these were hand-copied
        // into themes.css as --adw-button-* before).
        var("--orion-button-bg", "color-mix(in srgb, var(--window-bg-color) 90%, var(--window-fg-color) 10%)");
        var("--orion-button-fg", "var(--window-fg-color)");
        var("--orion-button-hover-bg", "color-mix(in srgb, var(--window-bg-color) 82%, var(--window-fg-color) 18%)");
        var("--orion-button-pressed-bg", "color-mix(in srgb, var(--window-bg-color) 75%, var(--window-fg-color) 25%)");
        var("--orion-toggle-active-bg", "var(--active-toggle-bg-color)");
        var("--orion-toggle-active-fg", "var(--active-toggle-fg-color)");
        var("--orion-accent", "var(--accent-color)");
        var("--orion-accent-bg", "var(--accent-bg-color)");
        var("--orion-accent-fg", "var(--accent-fg-color)");
        var("--orion-border", "var(--border-color)");
        var("--orion-sidebar-border", "var(--sidebar-border-color)");
        var("--orion-destructive", "var(--destructive-bg-color)");

        if (p.tint) {
            // A variable cannot refer to itself, so tint from the window color.
            var("--headerbar-bg-color", tint_mix("var(--window-bg-color)"));
            var("--headerbar-backdrop-color", tint_mix("var(--window-bg-color)"));
            var("--sidebar-bg-color", tint_mix("var(--window-bg-color)"));
            var("--sidebar-backdrop-color", tint_mix("var(--window-bg-color)"));
        }
    }

    out += "}\n";
    return out;
}

} // namespace orion::theme
