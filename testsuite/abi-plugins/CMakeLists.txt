# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

cmake_minimum_required (VERSION 3.15)
project (abi-plugins
         LANGUAGES CXX)

if (NOT CMAKE_BUILD_TYPE)
    set (CMAKE_BUILD_TYPE "Release")
endif ()

set (CMAKE_CXX_STANDARD 17 CACHE STRING "C++ standard to prefer (17, 20, etc.)")
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

find_package (OpenImageIO CONFIG REQUIRED)
find_package (Threads REQUIRED)

# Special for OIIO testsuite when running in sanitize mode
if (DEFINED ENV{SANITIZE})
    add_compile_options (-fsanitize=$ENV{SANITIZE})
    add_link_options (-fsanitize=$ENV{SANITIZE})
endif ()

# This has to match Plugin::plugin_extension()
if (WIN32)
    set (plugin_suffix ".imageio.dll")
else ()
    set (plugin_suffix ".imageio.so")
endif ()

# Build the same source as plugins with different ABI versions
function (add_test_plugin name abi version)
    add_library (${name} MODULE src/plugin.cpp)
    target_link_libraries (${name} PRIVATE OpenImageIO::OpenImageIO)
    target_compile_definitions (${name} PRIVATE
                                ABITEST_NAME=${name}
                                ABITEST_ABI=abitest::${abi}
                                ABITEST_VERSION=${version})
    # The generator expression keeps multi-config generators from appending a
    # per-configuration subdirectory.
    set_target_properties (${name} PROPERTIES
                           PREFIX "" SUFFIX "${plugin_suffix}"
                           LIBRARY_OUTPUT_DIRECTORY "$<1:${CMAKE_BINARY_DIR}>")
endfunction ()

add_test_plugin (abiold Old OIIO_PLUGIN_VERSION_3_1)
add_test_plugin (abinew New OIIO_PLUGIN_VERSION_3_3)
add_test_plugin (abibad Old 26)
if (DEFINED ENV{SANITIZE})
    # On macOS, ASan doesn't forget the globals of an unloaded library, and
    # reports an ODR violation when the next plugin loads at the same address.
    target_compile_options (abibad PRIVATE -fno-sanitize=all)
endif ()

add_executable (abi-plugins src/main.cpp)
target_link_libraries (abi-plugins
                       PRIVATE OpenImageIO::OpenImageIO Threads::Threads)
