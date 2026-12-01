# Handoff: Windows desktop app and MSIX

Written on 2026-12-01 at the end of a Linux session, for an agent continuing on a Windows machine. Read `AGENTS.md` first: its rules (C11, no `#ifdef _WIN32` in shared code, conventional commits, no `Co-Authored-By` trailers, formatting and logic in separate commits) all apply. Delete this file once the work below is done.

## Where things stand

The desktop app, `muslimtify-gui` (`src/gui/`, built on ccompose and raylib), shipped on Linux in v0.5.0. The goal now is Windows: first the app inside the existing Inno Setup installer, then an MSIX for the Microsoft Store. On Windows the app must not be a separate download. The CLI, the background service and the app ship together.

| Branch | State |
|---|---|
| `main` | v0.4.5. |
| `chore/release-0.5.0` | PR #112, open, CI green. Adds the GUI, vendors ccompose and raylib, splits the Linux packages, bumps to 0.5.0. Merge with a merge commit or a rebase, not a squash, so the `v0.5.0` tag's commit lands on `main`. |
| `feat/windows-gui` | Stacked on `chore/release-0.5.0`. The Windows app work below plus this file. Pushed only if the maintainer pushed it before you started. |
| `muslimtify-gui` | The maintainer's long-lived GUI branch, already contained in `chore/release-0.5.0`. |

The v0.5.0 GitHub release and its tag may have been deleted at the end of the Linux session. Check with `gh release view v0.5.0` and ask the maintainer before re-tagging.

The AUR is a separate repo, `~/Projects/muslimtify-aur` on the Linux machine, with the 0.5.0 split `PKGBUILD` uncommitted and not pushed. It does not concern Windows.

## Done on `feat/windows-gui`, not yet tested on Windows

Three commits on top of `chore/release-0.5.0`:

- `6726df3 feat(gui): build the desktop app on Windows`
  - `BUILD_GUI` is now ON on every platform (`CMakeLists.txt`).
  - `muslimtify-gui` is a `WIN32` executable, with `/ENTRY:mainCRTStartup` so `main()` stays the entry point (`src/gui/CMakeLists.txt`).
  - `src/gui/muslimtify-gui.rc.in` is configured into the build tree with an absolute path to `assets/muslimtify.ico`, as resource `GLFW_ICON`, which GLFW uses for the window and taskbar icon.
  - MSVC gets `/experimental:c11atomics`, which `<stdatomic.h>` needs. `src/gui/app/app.c` uses `<stdatomic.h>` and `<threads.h>` for the worker thread that runs slow jobs.
  - The top-level `install(CODE ...)` that copies runtime DLLs now covers `muslimtify-gui.exe` too, through the `muslimtify_runtime_exes` list.
  - The `.desktop` file installs on Linux only.
- `ba713a3 feat(packaging): ship the desktop app in the Windows installer`
  - `.packages/winget/muslimtify.iss` copies `muslimtify-gui.exe`, `share\muslimtify\muslimtify.png` and `share\muslimtify\fonts\*`.
  - The Start menu shortcut now opens the app and keeps `AppUserModelID: "Muslimtify"`.
  - `[Run]` offers "Open Muslimtify" after an interactive install (`postinstall skipifsilent`).
- `19d0dc1 chore(ci): let the release workflow run by hand`
  - `.github/workflows/release.yml` has `workflow_dispatch`. A manual run builds the tarballs and installers as artifacts and skips publishing. It takes the version from `CMakeLists.txt`.
  - GitHub only offers `workflow_dispatch` for a workflow that is on the default branch, so this works after merging to `main`.

Verified on Linux: the build, 25 of 25 tests, clang-format 21 (the version CI uses), an unchanged Linux install, and the runtime-DLL list pattern in a scratch CMake project. Nothing was compiled with MSVC or run on Windows.

## Next: make the app work in the Inno installer

