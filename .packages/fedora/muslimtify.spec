Name:           muslimtify
Version:        0.5.1
Release:        1%{?dist}
Summary:        An Islamic prayer time notification daemon for Linux
License:        GPL-3.0-only
URL:            https://www.muslimtify.org
Source0:        https://github.com/muslimtify-org/muslimtify/archive/v%{version}/%{name}-%{version}.tar.gz

BuildRequires:  cmake >= 3.22
BuildRequires:  gcc
# raylib's CMake project enables C++, though it compiles only C.
BuildRequires:  gcc-c++
BuildRequires:  pkgconfig(libnotify)
BuildRequires:  pkgconfig(libcurl)
BuildRequires:  pkgconfig(x11)
BuildRequires:  pkgconfig(xrandr)
BuildRequires:  pkgconfig(xinerama)
BuildRequires:  pkgconfig(xcursor)
BuildRequires:  pkgconfig(xi)
BuildRequires:  pkgconfig(gl)
BuildRequires:  pkgconfig(glu)
BuildRequires:  desktop-file-utils

Requires:       libnotify
Requires:       libcurl
# raylib's GLFW loads the X11 libraries at run time, so rpm does not find them in the binary.
Requires:       libX11
Requires:       libXrandr
Requires:       libXinerama
Requires:       libXcursor
Requires:       libXi
# ccompose and raylib are compiled in from vendor/.
Provides:       bundled(ccompose) = 0.2.0
Provides:       bundled(raylib) = 5.5

%description
A daily prayer notification daemon for Muslims on Windows and Linux, supporting 21 global standard calculation methods, all madzhab, all country. It comes with the muslimtify command and the muslimtify-gui desktop app, which shows today's prayers on a sky dial, the week ahead and every setting in one window.

%prep
%autosetup -n %{name}-%{version}

%build
%cmake -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
%cmake_build

%install
%cmake_install

%check
desktop-file-validate %{buildroot}%{_datadir}/applications/muslimtify.desktop

%post
# Enable the user service for whoever ran dnf through sudo. Without a user
# session bus, or as plain root, print how to do it instead.
uid=""
if [ -n "$SUDO_USER" ] && [ "$SUDO_USER" != "root" ]; then
    uid=$(id -u "$SUDO_USER" 2>/dev/null || true)
fi
if [ -n "$uid" ] && [ -S "/run/user/$uid/bus" ]; then
    echo "==> Enabling the muslimtify daemon for $SUDO_USER..."
    runuser -u "$SUDO_USER" -- env XDG_RUNTIME_DIR="/run/user/$uid" \
        DBUS_SESSION_BUS_ADDRESS="unix:path=/run/user/$uid/bus" \
        systemctl --user daemon-reload || true
    runuser -u "$SUDO_USER" -- env XDG_RUNTIME_DIR="/run/user/$uid" \
        DBUS_SESSION_BUS_ADDRESS="unix:path=/run/user/$uid/bus" \
        systemctl --user enable --now muslimtify.service || true
else
    echo ""
    echo "  Run 'systemctl --user enable --now muslimtify.service' to enable the prayer time daemon."
    echo ""
fi

%files
%license LICENSE assets/fonts/manrope/OFL.txt
%{_bindir}/muslimtify
%{_bindir}/muslimtifyd
%{_bindir}/muslimtify-gui
%{_datadir}/muslimtify/
%{_datadir}/applications/muslimtify.desktop
%{_datadir}/icons/hicolor/128x128/apps/muslimtify.png
%{_datadir}/icons/hicolor/scalable/apps/muslimtify.svg
%{_datadir}/pixmaps/muslimtify.png
%{_prefix}/lib/systemd/user/muslimtify.service

%changelog
* Wed Dec 09 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.5.1-1
- New Muslimtify logo and icons, also used as the desktop app's window icon, and a scalable SVG icon installed for Linux desktops
- The desktop app's dark theme uses the night-sky colours of the new logo
- The desktop app moves to the ccompose 0.2.0 UI toolkit: chips and toggles draw as clean rounded pills, and the app idles between frames while nothing changes
- On Windows, Add or remove programs lists the app as Muslimtify, without the version in its name

