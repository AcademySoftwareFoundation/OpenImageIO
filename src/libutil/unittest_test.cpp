// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <cstdlib>
#include <stdexcept>

#include <OpenImageIO/dassert.h>
#include <OpenImageIO/unittest.h>

using namespace OIIO;

int
main(int /*argc*/, char* /*argv*/[])
{
    OIIO_CHECK_DEATH(std::abort());
    int a = 1, b = 2;
    OIIO_CHECK_DEATH({
        if (a + b == 3)
            std::abort();
    });
#if OIIO_ASSERTION_RESPONSE_DEFAULT >= OIIO_ASSERTION_RESPONSE_ENFORCE
    OIIO_CHECK_DEATH(OIIO_CONTRACT_ASSERT(false));
#endif
#if OIIO_HAS_CHECK_DEATH
    auto chk = [](auto&& fn) {
        return OIIO::pvt::check_death(fn, "neg", __FILE__, __LINE__, false);
    };
    OIIO_CHECK_FALSE(chk([]() {}));
    OIIO_CHECK_FALSE(chk([]() { std::exit(1); }));
    OIIO_CHECK_FALSE(chk([]() { throw std::runtime_error("x"); }));
#endif
    return unit_test_failures;
}
