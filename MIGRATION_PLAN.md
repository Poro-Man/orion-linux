# Plan: finish Orion for Linux and move it from GNOME/libadwaita theming to KDE-style theming on any Wayland compositor

Status: draft, 2026-12-11. Built from a survey of the `3f041d9 Public release` tree.

## 1. Where the code stands

| Area | Finding |
| --- | --- |
| UI toolkit | GTK4 plus **libadwaita**. There are 555 UI source files, 102 Blueprint (`.blp`) files, and 259 files that use Adw. That adds up to about 1,770 Adw references. |
| Theme switching | Two call sites only. `app/src/app.cpp:1136` (`orion_app_update_theme`) uses `AdwStyleManager` to set light, dark or system. `orion_webview_tabview_widgets/error_page_helper.cpp:65` reads the Adw accent color for the internal HTML pages. |
| Custom CSS | `app/data/themes.css` (1,218 lines) loads at `GTK_STYLE_PROVIDER_PRIORITY_USER` in `main_window.cpp:4707`. It is written against Adwaita names such as `@window_bg_color`, `@view_bg_color`, `--accent-color`, `--accent-bg-color` and `--sidebar-bg-color`, and it hand-copies Adwaita button colors as `--adw-button-bg-color*`. |
| Custom accent | Not finished. In `customize_theme_popover.cpp`, the result of `gtk_color_dialog_choose_rgba` is thrown away. |
| Platform | There is no X11-only code. The app already uses portals (Documents, Secret). libsecret works with any Secret Service provider: KWallet 6, gnome-keyring or KeePassXC. |
| Tab strip | The tab bar is already custom (`header/tab_bar.blp`, ListView based). Only the model (`AdwTabView` / `AdwTabPage`) and `AdwTabOverview` come from Adw. |
| Feature gaps | See the README "Not implemented" list: autocomplete, printing, spell check, extension `scripting`/`webRequest`, store install and others. There are 519 TODO/FIXME markers in the UI layer. |

### Adw usage by weight (approximate reference counts)

| Adw API | Refs | Replacement |
| --- | --- | --- |
| `AdwDialog` (62 subclasses, about 220 `present`/`close` calls) | 411 | `OrionDialog`, a thin `GtkWindow` subclass (modal, transient-for, Esc closes) with the same `present` / `close` / `closed` API |
| `AdwTabView` / `AdwTabPage` / `AdwTabOverview` / `AdwTabBar` | about 280 | `OrionTabView` (a `GtkStack` plus a `GListModel` of `OrionTabPage` with title, icon, loading, pinned and attention properties). Tab overview becomes a `GtkGridView` or is dropped. |
| `AdwToggleGroup` / `AdwToggle` | 96 | `OrionToggleGroup`: linked `GtkToggleButton`s with the same `active` / `get_toggle` API |
| `AdwToolbarView` | 57 | Vertical `GtkBox` (top bars, content, bottom bars) |
| `AdwHeaderBar` | 35 | `GtkHeaderBar` |
| `AdwBin` / `AdwClamp` | 45 | Small `OrionBin` / `OrionClamp` widgets (each about 80 lines) |
| `AdwAlertDialog` | 13 | `OrionAlertDialog`, built on `OrionDialog` with a responses API |
| `AdwOverlaySplitView` / `AdwNavigationSplitView` | 13 | `GtkPaned` plus `GtkRevealer`, collapsing by breakpoint |
| `AdwViewStack` / `AdwViewSwitcher` / `AdwInlineViewSwitcher` | 17 | `GtkStack` / `GtkStackSwitcher` |
| `AdwPreferences*` | 8 | `GtkListBox` with the `boxed-list` style |
| `AdwWrapBox`, `AdwSplitButton`, `AdwButtonContent`, `AdwSpinner` | under 10 | `GtkFlowBox`, `GtkMenuButton` plus `GtkButton`, a `Box`(`Image`, `Label`), `GtkSpinner` |
| `AdwApplication` / `AdwApplicationWindow` | 9 | `GtkApplication` / `GtkApplicationWindow` |

## 2. Recommended approach

**Keep GTK4 and WebKitGTK. Remove libadwaita. Add a desktop-neutral theme service that takes its colors from the portal and from KDE's color scheme.**

Why:

