# The graphical presentation layer: the window, its widgets and its own
# preference file. It links the back end through muslimtify_core and includes
# only muslimtify.h, json.h and the platform interface headers from include/.

set(CCOMPOSE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CCOMPOSE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CCOMPOSE_INSTALL OFF CACHE BOOL "" FORCE)
# ccompose v0.1.10 and the raylib 5.5 it builds on are vendored, so the GUI builds
# offline, as the Debian PPA and Fedora COPR builders require. raylib always comes
# from vendor/, never from a system install of another version.
#
# Both are linked into muslimtify-gui and never installed, so they must be static
# even where the distro builds with -DBUILD_SHARED_LIBS=ON, as Fedora's %cmake does.
set(BUILD_SHARED_LIBS OFF)
# raylib asks for CMake 3.5, whose option() would drop the variable above for the
# cache entry. Policy CMP0077 NEW makes its option() respect it.
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
# raylib asks for CMake 3.5, which CMake warns it will drop. Raising raylib's
# policy version to 3.10, the oldest still supported, keeps that warning out.
set(CMAKE_POLICY_VERSION_MINIMUM 3.10)
# EXCLUDE_FROM_ALL keeps raylib's install rules, its headers, static library and
# CMake package, out of the install. It still builds as the GUI's dependency.
add_subdirectory(${PROJECT_SOURCE_DIR}/vendor/raylib ${CMAKE_CURRENT_BINARY_DIR}/raylib
    EXCLUDE_FROM_ALL)
unset(CMAKE_POLICY_VERSION_MINIMUM)

# ccompose looks raylib up with find_package and fetches it from GitHub when that
# fails. A package config that only reports the raylib target above keeps it on
# the vendored one.
set(_raylib_pkg ${CMAKE_CURRENT_BINARY_DIR}/raylib-package)
file(WRITE ${_raylib_pkg}/raylib-config.cmake
    "# The raylib target comes from vendor/raylib, added by src/gui/CMakeLists.txt.\n")
file(WRITE ${_raylib_pkg}/raylib-config-version.cmake
    "set(PACKAGE_VERSION 5.5)\n"
    "set(PACKAGE_VERSION_COMPATIBLE TRUE)\n"
    "if(PACKAGE_FIND_VERSION VERSION_EQUAL PACKAGE_VERSION)\n"
    "  set(PACKAGE_VERSION_EXACT TRUE)\n"
    "endif()\n")
set(raylib_DIR ${_raylib_pkg} CACHE PATH "" FORCE)

