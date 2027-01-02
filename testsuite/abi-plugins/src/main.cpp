// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <iostream>

#include "abitest.h"

using namespace abitest;

int
main()
{
    OIIO::attribute("plugin_searchpath", ".");
    std::cout << "v3_1 API, old plugin" << std::endl;
    check_format<Old>("abiold", "abinew", "oo_");
    std::cout << "v3_1 API, new plugin" << std::endl;
    check_format<Old>("abinew", "abiold", "on_");
    std::cout << "v3_3 API, old plugin" << std::endl;
    check_format<New>("abiold", "abinew", "no_");
    std::cout << "v3_3 API, new plugin" << std::endl;
    check_format<New>("abinew", "abiold", "nn_");
    std::cout << "Unsupported plugin version" << std::endl;
    OIIO_CHECK_ASSERT(!ImageOutput::create("abibad"));
    OIIO_CHECK_ASSERT(!is_imageio_format_name("abibad"));
    (void)OIIO::geterror();
    std::cout << "Done, " << unit_test_failures << " failures" << std::endl;
    return unit_test_failures != 0;
}