- libadwaita forces its own stylesheet and ignores GTK themes, so with it the app always looks like GNOME. Plain GTK4 uses whatever GTK theme is active. On Plasma that is Breeze-GTK, which KDE already syncs with the Plasma color scheme.
- The `org.freedesktop.appearance` keys of the `org.freedesktop.portal.Settings` portal (`color-scheme`, `accent-color`, `contrast`, `reduced-motion`) work on every Wayland compositor that has a portal backend: KDE, GNOME, wlr, Hyprland and COSMIC. That makes theming independent of the compositor.
- A Qt6/Kirigami port was considered and rejected for now. Qt WebKit is dead, so the port would need WPE WebKit plus `WPEQtView` and a rewrite of the entire UI layer (about 280 C++ files and 102 layouts). It is a possible long-term direction, not a migration.

## 3. Phases

Each phase leaves the browser buildable and working. Shims go in while libadwaita is still linked; the dependency is dropped only at the end.

### Phase 0: Baseline (about 1 week)
1. Get both presets building on Arch/CachyOS: `linux-release` (UI only, fast iteration) and `linux-webkit-release`. Add an Arch dependency list to `Development.md`. Initialize submodules.
2. Add a CI job for the UI-only build. The only existing job is `.github/workflows/core-module.yml`.
3. Community-fork hygiene: pick a new app ID and name to replace `com.kagi.Orion` and the Orion branding, subject to a trademark check. Remove or hide the Kagi-only flows: `get_orion_plus_dialog` and the `kagi_service` calls (about 71 references).
4. Quick visual win while the rest is under way: on Plasma, kde-gtk-config writes `~/.config/gtk-4.0/gtk.css` and `colors.css` with Adwaita-named colors, and GTK loads them for every app, libadwaita ones included. Check that the overrides in `themes.css` don't cover them up, so Plasma colors already come through today.

### Phase 1: Theme service (about 1–2 weeks)
New module `app/src/platform/theme/`:

- `ThemeService` produces one `Palette` struct: window, view, header, sidebar and button background/foreground colors, accent, destructive, border, dark flag, contrast, font and decoration layout. It emits `changed`.
- Backends, in order of priority:
  1. **Portal**: `org.freedesktop.portal.Settings.ReadAll` and the `SettingChanged` signal, over GDBus.
  2. **KDE**: parse `~/.config/kdeglobals` (`[Colors:Window]`, `[Colors:View]`, `[Colors:Button]`, `[Colors:Header]`, `[Colors:Selection]`, `[General] AccentColor`) and watch it with `GFileMonitor`. This gives full Plasma colors, not just dark and accent, including on Hyprland or Sway when the user has set a KDE color scheme.
  3. **GtkSettings** (`gtk-application-prefer-dark-theme`, `gtk-theme-name`, `gtk-font-name`, `gtk-decoration-layout`), then built-in light and dark defaults.
- The Orion settings for light, dark, system and custom accent are applied on top of the backend values. Finish the custom accent color in `customize_theme_popover.cpp` and store it in a profile setting.
- Generate a CSS block of `:root`/`*` custom properties (`--orion-window-bg`, `--orion-accent`, and so on) and load it at `PRIORITY_APPLICATION`.
- Send the palette to the internal HTML pages: replace `get_accent_color_hex` in `error_page_helper.cpp` and give the reader and start pages the full palette.
- Replace both `AdwStyleManager` call sites with `ThemeService`.

### Phase 2: CSS rewrite (about 1 week)
- Rewrite `themes.css` so it uses only `--orion-*` variables. Drop the `@window_bg_color` / `@view_bg_color` and Adwaita `--accent-*` names, and the hand-copied `--adw-button-*` colors.
- Keep style classes that GTK4 themes provide (`flat`, `linked`, `suggested-action`, `destructive-action`, `navigation-sidebar`, `boxed-list`). Breeze-GTK and Adwaita-GTK both support them.
- Test against Breeze, Breeze Dark, Adwaita (plain GTK4 default) and one third-party theme.

### Phase 3: Remove libadwaita (about 4–6 weeks, the bulk of the work)
Work in this order, with one PR per widget family. Each shim keeps the Adw method names in an `orion_` namespace so the edits are mostly mechanical (`sed` plus a review):

