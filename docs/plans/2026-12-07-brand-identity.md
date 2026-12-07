# Brand identity: implementation plan

**Spec:** docs/specs/2026-12-07-brand-identity-design.md
**Goal:** Integrate Muslimtify's approved Sky Dial (Variant C) brand assets, Linux scalable icon install, GUI runtime window icon, aligned dark palette tokens, and README banner across the repository.
**Architecture:** Assets live in `assets/` as both raster/ICO deliverables and SVG sources. Linux packaging installs `assets/muslimtify.svg` beside the 128px PNG in `CMakeLists.txt`, `.packages/fedora/muslimtify.spec`, and `uninstall.sh`. The GUI sets its runtime window icon in `src/gui/main.c` via Raylib's existing image API and aligns `PALETTE_DARK` in `src/gui/tokens/palette.c` to the unified Sky Dial Night-Sea palette.

## Global constraints
- C11 with no compiler extensions (`CMAKE_C_STANDARD 11`, `CMAKE_C_EXTENSIONS OFF`), formatted with project `.clang-format` (LLVM base, 2-space indent, 100 columns).
- Respect presentation layer include rules enforced by `tests/check_layers.sh` and colour-literal isolation enforced by `tests/check_gui_atomic.sh`.
- Never add `Author` or `Co-Authored-By` trailers to commits.
- Keep `CMakeLists.txt` component assignments (`daemon` for notification/app icons, `gui` for GUI assets) and mirror every new Linux installed file in `.packages/fedora/muslimtify.spec` and `uninstall.sh`.
- Run limits: at most 3 verify rounds, at most $0 on paid runs.

### Task 1: Add approved Sky Dial brand assets → verify: `file assets/muslimtify.png assets/muslimtify-master.png assets/muslimtify.ico assets/muslimtify-banner.png assets/muslimtify-banner-master.png assets/muslimtify-banner-1280x640.png` exits 0 and Python `xml.etree.ElementTree.parse` exits 0 for every `assets/*.svg` file with at least 7 SVG files

**Blocked by:** none

**Files:**
- Modify: `assets/muslimtify-master.png`
- Modify: `assets/muslimtify.png`
- Modify: `assets/muslimtify.ico`
- Modify: `assets/muslimtify-banner-master.png`
- Modify: `assets/muslimtify-banner.png`
- Create: `assets/muslimtify-banner-1280x640.png`
- Create: `assets/muslimtify.svg`
- Create: `assets/muslimtify-light.svg`
- Create: `assets/muslimtify-mark.svg`
- Create: `assets/muslimtify-mark-light.svg`
- Create: `assets/muslimtify-symbolic.svg`
- Create: `assets/muslimtify-banner.svg`
- Create: `assets/muslimtify-banner-1280x640.svg`

- [ ] Step 1: Copy the 5 approved raster/ICO assets and 6 SVG assets from `/home/rizukirr/Projects/muslimtify/assets/` plus the 1280x640 banner PNG and SVG from scratch into this worktree's `assets/` directory:
```sh
cp /home/rizukirr/Projects/muslimtify/assets/muslimtify-master.png \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify.png \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify.ico \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify-banner-master.png \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify-banner.png \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify.svg \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify-light.svg \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify-mark.svg \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify-mark-light.svg \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify-symbolic.svg \
   /home/rizukirr/Projects/muslimtify/assets/muslimtify-banner.svg \
   /home/rizukirr/.gemini/antigravity-cli/brain/19d23bdb-c0d9-4d1e-8f0b-4503c343b740/scratch/final_exports/muslimtify-banner-1280x640.png \
   /home/rizukirr/.gemini/antigravity-cli/brain/19d23bdb-c0d9-4d1e-8f0b-4503c343b740/scratch/final_svg/muslimtify-banner-1280x640.svg \
   assets/
```
- [ ] Step 2: Run `file assets/muslimtify.png assets/muslimtify-master.png assets/muslimtify.ico assets/muslimtify-banner.png assets/muslimtify-banner-master.png assets/muslimtify-banner-1280x640.png`
- [ ] Step 3: Run `python3 -c 'import glob, xml.etree.ElementTree as ET; files = sorted(glob.glob("assets/*.svg")); assert len(files) >= 7; [ET.parse(f) for f in files]'`
- [ ] Step 4: Commit all 13 files in `assets/` with message `feat(assets): update icons and banners to Sky Dial brand`

### Task 2: Wire scalable SVG icon into Linux install, Fedora spec, and uninstaller → verify: `cmake -S . -B build` and `cmake --install build --prefix /tmp/muslimtify-install-check --component daemon` exit 0, `/tmp/muslimtify-install-check/share/icons/hicolor/scalable/apps/muslimtify.svg` exists, and `grep -c hicolor/scalable/apps/muslimtify.svg` finds at least 1 match in `.packages/fedora/muslimtify.spec` and at least 1 match in `uninstall.sh`

**Blocked by:** Task 1

**Files:**
- Modify: `CMakeLists.txt:450-457`
- Modify: `.packages/fedora/muslimtify.spec:73-83`
- Modify: `uninstall.sh:115-126`
- Modify: `uninstall.sh:197-205`

