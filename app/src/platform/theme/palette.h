#pragma once

// Desktop-neutral color palette for the browser UI.
//
// A Palette is filled from KDE's color scheme (kdeglobals), from the
// org.freedesktop.appearance portal keys, or from built-in defaults, and is
// turned into a CSS block by palette_to_css(). Nothing in this file depends
// on GTK or libadwaita, so it can be unit tested on its own.

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <string_view>

namespace orion::theme {

struct Rgb {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;

    bool operator==(const Rgb&) const = default;

    // Relative luminance (sRGB, WCAG 2.x), 0..1.
    double luminance() const;
    bool is_dark() const { return luminance() < 0.25; }

    std::string to_hex() const;  // "#rrggbb"
};

// "r,g,b" (KDE) -> Rgb.
std::optional<Rgb> parse_kde_rgb(std::string_view text);
// "#rrggbb" -> Rgb.
std::optional<Rgb> parse_hex_rgb(std::string_view text);

// Linear mix in sRGB: amount=0 gives a, amount=1 gives b.
Rgb mix(Rgb a, Rgb b, double amount);

enum class Source {
    defaults,  // no system palette; the GTK/libadwaita theme draws colors
    kde,       // full palette from a KDE color scheme
};

struct Palette {
    Source source = Source::defaults;
    bool is_dark = false;
    bool high_contrast = false;

    // Only meaningful when source == Source::kde.
    Rgb window_bg, window_fg;
    Rgb view_bg, view_fg;
    Rgb header_bg, header_fg;
    Rgb header_inactive_bg;
    Rgb button_bg, button_fg;
    Rgb tooltip_bg, tooltip_fg;
    Rgb destructive;

    // Always set: from KDE, the portal, or the default.
    Rgb accent_bg;
    Rgb accent_fg;

    // Optional tint of the header bar and sidebar (Settings > Appearance >
    // Customize Theme). Mixed over the base color at tint_amount.
    std::optional<Rgb> tint;
    double tint_amount = 0.0;
};

// Section -> key -> value. Section names are kept verbatim, including
// KDE's nested form such as "Colors:Header][Inactive".
using IniData = std::map<std::string, std::map<std::string, std::string>>;

// Lenient INI reader for KDE config files: ignores comments, blank lines,
// KDE key modifiers ("Key[$e]") and lines it does not understand.
IniData parse_ini(std::string_view text);

// Fills the KDE fields of a palette from kdeglobals contents. Returns
// nothing when the file has no usable [Colors:Window] / [Colors:View].
std::optional<Palette> palette_from_kdeglobals(const IniData& ini);

// Built-in accent used when neither KDE nor the portal gives one
// (libadwaita's default blue).
Rgb default_accent();

// Readable foreground for a given accent background.
Rgb accent_fg_for(Rgb accent_bg);

// Tint names stored in the appearance.tabs_title_bar_tint setting:
// "blue", "light-blue", ... or "#rrggbb" for a custom color, "" for none.
// Returns the color and the mix amount.
std::optional<std::pair<Rgb, double>> resolve_tint(std::string_view setting);

// CSS for a GtkCssProvider. Always defines the --orion-* variables. With a
// KDE palette it also overrides libadwaita's color variables so the whole
// UI follows the KDE scheme while libadwaita is still linked.
std::string palette_to_css(const Palette& palette);

} // namespace orion::theme