1. Configure and build with MSVC: `cmake -S . -B build -A x64` then `cmake --build build --config Release`. Expect to fix MSVC errors in `src/gui/` or `vendor/ccompose/`. Do not edit `vendor/` without telling the maintainer: it holds upstream trees, and ccompose is the maintainer's own project, so a fix belongs upstream in ccompose too.
2. `ctest --test-dir build -C Release --output-on-failure`.
3. Stage and build the installer as `release.yml` does: `cmake --install build --prefix installer/staging --config Release`, then `ISCC.exe /DMyAppVersion=0.5.0 /DArch=x64 .packages\winget\muslimtify.iss`. The output lands in `dist\`.
4. Install it and check each of these by hand:
   - The Start menu entry "Muslimtify" opens the app with its icon, and no console window appears.
   - The fonts load. They are found at `<exe dir>\..\share\muslimtify\fonts` (`src/gui/theme/fonts.c`). If they are missing the text falls back to raylib's pixel font.
   - Preferences > Service > Install registers the scheduled task. On Windows the daemon is `muslimtify-service.exe`, found beside the running exe (`src/platform/windows/daemon_win.c`, `resolve_service_program`).
   - "Send test notification" shows a toast, and "Test with adhan" plays and can be stopped from the app.
   - `muslimtify` still works from a new terminal, which tests the PATH entry.
   - Uninstall removes everything and the scheduled task.

## Next: the MSIX for the Store

The maintainer wants an MSIX as well as the Inno installer. Running packaged changes three Windows behaviours, so this needs platform code, not only packaging. Keep the unpackaged path, used by the Inno installer and winget, working exactly as it does now. Decide at run time with `GetCurrentPackageFullName` (`APPMODEL_ERROR_NO_PACKAGE` means unpackaged), behind the existing `src/platform/windows/` files, with no `#ifdef` in shared code.

1. **The daemon.** Today `daemon_win.c` registers a Task Scheduler task through `schtasks` that runs `muslimtify-service.exe` by its install path. A task cannot start an exe inside `WindowsApps` by path. Packaged, declare a `desktop:StartupTask` (`windows.startupTask`) for `muslimtify-service.exe` in the manifest, and make install, uninstall and status use the `Windows.ApplicationModel.StartupTask` API. Also check that `muslimtify-service.exe` stays alive in the background as a startup task.
2. **Toasts.** `notification_win.c` and `toast_activator_win.c` use the fixed AUMID `L"Muslimtify"` and register `HKCU\Software\Classes\AppUserModelId\Muslimtify` with a custom activator CLSID `{C0FFEE01-2B3C-4D5E-8F60-A1B2C3D4E5F6}`. Packaged, HKCU writes go to a private hive and the process already has the package's AUMID (`<PackageFamilyName>!<AppId>`). Use the package identity instead of setting the AUMID, and declare `desktop:ToastNotificationActivation` plus a `com:ComServer` entry for the activator in the manifest if toast buttons need it. The adhan stop uses the named event `Local\MuslimtifyAdhanStop`, which should keep working.
3. **The CLI on PATH.** MSIX cannot edit PATH. Add a `uap3:AppExecutionAlias` for `muslimtify.exe` so `muslimtify` works in a terminal.

Packaging:

- `AppxManifest.xml` with `runFullTrust`, the app's entry point `bin\muslimtify-gui.exe`, the startup task, the alias, and the toast and COM extensions. Keep the layout `bin\` and `share\` as in the staging tree, because the app and the service find their files relative to their own exe.
- Store logos (44x44, 150x150, 310x150, StoreLogo 50x50) generated from `assets/muslimtify-master.png`.
- A `release.yml` step that runs `makeappx pack` from the Windows SDK on the staged tree, for x64 and arm64, and uploads the `.msix` as an artifact and a release asset.
- A script to sign with a self-signed certificate for local test installs. The Store signs uploads itself.
- Docs: `README.md`, `.packages/README.md`, and `AGENTS.md` for the packaged-or-not rule.

Needed from the maintainer before the manifest is final, from Partner Center > the app > Product identity: `Package/Identity/Name`, `Package/Identity/Publisher` (the `CN=...` string) and `Package/Properties/PublisherDisplayName`.

Both MSIX and the Inno `.exe` can go to the Store: Partner Center also accepts a silent Win32 installer, which the Inno one already is (winget installs it silently).

## Version

The Windows app has not been released. It goes out as the next version, 0.5.1 or 0.6.0, the maintainer's call. `./bump-version.sh <version>` updates the version everywhere except the Debian and Fedora changelogs, which are written by hand. `.packages/check-versions.sh` checks them all.

## Useful facts

- The GUI binary is `build/bin/muslimtify-gui(.exe)`. `--screenshot=PATH --screen=today|week|preferences --theme=light|dark` renders one frame to a PNG and exits, which is handy for checking a build without clicking.
- ccompose v0.1.9 and raylib 5.5 are vendored in `vendor/` and always used, never a system raylib. raylib's CMake project enables C++, so a C++ compiler must be present, which MSVC is.
- CI (`ci.yml`) runs on pull requests into `main` only: gcc and clang on Linux x86_64, gcc on aarch64, MSVC x64 (build and test) and MSVC ARM64 (build only), clang-format 21, and the packaging version check.
- The app, the CLI and the daemon share `config.json`. Every GUI action that changes it calls `muslimtify_reload` first.
