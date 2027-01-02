// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include "abitest.h"

// Compiled once per plugin, with these defined:
//   ABITEST_ABI      abitest::Old or abitest::New
//   ABITEST_NAME     the format name
//   ABITEST_VERSION  the plugin version it claims

#define CAT_(a, b)  a##b
#define CAT(a, b)   CAT_(a, b)
#define SYM(suffix) CAT(ABITEST_NAME, suffix)

extern "C" {

OIIO_EXPORT int SYM(_imageio_version) = ABITEST_VERSION;

OIIO_EXPORT const char*
SYM(_imageio_library_version)()
{
    return nullptr;
}

OIIO_EXPORT ABITEST_ABI::Input*
SYM(_input_imageio_create)()
{
    return abitest::TestInput<ABITEST_ABI>::create();
}

OIIO_EXPORT const char* SYM(_input_extensions)[] = { nullptr };

OIIO_EXPORT ABITEST_ABI::Output*
SYM(_output_imageio_create)()
{
    return abitest::TestOutput<ABITEST_ABI>::create();
}

OIIO_EXPORT const char* SYM(_output_extensions)[] = { nullptr };
}
