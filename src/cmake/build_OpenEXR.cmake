# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO


set_cache (OpenEXR_BUILD_VERSION 3.5.5 "OpenEXR version for local builds")
set_cache (OpenEXR_GIT_REPOSITORY "https://github.com/AcademySoftwareFoundation/OpenEXR"
           "Repo to use" ADVANCED)
set_cache (OpenEXR_GIT_TAG "v${OpenEXR_BUILD_VERSION}"
           "Specific git tag to build" ADVANCED)
set_cache (OpenEXR_GIT_COMMIT "486e238dd28ba6fed22528005b05f9f15bef0cc0"
           "Expected git commit hash corresponding to the tag" ADVANCED)
set_cache (OpenEXR_BUILD_SHARED_LIBS ${LOCAL_BUILD_SHARED_LIBS_DEFAULT}
           "Should a local OpenEXR build, if necessary, build shared libraries" ADVANCED)

string (MAKE_C_IDENTIFIER ${OpenEXR_BUILD_VERSION} OpenEXR_VERSION_IDENT)

# OpenEXR 3.5+ needs zstd. Hand it our zstd's CMake config. Otherwise it falls
# back to pkg-config, and its exported targets then reference a
# PkgConfig::libzstd target that its own config never defines.
if (OpenEXR_BUILD_VERSION VERSION_GREATER_EQUAL 3.5)
    checked_find_package (zstd REQUIRED CONFIG
                          VERSION_MIN 1.5)
    list (APPEND MORE_OpenEXR_CMAKE_ARGS -D zstd_DIR=${zstd_DIR})
endif ()

# OpenEXR 3.4+ uses openjph for HTJ2K. Hand it ours, or else it bundles its
# own copy into OpenEXRCore, unnamespaced, which collides with ours if they
# differ and both are linked statically.
if (OpenEXR_BUILD_VERSION VERSION_GREATER_EQUAL 3.4)
    checked_find_package (openjph VERSION_MIN 0.21.2
                          NO_FP_RANGE_CHECK)
    if (openjph_FOUND AND openjph_DIR)
        # OpenEXR 3.5.4+ retries its search for a newer openjph without
        # openjph_DIR, so also hand it the install prefix as openjph_ROOT.
        cmake_path (GET openjph_DIR PARENT_PATH _openjph_root)
        cmake_path (GET _openjph_root PARENT_PATH _openjph_root)
        cmake_path (GET _openjph_root PARENT_PATH _openjph_root)
        list (APPEND MORE_OpenEXR_CMAKE_ARGS -D openjph_DIR=${openjph_DIR}
                                             -D openjph_ROOT=${_openjph_root})
        # OpenEXR first asks for openjph 0.32, and openjph accepts only the
        # same minor version, so any other 0.32 install would win over a
        # newer one of ours. Hide every other openjph config from OpenEXR.
        # An impossible version lists the candidates without loading any.
        find_package (_oiio_any_openjph 999999 CONFIG QUIET NAMES openjph)
        file (REAL_PATH "${openjph_DIR}" _openjph_dir_real)
        set (_openjph_saved_ignore_path "${CMAKE_IGNORE_PATH}")
        foreach (_cfg IN LISTS _oiio_any_openjph_CONSIDERED_CONFIGS)
            cmake_path (GET _cfg PARENT_PATH _cfg_dir)
            file (REAL_PATH "${_cfg_dir}" _cfg_dir_real)
            if (NOT _cfg_dir_real STREQUAL _openjph_dir_real)
                list (APPEND CMAKE_IGNORE_PATH "${_cfg_dir}")
            endif ()
        endforeach ()
        unset (_oiio_any_openjph_DIR CACHE)
    endif ()
endif ()

# Make OpenEXR use exactly the Imath we found (or built) ourselves. Otherwise
# its own search could settle on a different Imath, or fetch yet another one.
if (Imath_DIR)
    list (APPEND MORE_OpenEXR_CMAKE_ARGS -D Imath_DIR=${Imath_DIR})
endif ()

build_dependency_with_cmake(OpenEXR
    VERSION         ${OpenEXR_BUILD_VERSION}
    GIT_REPOSITORY  ${OpenEXR_GIT_REPOSITORY}
    GIT_TAG         ${OpenEXR_GIT_TAG}
    GIT_COMMIT      ${OpenEXR_GIT_COMMIT}
    CMAKE_ARGS
        -D BUILD_SHARED_LIBS=${OpenEXR_BUILD_SHARED_LIBS}
        -D OPENEXR_FORCE_INTERNAL_DEFLATE=ON
        # Don't built unnecessary parts of OpenEXR
        -D BUILD_TESTING=OFF
        -D BUILD_WEBSITE=OFF
        -D OPENEXR_BUILD_EXAMPLES=OFF
        -D OPENEXR_BUILD_PYTHON=OFF
        -D OPENEXR_BUILD_SHARED_LIBS=OFF
        -D OPENEXR_BUILD_TOOLS=OFF
        -D OPENEXR_BUILD_WEBSITE=OFF
        -D OPENEXR_INSTALL_DOCS=OFF
        -D OPENEXR_INSTALL_PKG_CONFIG=OFF
        -D OPENEXR_INSTALL_TOOLS=OFF
        # Give the library a custom name and symbol namespace so it can't
        # conflict with any others in the system or linked into the same app.
        -D OPENEXR_NAMESPACE_CUSTOM=1
        -D ILMTHREAD_NAMESPACE_CUSTOM=1
        -D IEX_NAMESPACE_CUSTOM=1
        -D OPENEXR_INTERNAL_IMF_NAMESPACE=${PROJ_NAMESPACE_V}_Imf_${OpenEXR_VERSION_IDENT}
        -D ILMTHREAD_INTERNAL_NAMESPACE=${PROJ_NAMESPACE_V}_IlmThread_${OpenEXR_VERSION_IDENT}
        -D Iex_INTERNAL_NAMESPACE=${PROJ_NAMESPACE_V}_Iex_${OpenEXR_VERSION_IDENT}
        -D OPENEXR_LIB_SUFFIX=_v${OpenEXR_VERSION_IDENT}_${PROJ_NAMESPACE_V}
        ${MORE_OpenEXR_CMAKE_ARGS}
    )

if (DEFINED _openjph_saved_ignore_path)
    set (CMAKE_IGNORE_PATH "${_openjph_saved_ignore_path}")
    unset (_openjph_saved_ignore_path)
endif ()


# Signal to caller that we need to find again at the installed location
set (OpenEXR_REFIND TRUE)
set (OpenEXR_REFIND_ARGS CONFIG)
set (OpenEXR_REFIND_VERSION ${OpenEXR_BUILD_VERSION})

if (OpenEXR_BUILD_SHARED_LIBS)
    install_local_dependency_libs (OpenEXR OpenEXR)
    install_local_dependency_libs (OpenEXR IlmThread)
    install_local_dependency_libs (OpenEXR Iex)
endif ()

unset (MORE_OpenEXR_CMAKE_ARGS)
