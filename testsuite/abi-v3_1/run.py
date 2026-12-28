#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO


command += run_app("cmake " + test_source_dir + " -DCMAKE_BUILD_TYPE=Release >> build.txt 2>&1", silent=True)
command += run_app("cmake --build . --config Release >> build.txt 2>&1", silent=True)
prefix = "Release\\" if platform.system() == 'Windows' else "./"
for app in [ "abi-v3_1", "default-abi-301", "default-abi-302" ] :
    command += run_app(prefix + app)
