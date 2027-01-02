#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

redirect = ' >> out.txt 2>&1 '
 
files = [ "A4.pic", "astone64.pic" ]
for f in files:
    command += info_command (OIIO_TESTSUITE_IMAGEDIR + "/" + f, extraargs="--stats")

# Regression testing of error handling and corrupt files
command += info_command ("--stats src/broken01.pic",
                         info_program="iinfo", failureok=True)
# A 118-byte header declaring a ~6 GB image (40000x40000): the
# compression-ratio guard must reject it before the caller allocates.
command += info_command ("--stats src/bomb-40000.pic",
                         info_program="iinfo", failureok=True)
# A file whose channel packets use different bit depths (here a 16-bit R
# packet and an 8-bit G packet): narrower channels get promoted to the
# widest depth present. This used to overrun the scanline buffer because a
# single bit depth was assumed for all channels.
command += info_command ("--stats src/mixed-bitdepth.pic",
                         info_program="iinfo", failureok=True)
# A truncated file whose scanline read fails partway: the reader closes the
# file on error and must not touch the file handle afterward.
command += info_command ("--stats src/scanline-read-fail.pic",
                         info_program="iinfo", failureok=True)
# A comment field that fills its full width with no NUL terminator.
command += info_command ("src/unterminated-comment.pic",
                         info_program="iinfo", failureok=True)
# Converting that mixed-bit-depth file to a format that stores a single/other
# channel type (OpenEXR promotes both channels to half) must rescale each
# channel's values, not reinterpret its raw bytes. Convert and check the
# resulting normalized values.
command += (oiio_app("iconvert")
           + "src/mixed-bitdepth.pic mixed-bitdepth.exr >> out.txt 2>&1 ;\n")
command += info_command ("mixed-bitdepth.exr", extraargs="--stats",
                         verbose=False, hash=False)
