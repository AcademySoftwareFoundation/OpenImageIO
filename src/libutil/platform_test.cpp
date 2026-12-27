// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO


#include <OpenImageIO/platform.h>
#include <OpenImageIO/unittest.h>

using namespace OIIO;



static constexpr int
halve(int x)
{
    OIIO_ASSUME(x >= 0);
    return x / 2;
}



// A false assumption is undefined behavior, so only check that true ones
// compile and don't alter results.
static void
test_assume()
{
    static_assert(halve(12) == 6);  // usable in constexpr

    // Must act as a single statement
    int n = halve(6);
    if (n > 5)
        OIIO_ASSUME(n > 4);
    else
        OIIO_ASSUME(n <= 5);
    OIIO_CHECK_EQUAL(n, 3);
}



int
main(int /*argc*/, char* /*argv*/[])
{
    test_assume();
    return unit_test_failures;
}
