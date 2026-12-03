#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: BSD-3-Clause and Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

redirect = ' >> out.txt 2>&1 '

files = [ "psd_123.psd", "psd_123_nomaxcompat.psd", "psd_bitmap.psd",
          "psd_indexed_trans.psd", "psd_rgb_8.psd", "psd_rgb_16.psd",
          "psd_rgb_32.psd", "psd_rgba_8.psd", "psd_rgb_16_rle.psd" ]
for f in files:
    command += info_command (OIIO_TESTSUITE_IMAGEDIR + "/" + f)
    # command += oiiotool (OIIO_TESTSUITE_IMAGEDIR + f"/{f} -o ./{f}.tif")

# Test unassociated alpha metadata
command += info_command (OIIO_TESTSUITE_IMAGEDIR + "/psd_123.psd", extraargs="--no-autopremult")

command += info_command ("src/different-mask-size.psd")
command += info_command ("src/layer-mask.psd")
# Real user mask (-3) with its own rectangle, stored Raw and RLE (#5659)
command += info_command ("src/layer-mask-real-user-raw.psd")
command += info_command ("src/layer-mask-real-user-rle.psd")

# Test more modern (Photoshop 2023 files) with 16- and 32-bit files containing multiple sublayers
command += info_command ("src/Layers_8bit_RGB.psd")
command += info_command ("src/Layers_16bit_RGB.psd")
command += info_command ("src/Layers_32bit_RGB.psd")

# This file has a corrupted Exif block
command += info_command ("src/crash-psd-exif-1632.psd", failureok = 1)
# Corrupted thumbnail clobbered memory
command += info_command ("src/crash-thumb-1626.psd", failureok = 1)
# Corruption caused an integer overflow
command += info_command ("src/crash-005c.psd", failureok=True)
# Corruption where the file didn't have enough channels for its color mode
command += info_command ("src/crash-8a15.psd", failureok=True)
# Corruption where bad zip compression data caused a buffer overrun
command += info_command (OIIO_TESTSUITE_IMAGEDIR + "/corrupt_20260312a.psd", failureok=True)
# Corruption where invalid layer resolution caused a huge allocation
command += info_command ("src/crash-layerres.psd", failureok=True)
# Corruption where eof was hit in the end of a string read
command += info_command ("src/crash-eofstring.psd", failureok=True)
# Corruption where short per-channel rows could overrun interleaving
command += info_command ("src/crash-rowbounds-f999.psd", failureok=True)
# Tiny file declaring a huge composite (decompression bomb) is rejected
command += info_command ("src/crash-bomb-30000.psd", failureok=True)
# Corrupt thumbnail resource length underflowed into a multi-GB allocation
command += info_command ("src/crash-thumb-oom.psd", failureok=True)
# Layer channel declaring more data than the file holds
command += info_command ("src/crash-chanlen.psd", failureok=True)
# Same, but a PSB whose 64-bit channel length has the sign bit set
command += info_command ("src/crash-chanlen-psb.psb", failureok=True)
# Both a normal layer info section and an Lr16 block (used to assert)
command += info_command ("src/crash-dup-layerinfo.psd", failureok=True)
# Layer whose data-window origin (top) is huge but small in size, so origin +
# size overflows the int scanline coordinates used by the read path. Per-layer
# specs bypass check_open(), so the reader guards the origin itself.
command += info_command ("src/crash-layer-origin.psd", failureok=True)
# Layer whose channel records omit a channel its color mode requires
command += info_command ("src/crash-missing-chan.psd", failureok=True)
# PSB merged image whose 32-bit RLE row lengths far exceed the file size
command += info_command ("src/crash-rlelen-psb.psb", failureok=True)
# Multichannel composite with alpha and more channels than the 4-component
# background color
command += oiiotool ("--dumpdata src/multichannel-bg.psd")
command += oiiotool ("--dumpdata -iconfig oiio:UnassociatedAlpha 1 src/multichannel-bg.psd")