* Thu Dec 03 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.5.0-1
- Add muslimtify-gui, a desktop app shipped in the muslimtify package beside the CLI: today's prayers on a sky dial that follows the sun, a table of the week ahead, any month, or a range of dates picked from a calendar, and every setting the CLI has (reminders, adhan, location and GPS, calculation method, the daemon service) in one window
- Move the daemon into its own program, muslimtifyd, which the CLI and the app both set up as the same muslimtify.service user service
- A second daemon now exits at once instead of sending every notification again, and 'muslimtify daemon run', which unit files from older installs start, hands over to muslimtifyd
- The app appears as Muslimtify in the application menu, and its light or dark theme and text size are kept in gui.json beside config.json
- The app, the CLI and the daemon share config.json and can run at the same time without losing each other's changes
- The ccompose UI toolkit and raylib 5.5 are vendored, so the app builds without network access
- The prayer time library is updated to prayertimes.h v0.2.5: a day computes about three times faster, and inside the polar circle every calculation method now gives times by following latitude 45, where most methods gave none

* Tue Nov 10 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.4.5-1
- Add 'notification --after <prayer|--all> <minutes...>' for reminders that fire a number of minutes after the Adhan, stored per prayer as after_reminders in the config and off by default
- An after-Adhan reminder missed while the computer slept still fires up to 15 minutes late, and its notification reads '<prayer> started N minutes ago'
- Relicense from MIT to GPL-3.0-only

* Sat Oct 17 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.4.4-1
- 'daemon status' now prints Installed, Enabled and Running lines and exits 0 only when the daemon is running, replacing the systemctl status output
- Turning GPS on now turns location auto-detect on, and hand-set coordinates turn both off
- Write timezone_offset, fajr_angle and isha_angle to the config with six decimals, so a 5.75 offset no longer becomes 5.8
- A stop signal now cuts a playing adhan, so stopping the daemon no longer gets it killed and the prayer notified again
- Rebuild the day's notifications when a location refresh moves the location, and wait ten minutes before retrying a failed refresh
- Quote the daemon program path so an install path with a space works, for the systemd unit and the Windows scheduled task
- Fix 'method --auto' replacing hand-set coordinates, and refuse 'location set' with only one coordinate
- Fix a JSON parser over-read on a truncated document and a config value equal to a key name being lost on save

* Mon Sep 28 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.4.3-1
- Add 'timeformat 12|24' to print prayer times in a 12-hour or 24-hour clock, stored as display.time_format in the config
- Fix a NaN latitude or longitude passing validation in config and 'location set', which produced a believable but wrong schedule
- Blank the prayer times and warn on stderr when the saved location is invalid, instead of computing a schedule at the method's reference latitude
- Re-run location auto-detect when the saved coordinates are invalid, so a broken config repairs itself like an unset one

* Sun Sep 13 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.4.2-1
- Add show --day-offset to show the prayer times for a date relative to today
- Fix config, location, CLI argument and DST countdown bugs

* Thu Aug 20 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.4.1-1
- Drop sunrise and dhuha, following libmuslim cutting struct PrayerTimes down to the five prescribed prayers; both were disabled by default, and a config file still carrying a prayers.sunrise or prayers.dhuha block keeps loading but the block no longer has any effect
- Fix a bogus notification being scheduled for a prayer that does not occur; upstream now reports no asr where the Sun casts no shadow, and converting that non-finite time to an int wrapped a reminder to minute 2147483618
- Fix the countdown to the next prayer printing a garbage field when the prayer time is non-finite
- Fix prayer time formatting rendering a negative minute field for an hour below zero, and hitting undefined behaviour on non-finite input
- Pick up the per-method high-latitude rule from libmuslim; CALC_KEMENAG keeps exactly the rule it had
- Derive PRAYER_COUNT from the prayer enum so a loop bound cannot drift out of step with the arrays again
- Move the vendored prayertimes.h to vendor/ and emit it from its own translation unit

* Wed Jul 22 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.4.0-1
- Add a runtime GPS location toggle, 'location gps on|off', with an automatic ipinfo fallback when no fix is available
- Read GPS on Linux from gpsd over a bounded loopback socket, dropping the libgps build dependency so one binary uses GPS whenever gpsd runs
- Read GPS on Windows via the WinRT Geolocator
- Report OS-denied location access as a warning instead of silently auto-disabling GPS
- Show the GPS source state in the location views
- Back the Windows timezone table with the full CLDR release-46 windowsZones mapping (449 entries)
- Fix prayer times being computed and displayed with a non-DST offset; the effective offset is now resolved for the target date
- Reject nonexistent IANA timezones at set-time and from ipinfo, falling back to the stored offset instead of a wrong one
- Fix prayer and reminder triggers being lost when a daemon cycle overruns; missed triggers now fire on catch-up
- Fix an out-of-bounds read in the JSON parser on a value ending in a trailing backslash
- Escape user-controlled strings written to the prayer cache, version the cache, and reject a malformed trigger object
- Bound 'show --date' to years 1..9999 and cap a range at 366 days, removing sscanf overflow undefined behaviour
- Validate Windows paths with wide APIs so validation matches the UTF-8 open path, and reject reparse points
- install.sh now builds as the invoking user instead of root and refuses a world-writable source tree
- Remove production-dead code (prayer_check_current, copy_wstring, country_table)
- Build and test Linux aarch64 and Windows ARM64 on every push, not only at release

