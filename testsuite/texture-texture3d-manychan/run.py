#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO


redirect = ">> out.txt 2>&1"

# Volume with more channels than the default max_tile_channels (6), so lookups
# of a channel subset cache narrowed tiles.
command += testtex_command("-res 32 32 --nowarp -nchannels 4 "
                           "-interpmode 0 --no-gettextureinfo "
                           "src/vol-8ch.fits -o closest.exr")
command += testtex_command("-res 32 32 --nowarp -nchannels 4 "
                           "-interpmode 1 --no-gettextureinfo "
                           "src/vol-8ch.fits -o bilinear.exr")

outputs = [ "closest.exr", "bilinear.exr", "out.txt" ]
