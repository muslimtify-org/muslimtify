---
title: brand-identity
date: 2026-12-07
status: approved
---

# Brand identity: design

## Problem

Muslimtify's new Sky Dial brand (Variant C, Precision Orbital) has been approved in FigCraft and exported into `assets/`, but the repository branch still carries the legacy icon artwork, installs only a 128px PNG on Linux, sets no runtime window icon in `muslimtify-gui`, uses pre-unification dark palette tokens in `src/gui/tokens/palette.c`, and omits the new banner from `README.md`.

## Goals

1. All 13 approved Sky Dial brand assets live in `assets/` with verified formats and dimensions (`muslimtify-master.png` 2048x2048 RGBA PNG, `muslimtify.png` 128x128 RGBA PNG, `muslimtify.ico` 6-size Windows ICO, `muslimtify-banner-master.png` 2048x768 RGBA PNG, `muslimtify-banner.png` 2048x768 RGB PNG, `muslimtify-banner-1280x640.png` 1280x640 RGB PNG, plus the 7 valid SVG vector sources including `muslimtify-banner-1280x640.svg`).
2. Linux installation ships the scalable vector icon `assets/muslimtify.svg` to `<datadir>/icons/hicolor/scalable/apps/muslimtify.svg` in `CMakeLists.txt`, lists it in `.packages/fedora/muslimtify.spec` under `%files`, and removes it in `uninstall.sh`.
3. `muslimtify-gui` loads `muslimtify.png` via `fonts_asset_path` and calls Raylib `SetWindowIcon` at startup in `src/gui/main.c`, freeing the loaded image immediately after setting it, with zero crash if the icon file is missing.
4. `src/gui/tokens/palette.c` aligns `PALETTE_DARK` with the unified Sky Dial Night-Sea tokens (`primary` and `on_secondary` `#E9C877`, `surface_alt` `#0A1730`, `on_surface`/`on_surface_alt`/`on_container`/`on_container_alt`/`on_accent` `#F3F6FF`, `disabled` `#93A5C6`, `border` `#1F304D`) while keeping `PALETTE_DARK.surface` `#0B1220`, `PALETTE_DARK.accent` dark for OFF toggle tracks, and `PALETTE_LIGHT` warm parchment tokens intact.
5. `README.md` displays `assets/muslimtify-banner.png` at the top above `# Muslimtify`.
6. Full CMake build, `ctest` suite (including `layers` and `gui_atomic`), and `clang-format --dry-run --Werror` on touched C files pass cleanly.

## Non-goals

- Modifying `muslimtify-web` (separate repository with maintainer-only asset paths).
- Replacing `Manrope` and `Vollkorn` fonts in `muslimtify-gui` (approved identity explicitly pairs `Manrope + Vollkorn` for the GUI).
- Rewriting the GLSL shader in `src/gui/organisms/sky_dial_shader.h` or changing `fonts_asset_path` directory priority.
- Touching `vendor/prayertimes.h` or `docs/*METHOD*.md`.
- Pushing branches, merging to `main`, or creating pull requests or issues.

## Constraints

- C11 with no compiler extensions (`CMAKE_C_STANDARD 11`, `CMAKE_C_EXTENSIONS OFF`), formatted with project `.clang-format` (LLVM base, 2-space indent, 100 columns).
- Respect presentation layer include rules enforced by `tests/check_layers.sh` and colour-literal isolation enforced by `tests/check_gui_atomic.sh`.
- Never add `Author` or `Co-Authored-By` trailers to commits.
- Keep `CMakeLists.txt` component assignments (`daemon` for notification/app icons, `gui` for GUI assets) and mirror every new Linux installed file in `.packages/fedora/muslimtify.spec` and `uninstall.sh`.
- Run limits: at most 3 verify rounds, at most $0 on paid runs.

## Approach

Pushback weighed stopping at the `assets/` files alone against completing the repository-wide icon and identity integration. We chose the full repository integration because the user asked to adopt the new brand across the project after the assets were already exported, and each remaining change is small, reversible, and verifiable.

The integration splits cleanly into four self-contained units:

1. Brand assets in `assets/` (the 6 updated raster/ICO assets including the 1280x640 banner, plus 7 SVG vector masters).
2. Linux scalable icon installation and packaging (`CMakeLists.txt`, `.packages/fedora/muslimtify.spec`, `uninstall.sh`).
3. GUI window icon (`src/gui/main.c` using existing Raylib `LoadImage`/`SetWindowIcon`/`UnloadImage`) and dark palette alignment (`src/gui/tokens/palette.c`).
4. Project banner header in `README.md`.

## Alternatives considered

- Assets and README only: simplest diff, but leaves HiDPI Linux desktops with a 128px PNG only, leaves the Linux GUI window without a runtime icon, and leaves `PALETTE_DARK` slightly mismatched with the new Sky Dial icon and website.
- Full font and shader rewrite: swaps `Manrope + Vollkorn` for `Montserrat + Open Sans` and edits `sky_dial_shader.h`. Rejected because it contradicts the approved GUI typography pairing, adds font license packaging churn, and risks regressions in the procedural sky shader.

## Testing

- Verify asset dimensions, ICO structure, and SVG XML validity via `file` and Python `xml.etree.ElementTree`.
- Build with `cmake -S . -B build` and `cmake --build build`, then run `ctest --test-dir build --output-on-failure` (all tests including `layers` and `gui_atomic`).
- Run `cmake --install build --prefix <tmp>` to verify `share/icons/hicolor/scalable/apps/muslimtify.svg` installs cleanly under the `daemon` component.
- Run `clang-format --dry-run --Werror src/gui/main.c src/gui/tokens/palette.c` to match CI formatting checks.

## Open questions

N/A: all scope, asset, palette, typography, and packaging choices are settled by user approval and repository conventions.