* Fri Jul 17 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.3.2-1
- add ARRAY_LEN helper and replace harcoded array lengths
- add cross-platform location auto-refresh with configurable interval

* Mon Jul 13 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.3.1-1
- Rework 'show --date' to accept a single date or an inclusive range, with full support in the table, --json, and --headless output modes
- Validate input dates up front; reject malformed or out-of-order ranges with a clear error
- Fix 'show --next' rollover after the last prayer of the day; the wrapped prayer's time is recomputed for the next day rather than reusing today's clock time
- Rewrite the 'show --date' help text to cover single-date and range behaviour
- Ship the bundled adhan.mp3 inside the package

* Thu Jul 09 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.3.0-1
- Redesign the command-line into show/location/notification/method/madzhab verbs with --json and --headless output (breaking change)
- Add per-prayer adhan audio with a bundled adhan and a cancellable notification
- Add 'offset <prayer|all> <minutes>' to shift individual prayer times
- Harden security: TLS-only location fetch, timezone validation before setenv, 0600 config and cache files, adhan path checks
- Remove the config and check commands; reset by deleting config.json

* Sun Jun 28 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.5-1
- Fix the Windows silent install hanging on a network call, which failed winget validation on the 0.2.4 manifest
- 'daemon install' now only registers the scheduled task and returns immediately; location and method are auto-detected lazily on the task's first run
- Normalize mixed-slash paths during Windows install-time runtime-dependency resolution (CMake policy CMP0207)
- Remove the unused MUSLIMTIFY_CMD_DAEMON_WIN_TEST guard and dead includes from the Windows daemon command

* Sat Jun 27 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.4-1
- Refactor the timer-driven daemon into a long-running systemd user service (Type=simple); drop the .timer
- Auto-remove the legacy systemd timer on install and upgrade
- Render the systemd unit from a single configure-time template
- Add unit tests for the service-unit builder and the loop sleep interval

* Thu Jun 18 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.3-3
- Add Fedora 44 to the COPR build targets

* Wed May 27 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.3-2
- fix config auto detection
* Tue May 26 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.3-1
- Add unified 'config auto' command that auto-detects both location and calculation method
- Merge calculation method into the country master table; share config_auto_detect helper with daemon install
- Remove the separate 'location auto' and 'method auto' subcommands (replaced by 'config auto')
- Add --country=<code> flag to 'location set' with ISO 3166-1 alpha-2 validation
- Fix Windows CI by disabling optional curl dependencies
- Bump bundled curl to 8.20.0
- Silence Windows build warnings
- Align CLI help text with actual subcommand behavior

* Tue May 12 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.2-1
- Fix timezone offsets by using system tzdb instead of hardcoded table; honors DST (closes #11)
- Add Win32 timezone implementation with CLDR-derived IANA-to-Windows mapping
- Add --timezone=<iana> override flag to 'location set'
- Add get_system_timezone helper for Linux and Windows
- Clear stale city/country and refresh timezone on 'location set'
- Stop auto-filling city from ipinfo; add --city=<name> flag
- Prefer Asia/Jakarta over Asia/Bangkok for SE Asia Standard Time
- Add 'sound' command with reminder/alarm/default presets
- Refactor source tree into src/{core,cli,platform}/ subdirectories
- CI: enforce non-empty test suites on Windows

* Fri Apr 03 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.1-1
- Auto-detect location and method on daemon install
- Bug fixes and improvements

* Fri Mar 27 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.2.0-1
- Add full Windows support for Muslimtify, including toast notifications with icon, Task Scheduler daemon, service helper, install/uninstall scripts, and Inno Setup installer for winget distribution
- Add 23 international prayer time calculation methods (MWL, Makkah, ISNA, Egypt, and more)
- Add muslimtify method command for calculation method management
- Add fajr_angle/isha_angle config fields for custom method parameters
- Display full method name in config output
- Add platform abstraction layer (Linux/Windows)
- Extract shared check cycle, decouple from CLI
- Route display, persistence, and system calls through platform layer
- Downgrade from C23 to C99 for MSVC compatibility
- Add comprehensive multi-method validation (~108 data points)
- Add unit tests for json.h, platform boundary, and Windows components

* Mon Mar 02 2026 Rizki Rakasiwi <rizkirr.xyz@gmail.com> - 0.1.4-1
- Release v0.1.4
