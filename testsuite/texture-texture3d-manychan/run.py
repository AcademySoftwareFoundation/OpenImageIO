#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO


redirect = ">> out.txt 2>&1"

# Volume with more channels than the default max_tile_channels (6), so lookups
# of a channel subset cache narrowed tiles. Look up 3 channels, not 4, so that
# striding by the file's 8 channels can't land on the right channel by luck.
vol = '"vol.null?RES=8x8x4&TILE=8x8x4&CHANNELS=8&TYPE=float&PIXEL=1,2,3,4,5,6,7,8"'
command += testtex_command("-res 32 32 --nowarp -nchannels 3 "
                           "-interpmode 0 --no-gettextureinfo "
                           + vol + " -o closest.exr")
command += testtex_command("-res 32 32 --nowarp -nchannels 3 "
                           "-interpmode 1 --no-gettextureinfo "
                           + vol + " -o bilinear.exr")

outputs = [ "closest.exr", "bilinear.exr", "out.txt" ]
