#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

# save the error output
redirect = " >> out.txt 2>&1 "


# ../fits-image/pg93:
# tst0001.fits to tst0014.fits
imagedir = OIIO_TESTSUITE_IMAGEDIR + "/pg93"
files = [ "tst0001.fits", "tst0003.fits",
           "tst0005.fits", "tst0006.fits", "tst0007.fits",  "tst0008.fits",
           #FIXME? "tst0009.fits",
          "tst0013.fits"
        ]
for f in files :
    command += rw_command (imagedir, f)

imagedir = OIIO_TESTSUITE_IMAGEDIR + "/ftt4b"
files = [ "file001.fits", "file002.fits", "file003.fits",
          "file006.fits", "file009.fits", "file012.fits" ]
for f in files :
    command += rw_command (imagedir, f)

command += info_command ("src/rgb.fits")
command += rw_command ("src", "rgb.fits")
# Rows are stored bottom-first; file row 0 (value 32) is the bottom scanline
command += info_command ("--dumpdata src/rows.fits", info_program="oiiotool",
                         verbose=False)

# Regression tests for broken files
command += info_command ("src/broken_no_END.fits", verbose=False, failureok=True)
# NAXIS declares 999999999 axes: must be rejected before sizing the axis
# vector (previously an unvalidated resize -> OOM/crash).
command += info_command ("src/bad-naxis.fits", verbose=False, failureok=True)
# A 2880-byte header declaring a ~1.5 GB image (40000x40000): the
# compression-ratio guard must reject it before the caller allocates.
command += info_command ("src/bomb-40000.fits", verbose=False, failureok=True)
# STOKES channel axis with more planes than limits:channels: channel naming
# must not write past the (truncated) channel name list.
command += info_command ("src/stokes-5000ch.fits", verbose=False, failureok=True)
nosoft = '--no-metamatch "Software|ImageHistory"'
# DATE values too short for the fields of the convention they resemble
for f in [ "date-noseconds.fits", "date-short-iso.fits",
           "date-short-old.fits", "date-empty.fits" ] :
    command += info_command ("src/" + f, extraargs=nosoft)
# A valid date with no time must survive a round trip, as must writing a
# DateTime too short to be a date.
command += oiiotool ("src/date-only.fits -o date-only-out.fits")
command += info_command ("date-only-out.fits", extraargs=nosoft)
command += oiiotool ("src/date-short-iso.fits -o date-short-out.fits")
command += info_command ("date-short-out.fits", extraargs=nosoft)

outputs = [ "out.txt" ]