set(CCOMPOSE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CCOMPOSE_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(CCOMPOSE_INSTALL OFF CACHE BOOL "" FORCE)
set(FETCHCONTENT_SOURCE_DIR_CCOMPOSE ${PROJECT_SOURCE_DIR}/vendor/ccompose
    CACHE PATH "" FORCE)
FetchContent_Declare(ccompose
    GIT_REPOSITORY https://github.com/rizukirr/ccompose.git
    GIT_TAG v0.1.10
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(ccompose)

add_library(muslimtify_gui_lib OBJECT
    tokens/palette.c
    theme/theme.c
    theme/fonts.c
    core/gui_config.c
    astro/astro.c
    app/app.c
    app/actions.c
    app/parse.c
    atoms/text.c
    atoms/button.c
    atoms/chip.c
    atoms/toggle.c
    atoms/divider.c
    atoms/text_field.c
    molecules/segmented.c
    molecules/field.c
    molecules/stepper.c
    molecules/dropdown.c
    molecules/date_picker.c
    molecules/toast.c
    molecules/section_header.c
    organisms/sky_dial.c
    organisms/topbar.c
    organisms/prayer_list.c
    organisms/week_column.c
    organisms/offsets_bar.c
    organisms/notifications_table.c
    organisms/sound_card.c
    organisms/location_card.c
    organisms/calculation_card.c
    organisms/service_card.c
    screens/today.c
    screens/week.c
    screens/preferences.c
)
muslimtify_set_target_defaults(muslimtify_gui_lib)
# The GUI's own headers, for the binary and for anything that links this target.
target_include_directories(muslimtify_gui_lib PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR})

# The OBJECT library links neither, so it takes their headers by hand. raylib's
# are needed for rlgl.h, and must come before a system raylib of another version.
foreach(_dep ccompose raylib)
    get_target_property(_dep_inc ${_dep} INTERFACE_INCLUDE_DIRECTORIES)
    if(_dep_inc)
        target_include_directories(muslimtify_gui_lib SYSTEM PUBLIC ${_dep_inc})
    endif()
endforeach()

if(WIN32)
    # A window program: no console opens beside it. The resource is its icon.
    configure_file(muslimtify-gui.rc.in ${CMAKE_CURRENT_BINARY_DIR}/muslimtify-gui.rc @ONLY)
    add_executable(muslimtify-gui WIN32 main.c ${CMAKE_CURRENT_BINARY_DIR}/muslimtify-gui.rc)
    if(MSVC)
        # Keep main() as the entry point rather than WinMain.
        target_link_options(muslimtify-gui PRIVATE /ENTRY:mainCRTStartup)
    endif()
else()
    add_executable(muslimtify-gui main.c)
endif()
muslimtify_set_target_defaults(muslimtify-gui)

# ccompose's declarative macros rely on compound literals and designated
# initialisers in ways the strict warning set rejects.
foreach(target muslimtify_gui_lib muslimtify-gui)
    if(CMAKE_C_COMPILER_ID STREQUAL "Clang")
        target_compile_options(${target} PRIVATE -Wno-c2y-extensions)
    endif()
    if(MSVC)
        # app.c uses <stdatomic.h>, which MSVC gates behind this flag.
        target_compile_options(${target} PRIVATE /experimental:c11atomics)
    else()
        target_compile_options(
            ${target} PRIVATE -Wno-pedantic -Wno-missing-braces)
    endif()
endforeach()

if(WIN32)
    target_include_directories(muslimtify-gui PRIVATE
        ${curl_SOURCE_DIR}/include)
    target_link_libraries(muslimtify-gui PRIVATE
        muslimtify_gui_lib
        muslimtify_core
        ccompose
        ole32
        runtimeobject CURL::libcurl)
else()
    target_include_directories(muslimtify-gui PRIVATE
        ${LIBNOTIFY_INCLUDE_DIRS} ${LIBCURL_INCLUDE_DIRS})
    target_link_libraries(muslimtify-gui PRIVATE
        muslimtify_gui_lib
        muslimtify_core
        ccompose
        ${LIBNOTIFY_LIBRARIES}
        ${LIBCURL_LIBRARIES} m)
endif()

install(TARGETS muslimtify-gui DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT gui)

# Everything the GUI installs is in the gui component, so packages can split it
# off: cmake --install build --component gui.

# fonts.c looks these up under <prefix>/share/muslimtify/fonts.
install(DIRECTORY ${PROJECT_SOURCE_DIR}/assets/fonts/
    DESTINATION ${CMAKE_INSTALL_DATADIR}/muslimtify/fonts
    COMPONENT gui
    FILES_MATCHING PATTERN "*.ttf"
    PATTERN "OFL.txt")

# topbar.c looks the icon up under <prefix>/share/muslimtify.
install(FILES ${PROJECT_SOURCE_DIR}/assets/muslimtify.png
    DESTINATION ${CMAKE_INSTALL_DATADIR}/muslimtify COMPONENT gui)

# The app launcher entry: users see "Muslimtify", backed by muslimtify-gui. The
# icon it names is installed by the top-level CMakeLists.txt. On Windows the
# installer makes the Start menu shortcut instead.
if(NOT WIN32)
    install(FILES ${PROJECT_SOURCE_DIR}/assets/desktop/muslimtify.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications COMPONENT gui)
endif()
