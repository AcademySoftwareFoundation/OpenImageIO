// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#pragma once

// For source files that are compiled once for each ABI version of the classes
// they implement. OIIO_BUILD_ABI says which: 303 for v3_3 (the default), or 301
// for v3_1. Use `#if OIIO_BUILD_ABI >= 303` where they need to differ.

#include <OpenImageIO/oiioversion.h>

#ifndef OIIO_BUILD_ABI
#    define OIIO_BUILD_ABI 303
#endif

#if OIIO_BUILD_ABI == 301
#    define OIIO_ABI_NS              v3_1
#    define OIIO_NAMESPACE_ABI_BEGIN OIIO_NAMESPACE_3_1_BEGIN
#    define OIIO_NAMESPACE_ABI_END   OIIO_NAMESPACE_3_1_END
#elif OIIO_BUILD_ABI == 303
#    define OIIO_ABI_NS              v3_3
#    define OIIO_NAMESPACE_ABI_BEGIN OIIO_NAMESPACE_3_3_BEGIN
#    define OIIO_NAMESPACE_ABI_END   OIIO_NAMESPACE_3_3_END
#else
#    error "Unknown OIIO_BUILD_ABI"
#endif