1. `OrionDialog` and `OrionAlertDialog`. These cover 62 dialogs and about 430 references. Do 5 dialogs by hand first, then script the rest. Update `NewDialog.md`.
2. `OrionBin`, `OrionClamp`, `OrionToggleGroup`, plus mapping `ToolbarView`, `HeaderBar`, `ViewStack` and `Preferences*` to GTK widgets.
3. `OrionTabView` / `OrionTabPage`. The tab bar UI is already custom, so the work is the model, selection, pinning, reorder and close-confirm (`close_page_finish`). Replace `AdwTabOverview`.
4. `MainWindow` (`main_window.blp`): `ApplicationWindow` → `GtkApplicationWindow`, and the split views → `OrionSplitView`.
5. Remove `using Adw 1;` from all 102 `.blp` files, and remove `libadwaita-1` from `app/CMakeLists.txt`, `Manifest.cmake` and the flatpak manifest. Delete the `.compat.blp` fallback layouts that only existed for older libadwaita.
6. Add a `grep` check to CI so that `adw_` and `Adw` cannot come back.

### Phase 4: Desktop integration that works on any compositor (about 1–2 weeks)
- **Decorations:** GTK4 has no xdg-decoration SSD support, so the app keeps CSD. Follow `gtk-decoration-layout` from the portal or GtkSettings (KDE and others write it) for button order and visibility. Let the header bar take its colors from the palette's header colors.
- **Icons:** keep the bundled `scalable/actions` set as a fallback, but look names up in the system icon theme first (Breeze, Papirus) when one is present, and make sure symbolic recoloring uses palette colors.
- **Fonts and scaling:** use the portal or GtkSettings font. Check fractional scaling (`wp_fractional_scale_v1`) on KWin, Hyprland and niri.
- **Portals:** file chooser (`GtkFileDialog` → KDE dialog on Plasma), OpenURI, notifications (and use them for extension `notifications`), ScreenCast/PipeWire for WebRTC, and a "set as default browser" action.
- **Secrets:** add a clear error and recovery UI when no Secret Service provider is running. This is common on bare Sway or Hyprland.
- **Flatpak:** GTK4 has no theme-extension mechanism, so do not depend on a host GTK theme. The palette layer carries the colors. Add read-only `xdg-config/kdeglobals` access to the sandbox, and optionally bundle Breeze-GTK. Keep the GNOME runtime (it ships GTK and WebKit dependencies) or move to `org.freedesktop.Platform`; the runtime does not affect theming any more.
- **Test matrix:** Plasma 6, Hyprland, Sway, niri, COSMIC and GNOME (regression). Use the matching xdg-desktop-portal backends, plus one run with no Settings portal to exercise the kdeglobals and default fallbacks.

### Phase 5: Finish the browser, in priority order
1. **Address bar autocomplete and suggestions.** The completion UI (`search_completion_model.cpp`) exists; connect it to history, bookmarks and the search engine suggest API.
2. **Printing** through `webkit_print_operation`; the dialog exists but produces no output.
3. **Spell check.** Enable WebKit's enchant spell checking and wire the disabled settings toggles.
4. **Automatic HTTPS upgrade.** The setting exists.
5. **Extensions:** `scripting` and content scripts first (they unblock most popular extensions), then `webRequest` (observe first, then block), `webNavigation` events, and `tabs`/`windows` query filters and events. The tracker is in `core_module/docs/webextensions_api_tracker/`.
6. **Extension install from store URLs** (download `.crx`/`.xpi`, then use the existing load-from-disk path).
7. **Persistent camera and microphone grants**, and web push.
8. Remove or hide the remaining stubs instead of shipping dead menu items: translation, screenshots, notes, macOS-only menu entries, the dev-tools submenu and the auto-update dialogs (packagers handle updates).

DRM/Widevine and cloud sync are out of scope; they depend on licensing or on a server.

## 4. Risks
- **Tab model rewrite.** Tab pinning, reorder and close-confirm semantics are spread across about 280 call sites. Mitigate by keeping the same method names and porting the tab logic tests first.
- **Dialog sizing.** `AdwDialog` adapts to the window size (it becomes a bottom sheet when narrow). `OrionDialog` should set default sizes and a minimum width per dialog instead.
- **Theme variance.** Plain GTK4 themes differ in quality. Treat Breeze and default GTK4 as supported, and others as best effort.
- **Upstream WebKitGTK.** It still depends on GTK, not on libadwaita, so removing Adw does not affect the engine.

## 5. Rough total
Phases 0–4, the theming migration: about 8–12 weeks for one developer. Phase 5 is open-ended; items 1–4 take about 3–4 weeks.
