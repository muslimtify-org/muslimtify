---
title: dial-gui
date: 2026-11-30
status: approved
---

# dial-gui: Design

## Problem

The `muslimtify-gui` branch has an early ccompose window (a header, a toggle and a prayer card) with no structure for growth and no way to change settings. The chosen "Dial" design (FigCraft pages "Muslimtify | Dial" and "Muslimtify | Dial, sky variants", Earth & Moon variant) needs a real application: three screens, every command line feature reachable from the window, a light and a dark theme from one set of color tokens, and an animated sky dial drawn by a fragment shader. ccompose has no text input, which the location, reminder, offset, date and adhan path controls need.

## Goals

1. **G1 Build and tests.** In the worktree, `cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DFETCHCONTENT_SOURCE_DIR_CCOMPOSE=<ccompose worktree>` then `cmake --build build` succeeds, and `ctest --test-dir build --output-on-failure` passes every test, including `layers`, `gui_atomic`, `gui_astro`, `gui_actions` and `gui_config`. `clang-format --dry-run --Werror` passes on every changed C file in `src/gui` and `tests`.
2. **G2 ccompose text input.** On ccompose branch `feat/text-input`: a pure `CC_TextEdit` state with `CC_TextEditApply` (insert text, backspace, delete, left, right, home, end, select all, paste) and a `CC_TextInput` widget that owns focus by element id, reads raylib keys and clipboard, and draws text, caret and placeholder. A headless `text_input_test` registered in ccompose's CTest passes, and every existing ccompose test still passes with `-DCCOMPOSE_BACKEND_RAYLIB=OFF` and with the raylib backend. A wiki page `Text-Input.md` is written in a local wiki clone and committed there, not pushed.
3. **G3 Atomic structure.** `src/gui` is organised as `tokens/` (color, spacing, radius, type scale), `theme/` (the Theme struct, light and dark palettes, the active theme), `atoms/`, `molecules/`, `organisms/`, `screens/`, `app/` (state store and actions), `astro/` (sun and moon math) and `main.c`. A `gui_atomic` CTest fails if any file under `atoms/` or `molecules/` includes `muslimtify.h` or an `app/` header, or if any file under `src/gui` outside `tokens/` contains a color literal (`Color(`, `(CC_Color){` with numbers, or a `0x` RGB constant).
4. **G4 Theme.** The palettes are exactly the FigCraft `Theme` collection values (Dark and Light modes, 18 tokens each). The topbar control switches theme for every element on the next frame and persists it as `prefer_dark` in `gui.json`. Screenshots of each screen in both themes show the switch.
5. **G5 Screens.** `muslimtify-gui --screenshot=<path> --screen=<today|week|preferences> --theme=<light|dark>` renders a few frames, writes a PNG and exits 0 (non-zero if the dial shader failed to compile). The six PNGs show: Today with the dial on the left (stars, sky ring, sun, Earth with terminator and observer, moon with phase, prayer markers and labels with their astronomical rule) and the prayer list, test buttons and adhan stop on the right; Week with day columns, range control, clock format and the offset steppers; Preferences with Notifications, Sound and delivery, Location, Calculation and Service sections, scrollable.
6. **G6 Every CLI feature.** Each feature below is a control that calls `app/actions` and saves through the library: date stepping and range (`show --day-offset`, `--date`), next prayer (`show --next`), location set (lat, long, timezone, city, country), auto detect, refresh interval, GPS on and off, method set and auto from country, method list, madzhab, time format, prayer enable and disable, reminders before and after per prayer and copy to all, per prayer adhan, adhan file, sound mode, urgency, offsets per prayer and all, test notification with and without adhan, adhan stop, daemon status, install and uninstall, version. A `gui_actions` test drives every action against an isolated config and checks the saved result by reopening the handle, including the error path of one invalid input per setter family. Reading recorded during planning: "every action" means every action that changes the configuration. Actions with system side effects (location detection over the network, GPS probing, daemon install and uninstall, sending a notification, stopping the adhan) are wired to controls but not run by the test, so the test never touches the user's network, devices, service manager or desktop.
7. **G7 Sky math.** `astro` gives the sun's altitude for a location and instant, and the moon's age and illuminated fraction. `gui_astro` checks: the altitude at the library's Fajr and Isha times for Jakarta (-6.2146, 106.8451, UTC+7) on 2026-11-30 is within 1 degree of -20 and -18 (Kemenag angles), the altitude at Dhuhr is above 60 degrees, and the moon's illuminated fraction at 2026-11-30 07:25 UTC is 0.695 within 0.05.
8. **G8 Frame budget.** The window targets 30 frames per second.
9. **G9 Fresh config.** Every configuration action re-reads `config.json` with `muslimtify_reload` before it changes and saves, and the app reloads when the screen changes, so a change saved by the CLI or the daemon while the window is open survives the next GUI save. A `gui_actions` case saves a city through a second handle, then runs a GUI action on the first handle, and the city on disk is still the second handle's.
10. **G10 Honest adhan field.** The adhan file field's empty-state hint asks for a path to an audio file instead of naming the bundled adhan, and its Apply button is disabled while the field is empty.

## Non-goals

