#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

from __future__ import annotations

import OpenImageIO as oiio


# crash-subimage-seek-fail.tif holds two subimages: a 1x1 uint8 image whose
# single pixel is 17, followed by a 1048577x1 image that is a hair over the
# default limits:resolution, so it parses but seek_subimage() rejects it.
filename = "src/crash-subimage-seek-fail.tif"
sub0_value = 17


# A subimage that seek_subimage() rejects must not leave the reader claiming
# to still be on the subimage it was on before. If it does, seeking back
# takes the "we're already there" early out without repositioning the file,
# and the reads that follow use the rejected subimage's spec to fill a
# buffer sized for the old one.
def test_seek_back_after_rejection () :
    print ("Testing seek back after a rejected subimage:")
    input = oiio.ImageInput.open (filename)
    print ("  opened:", input is not None)
    # Probe subimage 1, then go back to 0 and read it -- the usual way to
    # find out how many subimages a file has.
    print ("  seek to subimage 1 rejected:", not input.seek_subimage (1, 0))
    input.geterror()
    # No subimage is current now, so spec() must not still describe the one
    # that was refused -- callers size buffers from it.
    spec = input.spec()
    print ("  spec after rejection is empty:", (spec.width, spec.height) == (0, 0))
    print ("  seek back to subimage 0 ok:", input.seek_subimage (0, 0))
    spec = input.spec()
    print ("  spec is subimage 0's:", (spec.width, spec.height) == (1, 1))
    pixels = input.read_image (oiio.UINT8)
    print ("  read_image shape:", pixels.shape)
    print ("  read_image value:", int (pixels[0][0][0]),
           "(expected", str (sub0_value) + ")")
    input.close()
    print ("")


# ImageCache enumerates the subimages itself, hits the same rejection, and
# then reads subimage 0 through the ImageInput it kept.
def test_imagecache_after_rejection () :
    print ("Testing ImageCache read after a rejected subimage:")
    ic = oiio.ImageCache (shared=False)
    pixels = ic.get_pixels (filename, 0, 0, oiio.ROI (0, 1, 0, 1, 0, 1, 0, 1),
                            oiio.UINT8)
    print ("  get_pixels ok:", pixels is not None)
    print ("  get_pixels value:", int (pixels[0][0][0]),
           "(expected", str (sub0_value) + ")")
    print ("")


# YCbCr strips are decoded by libtiff's RGBA interface, a whole image at a
# time. If any strip is past the end of the file, the decode must fail, and
# must not leave a buffer that later reads take for good pixels. Nor should
# later reads repeat the decode, so they have a different error.
def test_scanline_after_rgba_failure (filename) :
    print ("Testing scanline reads after a failed RGBA decode:", filename)
    input = oiio.ImageInput.open ("src/" + filename)
    for y in range(2) :
        pixels = input.read_scanline (y, 0, oiio.UINT8)
        print ("  scanline", y, "rejected:", pixels is None)
        err = input.geterror()
    print ("  error:", err)
    input.close()
    print ("")


# Old-style JPEG may omit StripOffsets, and must still be readable.
def test_ojpeg_without_offsets () :
    print ("Testing old-style JPEG without StripOffsets:")
    input = oiio.ImageInput.open ("src/ojpeg-no-strip-offsets.tif")
    pixels = input.read_image (0, 0, 0, 3, oiio.UINT8)
    print ("  read ok:", pixels is not None)
    # Solid color (204,77,26); allow for JPEG decoder differences
    print ("  pixels ok:", pixels is not None
           and bool ((abs (pixels.astype(int) - [204, 77, 26]) <= 3).all()))
    input.close()
    print ("")


# Strip 1 (scanlines 4-7) is missing. Failing on it must not spoil a later
# read of a strip that is present.
def test_scanline_after_missing_strip () :
    print ("Testing scanline read after a missing strip:")
    input = oiio.ImageInput.open ("src/lzw-missing-strip1.tif")
    print ("  scanlines 0-7 rejected:",
           input.read_scanlines (0, 8, 0, 0, 1, oiio.UINT8) is None)
    input.geterror()
    print ("  scanline 0 ok:", input.read_scanline (0, 0, oiio.UINT8) is not None)
    input.close()
    print ("")


