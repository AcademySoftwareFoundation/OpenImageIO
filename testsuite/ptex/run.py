#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO


# Capture stderr too, so the error messages from the malformed-header
# regression reads below land in out.txt and are checked against the ref.
redirect = " >> out.txt 2>&1 "

imagedir = "src"
# tiled.ptx has faces that are tiled (differently at each MIP level), untiled,
# constant at one MIP level, and constant overall. See src/make_tiled_ptex.py.
files = [ "triangle.ptx", "tiled.ptx" ]
for f in files:
    command += info_command (imagedir + "/" + f, extraargs="--stats")

# The hash above covers only the top MIP level, so also check the pixels of
# the reduced levels that are tiled differently than it is: stored with
# fewer tiles, stored untiled, stored with another tile size, and generated.
for (face, mip) in [ (0, 1), (0, 2), (1, 1), (1, 2) ] :
    levelname = "tiled-face{}-mip{}.tif".format(face, mip)
    command += oiiotool ("src/tiled.ptx --subimage {} --selectmip {} -d uint8 --scanline -o {}"
                         .format(face, mip, levelname))
    command += info_command (levelname, verbose=False)

# Regression tests for malformed/hostile headers. PtexInput validates the
# fixed 64-byte header before handing the file to the Ptex library, so each of
# these must be rejected cleanly (no crash, no over-allocation). See
# src/make_malformed_ptex.py for how the fixtures are generated.
for f in [ "truncated-header.ptx", "bad-magic.ptx", "bad-levelinfo.ptx",
           "bomb-metadata.ptx", "bomb-leveldata.ptx", "bad-nfaces.ptx" ]:
    command += info_command ("src/" + f, verbose=False, failureok=True)

# Pixels that fail to decompress must be an error, not garbage. For a tile,
# it is a read error. An untiled face is decoded when it is seeked to, so its
# failure looks like the end of the subimages.
command += info_command ("src/corrupt-tile.ptx", verbose=False, failureok=True)
command += info_command ("src/corrupt-face.ptx", verbose=False, failureok=True)
