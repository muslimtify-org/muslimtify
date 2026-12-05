# Package a prebuilt ccompose SDK from a finished build tree.
#
#   cmake -DSOURCE_DIR=. -DBUILD_DIR=build -DPLATFORM=linux-x86_64 \
#         -DVERSION=v0.2.0 -DOUT_DIR=dist -P cmake/package-sdk.cmake
#
# PLATFORM picks the system libraries the SDK's CMake package links:
# linux-*, macos-*, windows-*-msvc or windows-*-mingw. The build must use
# a raylib fetched by ccompose (-DCMAKE_DISABLE_FIND_PACKAGE_raylib=ON) so
# its static library lands in BUILD_DIR/lib and ships with the SDK.
#
# Produces OUT_DIR/ccompose-<VERSION>-<PLATFORM>/ and an archive next to it:
# .zip for windows-*, .tar.gz otherwise.

foreach(var SOURCE_DIR BUILD_DIR PLATFORM VERSION OUT_DIR)
    if(NOT DEFINED ${var})
        message(FATAL_ERROR "package-sdk: -D${var}=... is required")
    endif()
endforeach()

get_filename_component(SOURCE_DIR "${SOURCE_DIR}" ABSOLUTE)
get_filename_component(BUILD_DIR "${BUILD_DIR}" ABSOLUTE)
get_filename_component(OUT_DIR "${OUT_DIR}" ABSOLUTE)

set(name "ccompose-${VERSION}-${PLATFORM}")
set(root "${OUT_DIR}/${name}")
file(REMOVE_RECURSE "${root}")

# Exactly one match, or the build tree is not what this script expects.
function(find_one out dir)
    file(GLOB_RECURSE found ${ARGN})
    list(LENGTH found n)
    if(NOT n EQUAL 1)
        message(FATAL_ERROR "package-sdk: expected one ${ARGN} under ${dir}, found ${n}: ${found}")
    endif()
    set(${out} "${found}" PARENT_SCOPE)
endfunction()

find_one(ccompose_lib "${BUILD_DIR}/lib"
    "${BUILD_DIR}/lib/*ccompose.a" "${BUILD_DIR}/lib/*ccompose.lib")
find_one(raylib_lib "${BUILD_DIR}/lib"
    "${BUILD_DIR}/lib/*raylib.a" "${BUILD_DIR}/lib/*raylib.lib")
set(raylib_src "${BUILD_DIR}/_deps/raylib-src")

get_filename_component(ccompose_name "${ccompose_lib}" NAME)
get_filename_component(raylib_name "${raylib_lib}" NAME)

file(COPY "${ccompose_lib}" "${raylib_lib}" DESTINATION "${root}/lib")
file(COPY
    "${SOURCE_DIR}/include/ccompose.h"
    "${SOURCE_DIR}/include/ccompose"
    "${SOURCE_DIR}/include/clay.h"
    "${SOURCE_DIR}/renderer/raylib/raylib.h"
    "${SOURCE_DIR}/renderer/raylib/raymath.h"
    DESTINATION "${root}/include")

file(MAKE_DIRECTORY "${root}/licenses")
file(COPY_FILE "${SOURCE_DIR}/LICENSE" "${root}/licenses/ccompose.txt")
file(COPY_FILE "${raylib_src}/LICENSE" "${root}/licenses/raylib.txt")
# Clay's zlib license is the comment block at the end of clay.h.
file(STRINGS "${SOURCE_DIR}/include/clay.h" clay_lines)
list(FIND clay_lines "LICENSE" at)
if(at EQUAL -1)
    message(FATAL_ERROR "package-sdk: no LICENSE block found in clay.h")
endif()
list(SUBLIST clay_lines ${at} -1 clay_license)
list(JOIN clay_license "\n" clay_license)
file(WRITE "${root}/licenses/clay.txt" "${clay_license}\n")

# System libraries raylib needs, per platform.
if(PLATFORM MATCHES "^linux-")
    set(system_libs "GL;m;pthread;dl;rt;X11")
    set(flags "-lccompose -lraylib -lGL -lm -lpthread -ldl -lrt -lX11")
elseif(PLATFORM MATCHES "^macos-")
    set(system_libs "-framework Cocoa;-framework IOKit;-framework CoreVideo;-framework CoreAudio;-framework OpenGL")
    set(flags "-lccompose -lraylib -framework Cocoa -framework IOKit -framework CoreVideo -framework CoreAudio -framework OpenGL")
elseif(PLATFORM MATCHES "^windows-.*-msvc$")
    set(system_libs "opengl32;gdi32;winmm;user32;shell32")
    set(flags "ccompose.lib raylib.lib opengl32.lib gdi32.lib winmm.lib user32.lib shell32.lib")