# CIELAB is also decoded by the RGBA interface. Scanline reads of a tiled file
# must check its tiles, even if there is a (meaningless) RowsPerStrip tag.
def test_rgba_tiled_scanlines () :
    print ("Testing scanline reads of tiled RGBA-interface files:")
    input = oiio.ImageInput.open ("src/rgba-tiled-rowsperstrip.tif")
    print ("  intact file ok:",
           input.read_scanline (0, 0, oiio.UINT8) is not None)
    input.close()
    input = oiio.ImageInput.open ("src/rgba-tiled-missing-tile1.tif")
    print ("  missing tile rejected:",
           input.read_scanline (0, 0, oiio.UINT8) is None)
    print ("  error:", input.geterror())
    input.close()
    print ("")


# A tile read must not leave its pixels where a scanline read would take them
# for the whole image.
def test_rgba_scanline_after_tile () :
    print ("Testing scanline read after tile read, RGBA interface:")
    input = oiio.ImageInput.open ("src/rgba-tiled-rowsperstrip.tif")
    print ("  tile ok:", input.read_tile (0, 0, 0, oiio.UINT8) is not None)
    after_tile = input.read_scanline (63, 0, oiio.UINT8)
    input.close()
    input = oiio.ImageInput.open ("src/rgba-tiled-rowsperstrip.tif")
    fresh = input.read_scanline (63, 0, oiio.UINT8)
    input.close()
    print ("  scanline ok:", after_tile is not None and fresh is not None
           and bool ((after_tile == fresh).all()))
    print ("")


# Deflate strips and tiles are read raw and decompressed by OIIO, separately
# from the path for other compression, and need the same check.
def test_deflate_missing_offsets () :
    print ("Testing deflate files with missing offsets:")
    for f in [ "deflate-missing-strip-offsets.tif",
               "deflate-missing-tile-offsets.tif" ] :
        input = oiio.ImageInput.open ("src/" + f)
        print ("  rejected:", input.read_image (0, 0, 0, 1, oiio.UINT8) is None)
        print ("  error:", input.geterror())
        input.close()
    print ("")


# The deflate data of strip or tile 1 is garbage.
def test_deflate_corrupt () :
    print ("Testing corrupt deflate data:")
    for f in [ "deflate-corrupt-strip1.tif", "deflate-corrupt-tile1.tif" ] :
        input = oiio.ImageInput.open ("src/" + f)
        print ("  rejected:", input.read_image (0, 0, 0, 1, oiio.UINT8) is None)
        print ("  has error message:", input.geterror() != "")
        input.close()
    print ("")


# 48x48 image with 32x32 tiles: only 16x16 of the last tile is in the image.
def test_rgba_edge_tile () :
    print ("Testing edge tile padding, RGBA interface:")
    input = oiio.ImageInput.open ("src/rgba-tiled-edge.tif")
    # Read a full tile first, so that recycled memory is unlikely to be 0
    input.read_tile (0, 0, 0, oiio.UINT8)
    tile = input.read_tile (32, 32, 0, oiio.UINT8).reshape (32, 32, 3)
    print ("  image pixels nonzero:", bool (tile[:16,:16].all()))
    print ("  padding is zero:",
           not tile[16:].any() and not tile[:16,16:].any())
    input.close()
    print ("")


try:
    test_seek_back_after_rejection()
    test_imagecache_after_rejection()
    test_scanline_after_rgba_failure("rgba-strips-past-eof.tif")
    test_scanline_after_rgba_failure("rgba-later-strips-past-eof.tif")
    test_ojpeg_without_offsets()
    test_scanline_after_missing_strip()
    test_rgba_tiled_scanlines()
    test_rgba_scanline_after_tile()
    test_deflate_missing_offsets()
    test_deflate_corrupt()
    test_rgba_edge_tile()
    print ("Done.")
except Exception as detail:
    print ("Unknown exception:", detail)
