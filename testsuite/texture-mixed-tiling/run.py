#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO


# Regression test: MIP-mapped TIFF textures whose levels mix tiled and
# striped storage overflowed the ImageCache tile buffer. Each file holds the
# same pixels as the all-tiled control, so the textures must match. Repeat
# with autotile on to exercise the per-level tile-row emulation path.
redirect = " >> out.txt 2>&1 "

for f in [ "tiled-then-tiled", "tiled-then-strip", "strip-then-tiled" ] :
    command += testtex_command ("src/" + f + ".tif",
                                extraargs = "-res 32 32 -d uint8 -o " + f + ".tif",
                                silent = True)
for f in [ "tiled-then-strip", "strip-then-tiled" ] :
    command += testtex_command ("src/" + f + ".tif",
                                extraargs = "--autotile 16 -res 32 32 -d uint8 -o " + f + "-autotile.tif",
                                silent = True)
for f in [ "tiled-then-strip", "strip-then-tiled" ] :
    command += diff_command (f + ".tif", "tiled-then-tiled.tif")
    command += diff_command (f + "-autotile.tif", "tiled-then-tiled.tif")

outputs = [ "out.txt" ]