elseif(PLATFORM MATCHES "^windows-.*-mingw$")
    set(system_libs "opengl32;gdi32;winmm")
    set(flags "-lccompose -lraylib -lopengl32 -lgdi32 -lwinmm")
else()
    message(FATAL_ERROR "package-sdk: unknown PLATFORM ${PLATFORM}")
endif()

string(REGEX REPLACE "^v" "" pkg_version "${VERSION}")
if(NOT pkg_version MATCHES "^[0-9]+\\.[0-9]+\\.[0-9]+$")
    set(pkg_version "0.0.0")
endif()

file(WRITE "${root}/lib/cmake/ccompose/ccomposeConfig.cmake" "\
# ccompose ${VERSION} prebuilt SDK for ${PLATFORM}.
# Provides ccompose::ccompose (with raylib bundled as ccompose::raylib).
get_filename_component(_ccompose_root \"\${CMAKE_CURRENT_LIST_DIR}/../../..\" ABSOLUTE)

if(NOT TARGET ccompose::raylib)
    add_library(ccompose::raylib STATIC IMPORTED)
    set_target_properties(ccompose::raylib PROPERTIES
        IMPORTED_LOCATION \"\${_ccompose_root}/lib/${raylib_name}\"
        INTERFACE_INCLUDE_DIRECTORIES \"\${_ccompose_root}/include\"
        INTERFACE_LINK_LIBRARIES \"${system_libs}\")
endif()

if(NOT TARGET ccompose::ccompose)
    add_library(ccompose::ccompose STATIC IMPORTED)
    set_target_properties(ccompose::ccompose PROPERTIES
        IMPORTED_LOCATION \"\${_ccompose_root}/lib/${ccompose_name}\"
        INTERFACE_INCLUDE_DIRECTORIES \"\${_ccompose_root}/include\"
        INTERFACE_LINK_LIBRARIES ccompose::raylib)
endif()

unset(_ccompose_root)
")

file(WRITE "${root}/lib/cmake/ccompose/ccomposeConfigVersion.cmake" "\
set(PACKAGE_VERSION \"${pkg_version}\")
# 0.x: a request is met by the same major.minor at the same or a newer patch.
if(NOT PACKAGE_FIND_VERSION)
    set(PACKAGE_VERSION_COMPATIBLE TRUE)
elseif(PACKAGE_VERSION VERSION_LESS PACKAGE_FIND_VERSION)
    set(PACKAGE_VERSION_COMPATIBLE FALSE)
else()
    string(REGEX MATCH \"^[0-9]+\\\\.[0-9]+\" _ccompose_have \"\${PACKAGE_VERSION}\")
    if(\"\${PACKAGE_FIND_VERSION_MAJOR}.\${PACKAGE_FIND_VERSION_MINOR}\" STREQUAL _ccompose_have)
        set(PACKAGE_VERSION_COMPATIBLE TRUE)
    else()
        set(PACKAGE_VERSION_COMPATIBLE FALSE)
    endif()
    unset(_ccompose_have)
endif()
if(PACKAGE_FIND_VERSION STREQUAL PACKAGE_VERSION)
    set(PACKAGE_VERSION_EXACT TRUE)
endif()
")

file(WRITE "${root}/README.md" "\
# ccompose ${VERSION} SDK, ${PLATFORM}

Prebuilt static libraries and headers. raylib 5.5 is bundled, so nothing else needs installing.

    include/   ccompose.h, ccompose/*.h, clay.h, raylib.h, raymath.h
    lib/       ${ccompose_name}, ${raylib_name}, cmake/ccompose/
    licenses/  ccompose (MIT), raylib (zlib), Clay (zlib)

## CMake

    find_package(ccompose REQUIRED)
    target_link_libraries(my_app PRIVATE ccompose::ccompose)

Configure with `-DCMAKE_PREFIX_PATH=/path/to/${name}`. A cross-compiling toolchain that limits package search to its sysroot ignores that path: pass `-Dccompose_DIR=/path/to/${name}/lib/cmake/ccompose` instead.

## Other build systems

Add `include/` to the include path and `lib/` to the library path, then link:

    ${flags}

Docs: https://rizukirr.github.io/ccompose-web/
")

if(PLATFORM MATCHES "^windows-")
    set(archive "${OUT_DIR}/${name}.zip")
    set(tar_args cf "${archive}" --format=zip)
else()
    set(archive "${OUT_DIR}/${name}.tar.gz")
    set(tar_args czf "${archive}")
endif()
file(REMOVE "${archive}")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E tar ${tar_args} "${name}"
    WORKING_DIRECTORY "${OUT_DIR}"
    RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "package-sdk: archiving failed (${rc})")
endif()
message(STATUS "package-sdk: wrote ${archive}")