- [ ] Step 1: In `CMakeLists.txt:450-457`, add the scalable SVG install rule in the `else()` branch under `COMPONENT daemon`:
```cmake
    install(FILES assets/muslimtify.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/128x128/apps/ COMPONENT daemon)
    install(FILES assets/muslimtify.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps/ COMPONENT daemon)
    install(FILES assets/muslimtify.png
        DESTINATION ${CMAKE_INSTALL_DATADIR}/pixmaps/ COMPONENT daemon)
```
- [ ] Step 2: In `.packages/fedora/muslimtify.spec:79-82`, add the `%files` entry right below the 128x128 PNG line:
```spec
%{_datadir}/icons/hicolor/128x128/apps/muslimtify.png
%{_datadir}/icons/hicolor/scalable/apps/muslimtify.svg
%{_datadir}/pixmaps/muslimtify.png
```
- [ ] Step 3: In `uninstall.sh:115-126` and `uninstall.sh:200-204`, add `"$INSTALL_PREFIX/share/icons/hicolor/scalable/apps/muslimtify.svg"` to the removal loop and `sudo rm -f /usr/local/share/icons/hicolor/scalable/apps/muslimtify.svg` to the manual uninstall reference.
- [ ] Step 4: Run `cmake -S . -B build && rm -rf /tmp/muslimtify-install-check && cmake --install build --prefix /tmp/muslimtify-install-check --component daemon && test -f /tmp/muslimtify-install-check/share/icons/hicolor/scalable/apps/muslimtify.svg`
- [ ] Step 5: Run `grep -c 'hicolor/scalable/apps/muslimtify.svg' .packages/fedora/muslimtify.spec uninstall.sh`
- [ ] Step 6: Commit `CMakeLists.txt`, `.packages/fedora/muslimtify.spec`, and `uninstall.sh` with message `feat(packaging): install scalable muslimtify.svg icon on Linux`

### Task 3: Set GUI runtime window icon and align dark palette tokens → verify: `cmake --build build`, `ctest --test-dir build --output-on-failure`, and `clang-format --dry-run --Werror src/gui/main.c src/gui/tokens/palette.c` all exit 0

**Blocked by:** Task 1, Task 2

**Files:**
- Modify: `src/gui/main.c:1-20`
- Modify: `src/gui/main.c:70-100`
- Modify: `src/gui/tokens/palette.c:3-22`

- [ ] Step 1: In `src/gui/main.c`, add `#include "platform.h"` in sorted order between `"organisms/sky_dial.h"` and `"screens/screens.h"`, add helper `set_window_icon` before `main`, and call it right after `CC_Init()`:
```c
static void set_window_icon(void) {
  char path[PLATFORM_PATH_MAX];
  if (fonts_asset_path(path, sizeof path, "muslimtify.png") != 0) {
    return;
  }
  Image icon = LoadImage(path);
  if (icon.data != NULL) {
    ImageFormat(&icon, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    SetWindowIcon(icon);
    UnloadImage(icon);
  }
}
```
- [ ] Step 2: In `src/gui/tokens/palette.c:3-22`, align `PALETTE_DARK` to the unified Sky Dial Night-Sea tokens while keeping `surface` `#0B1220` and `accent` dark for OFF toggle tracks:
```c
const Palette PALETTE_DARK = {
    .primary = {233, 200, 119, 255},
    .on_primary = {11, 18, 32, 255},
    .secondary = {58, 52, 36, 255},
    .on_secondary = {233, 200, 119, 255},
    .surface = {11, 18, 32, 255},
    .on_surface = {243, 246, 255, 255},
    .surface_alt = {10, 23, 48, 255},
    .on_surface_alt = {243, 246, 255, 255},
    .container = {21, 33, 49, 255},
    .on_container = {243, 246, 255, 255},
    .container_alt = {27, 41, 58, 255},
    .on_container_alt = {243, 246, 255, 255},
    .accent = {27, 41, 58, 255},
    .on_accent = {243, 246, 255, 255},
    .disabled = {147, 165, 198, 255},
    .border = {31, 48, 77, 255},
    .error = {224, 139, 125, 255},
    .on_error = {5, 10, 23, 255},
};
```
- [ ] Step 3: Run `clang-format -i src/gui/main.c src/gui/tokens/palette.c`
- [ ] Step 4: Run `cmake --build build`
- [ ] Step 5: Run `ctest --test-dir build --output-on-failure`
- [ ] Step 6: Run `clang-format --dry-run --Werror src/gui/main.c src/gui/tokens/palette.c`
- [ ] Step 7: Commit `src/gui/main.c` and `src/gui/tokens/palette.c` with message `feat(gui): set window icon and align dark palette with Sky Dial brand`

### Task 4: Add Sky Dial brand banner to README → verify: `grep -c assets/muslimtify-banner.png README.md` exits 0 with at least 1 match

**Blocked by:** Task 1

**Files:**
- Modify: `README.md:1-5`

- [ ] Step 1: Add the Sky Dial banner image at the top of `README.md` right above `# Muslimtify`:
```markdown
![Muslimtify](assets/muslimtify-banner.png)

# Muslimtify
```
- [ ] Step 2: Run `grep -c 'assets/muslimtify-banner.png' README.md`
- [ ] Step 3: Commit `README.md` with message `docs(readme): add Sky Dial brand banner`