- The tray popover and tray icon.
- A native file picker. The adhan file is a path field.
- JSON and key=value output (`--json`, `--headless`). They are command line output modes.
- Editing settings that only exist in `config.json` (custom method angles, notification timeout, icon). The library has no setters for them.
- Input method editors and right-to-left text in the text input.
- Background threads. Blocking calls show a busy state for one frame and then run on the UI thread.
- Showing whether an adhan is playing. The library cannot report it, so Stop is always offered and a "nothing is playing" result is shown as a message.
- Verifying the Windows build. The code stays portable (no `#ifdef _WIN32` in `src/gui`), but only Linux is built here.
- Tagging, pushing or releasing ccompose or muslimtify, and any change to libmuslim or `prayertimes.h`.

## Constraints

- C11, AGENTS.md rules: clang-format (src/gui has its own `.clang-format`), snake_case with module prefixes, `const` correctness, `size_t` for sizes, no VLAs, no `#ifdef _WIN32` in shared code. `src/gui` includes only `muslimtify.h`, `json.h`, the platform interface headers and its own headers.
- ccompose rules from its AGENTS.md: 4 space indent, `CC_*` public names, `cc__*` file-local, headless tests, Lore-style commit subjects that explain why.
- No `Co-Authored-By` or `Author` trailers on any commit.
- muslimtify's `src/gui/CMakeLists.txt` pins ccompose `GIT_TAG v0.1.6`. Until the user tags it, builds pass `-DFETCHCONTENT_SOURCE_DIR_CCOMPOSE` pointing at the ccompose worktree.
- Fonts: Manrope (already bundled) for body text, Vollkorn variable font with its OFL licence for display text, rendered at its default weight. At most 16 font slots.
- No new runtime dependency beyond ccompose and raylib, which the branch already uses.
- Run limits: at most 3 verify rounds, $0 on paid runs (none are needed).

## Approach

Pushback: no simpler framing, the user chose the scope (three screens plus the shader, no tray) explicitly.

The GUI is immediate mode, so every component is a function `ui_<name>(const Theme *t, <Props> props)` that declares ccompose elements and returns an event value (clicked, changed, submitted) instead of taking callbacks. Layers, bottom up:

- **tokens/**: `tokens.h` with spacing (4, 8, 12, 16, 20, 24, 32, 48), radius (8, 10, 14, 18, pill), type scale (display 40, title 26, heading 20, body 15, label 13, caption 12, micro 11) and font roles. `palette.c` holds the only color literals: the two FigCraft Theme modes.
- **theme/**: `Theme` struct of the 18 named tokens plus derived helpers (`theme_alpha(color, a)`), `theme_get(bool dark)`.
- **atoms/**: text (role, color, alpha), button (primary, soft, outline, ghost, danger), chip (filled, outline), toggle, divider, text field (wraps `CC_TextInput` with theme styling), icon glyph text (chevrons).
- **molecules/**: segmented control, labeled field, stepper (minus, value, plus), list row, section header, dropdown (Floating), toast.
- **organisms/**: topbar (brand, tabs, theme switch), sky dial (Draw slot plus shader), prayer list, week column, offsets bar, notifications table, sound card, location card, calculation card, service card, about row.
- **screens/**: today, week, preferences. A screen reads the store, lays out organisms and maps their events to actions.
- **app/**: `AppState` owns `Muslimtify *`, `GuiConfig`, the current screen, cached `MuslimtifyDay`, range, location, notification, method and daemon snapshots, form buffers for text fields, busy flag and toast. `app_refresh` re-reads snapshots after any action. `actions.c` holds one function per feature, each validating, calling the setter, saving and setting the toast on error with `muslimtify_get_error`. Actions take plain values so `gui_actions` can test them without a window.
- **astro/**: sun position (NOAA style declination and equation of time, hour angle to altitude) and moon age and phase from the synodic month. The dial samples the altitude every 15 minutes for the shader's `u_sun_alt[96]` uniform.
- **Dial shader**: one GLSL 330 fragment shader in a Draw slot, in polar coordinates: hashed star field, sky ring tinted by the sampled altitude, sun glow, Earth disc lit by `dot(n, sunDir)` with a twilight band, observer dot at 12 o'clock, moon disc lit by its phase. Theme tokens arrive as `vec4` uniforms and the dial always uses the Dark palette. Labels and markers are ccompose elements laid over it.

ccompose gains `CC_TextEdit` and `CC_TextInput` on its own branch in its own worktree. The old `widgets/`, `dashboard/`, `themes/` and `core/storage.h` are replaced; `core/gui_config.*` and its test stay. `tests/check_layers.sh` recurses into subdirectories so the nested layer folders stay inside the layer rule.

## Alternatives considered

- **Flat widgets per screen** (extend the existing `widgets/` and `dashboard/`): fewer files, but the user asked for atomic design, tokens and a theme, and the existing files mix colors and data access.
- **Laziest rung, polish the existing window**: keep the current header and card and add settings screens around them. Smallest diff, but it does not meet the design or the structure the user asked for.
- **Text input in muslimtify instead of ccompose**: avoids touching a second repo, but the user maintains ccompose and asked for missing pieces to go there, and a text input is general purpose.

## Testing

- ccompose: `text_input_test` drives `CC_TextEditApply` headless (insert, cursor moves, backspace and delete at edges, capacity limit, UTF-8 multi-byte backspace, paste truncation, select all then insert).
- muslimtify: `gui_astro` (G7), `gui_actions` (G6, isolated HOME via `muslimtify_isolate_test`), `gui_atomic` (G3 grep script), `layers` (recursive), existing `gui_config`.
- Visual: six `--screenshot` PNGs (three screens, two themes) inspected against the FigCraft frames.

## Open questions

N/A: every question was answered by the user or recorded in the decision log.
