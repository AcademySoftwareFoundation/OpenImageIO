#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

from __future__ import annotations

import OpenImageIO as oiio


# 5 frames: the first fills the canvas, the rest are smaller translucent
# rectangles that partly overlap, so a skipped or repeated frame shows.
filename = "src/anim-overlap.webp"
nframes = 5


def read_frame (input, subimage) :
    ok = input.seek_subimage (subimage, 0)
    pixels = input.read_image (subimage, 0, 0, 4, oiio.UINT8)
    if not ok or pixels is None :
        return None
    return pixels.tobytes()


def test_order (name, order, frames) :
    print (name)
    input = oiio.ImageInput.open (filename)
    for s in order :
        print ("  subimage", s, "pixels match:",
               read_frame (input, s) == frames[s])
    input.close()


try:
    # Reference: each frame read right after the one before it
    input = oiio.ImageInput.open (filename)
    frames = [ read_frame (input, s) for s in range (nframes) ]
    print ("All frames read and differ:",
           None not in frames and len (set (frames)) == nframes)
    print ("Nonexistent frame rejected:", not input.seek_subimage (nframes, 0))
    input.geterror()
    print ("Last frame still readable:",
           read_frame (input, nframes - 1) == frames[-1])
    input.close()

    test_order ("Skip forward:", [0, 2, 4], frames)
    test_order ("Start past the first:", [3, 4], frames)
    test_order ("Backward:", [4, 3, 1, 0], frames)
    test_order ("Mixed:", [2, 0, 3, 3, 1, 4], frames)

    print ("Seek without reading, then return:")
    input = oiio.ImageInput.open (filename)
    read_frame (input, 2)
    input.seek_subimage (4, 0)
    print ("  subimage 2 pixels match:", read_frame (input, 2) == frames[2])
    input.seek_subimage (0, 0)
    print ("  subimage 3 pixels match:", read_frame (input, 3) == frames[3])
    input.close()
    print ("Done.")
except Exception as detail:
    print ("Unknown exception:", detail)
