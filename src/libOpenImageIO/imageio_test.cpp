// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <OpenImageIO/imageio.h>
#include <OpenImageIO/sysutil.h>
#include <OpenImageIO/unittest.h>

using namespace OIIO;


// This binary runs with OPENIMAGEIO_THREADS=-1 in its environment, set by
// CMake, because both thread attributes are resolved once when the library's
// globals are constructed. Nothing here may depend on a different value.
static void
test_exr_threads_keeps_env_sentinel()
{
    print("test_exr_threads_keeps_env_sentinel\n");

    // -1 means "disable OpenEXR's thread pools" and is a value the
    // `exr_threads` setter accepts, so the environment has to deliver it
    // unchanged rather than the core count the general pool falls back to.
    OIIO_CHECK_EQUAL(OIIO::get_int_attribute("exr_threads"), -1);

    // The general pool has no use for a value below 1, so it still reads as
    // the core count.
    OIIO_CHECK_EQUAL(OIIO::get_int_attribute("threads"),
                     int(Sysutil::hardware_concurrency()));
}



int
main(int /*argc*/, char* /*argv*/[])
{
    test_exr_threads_keeps_env_sentinel();

    return unit_test_failures;
}
