#!/usr/bin/env python3
# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

# Generate tiled.ptx, a small valid Ptex file whose faces are stored in all
# the ways the reader must tell apart: tiled (with some constant tiles),
# tiled differently at each MIP level, untiled, constant at only one MIP
# level, and constant overall. PtexWriter only tiles faces bigger than 64KB,
# so the file is written directly. See https://ptex.us/PtexFile.html.
#
# Also generate corrupt-tile.ptx and corrupt-face.ptx, the same file with the
# compressed pixels of one tile, or of one untiled face, overwritten.

import struct
import zlib

NCHANNELS = 3  # uint8
ENC_CONSTANT, ENC_ZIPPED, ENC_DIFFZIPPED, ENC_TILED = range(4)


def fdh(blocksize, encoding):
    return struct.pack("<I", blocksize | (encoding << 30))


def reduce(img):
    """Halve an image (a list of rows of pixel tuples) in each direction."""
    return [[tuple((img[y][x][c] + img[y][x + 1][c] + img[y + 1][x][c]
                    + img[y + 1][x + 1][c] + 2) // 4
                   for c in range(NCHANNELS))
             for x in range(0, len(img[0]), 2)]
            for y in range(0, len(img), 2)]


def is_constant(img):
    return all(p == img[0][0] for row in img for p in row)


def block(img, tile=None):
    """Encode an image as a face data block, returning (data, header). If
       `tile` is a (ulog2, vlog2) pair, split it into tiles of that size."""
    if tile is not None:
        tw, th = 1 << tile[0], 1 << tile[1]
        tiles = [block([row[x:x + tw] for row in img[y:y + th]])
                 for y in range(0, len(img), th)
                 for x in range(0, len(img[0]), tw)]
        tilehdr = zlib.compress(b"".join(t[1] for t in tiles))
        data = (struct.pack("<bbI", tile[0], tile[1], len(tilehdr)) + tilehdr
                + b"".join(t[0] for t in tiles))
        return data, fdh(len(data), ENC_TILED)
    if is_constant(img):
        return bytes(img[0][0]), fdh(NCHANNELS, ENC_CONSTANT)
    # Pixel data is stored one whole channel after another.
    data = zlib.compress(bytes(p[c] for c in range(NCHANNELS)
                               for row in img for p in row))
    return data, fdh(len(data), ENC_ZIPPED)


# Each face is (ulog2, vlog2, full res image, tiling of each stored level),
# where a tiling of None means that level is not tiled. Faces must be in
# order of decreasing size, with constant faces last, because that is the
# order they are stored in at the reduced levels.
faces = [
    # 16x16 in 4x4 tiles at both of its tiled levels, so the reduced level
    # has fewer tiles per row. One quadrant is constant.
    (4, 4,
     [[(10, 20, 30) if x >= 8 and y < 8 else (16 * y + x, 17 * x, 17 * y)
       for x in range(16)] for y in range(16)],
     [(2, 2), (2, 2), None]),
    # 16x8 in tiles that are not square and differ between levels. Its
    # smaller levels are not stored, so Ptex has to generate them.
    (4, 3,
     [[(5, 6, 7) if x < 8 and y < 2 else (16 * y + 2 * x, 16 * x, 32 * y)
       for x in range(16)] for y in range(8)],
     [(3, 1), (1, 2)]),
    # 8x8 and untiled, whose first reduction is constant.
    (3, 3,
     [[(0, 100, 200) if (x + y) % 2 else (200, 100, 0)
       for x in range(8)] for y in range(8)],
     [None, None]),
    # Constant: its only pixel comes from the constant data block.
    (3, 3, [[(64, 128, 192)] * 8] * 8, [None]),
]

nlevels = max(len(f[3]) for f in faces)
faceinfo = b""
constdata = b""
levels = [[] for i in range(nlevels)]
for ulog2, vlog2, img, tilings in faces:
    flags = 1 if is_constant(img) else 0
    faceinfo += struct.pack("<bbBB4i", ulog2, vlog2, 0, flags, -1, -1, -1, -1)
    for level, tiling in zip(levels, tilings):
        level.append(block(img, tiling))
        img = reduce(img)
    while len(img) > 1:
        img = reduce(img)
    while len(img[0]) > 1:
        img = [[tuple((row[x][c] + row[x + 1][c] + 1) // 2
                      for c in range(NCHANNELS))
                for x in range(0, len(row), 2)] for row in img]
    constdata += bytes(img[0][0])

faceinfo = zlib.compress(faceinfo)
constdata = zlib.compress(constdata)
levelinfo = b""
leveldata = b""
for level in levels:
    levelhdr = zlib.compress(b"".join(b[1] for b in level))
    data = levelhdr + b"".join(b[0] for b in level)
    levelinfo += struct.pack("<QII", len(data), len(levelhdr), len(level))
    leveldata += data

EXTHEADER_SIZE = 40
header = struct.pack("<4sIIIiHHIIIIIIQII", b"Ptex", 1, 1, 0, -1, NCHANNELS,
                     nlevels, len(faces), EXTHEADER_SIZE, len(faceinfo),
                     len(constdata), len(levelinfo), 0, len(leveldata), 0, 0)
ptex = (header + bytes(EXTHEADER_SIZE) + faceinfo + constdata + levelinfo
        + leveldata + bytes(8))



def corrupt(img):
    good = block(img)[0]
    assert ptex.count(good) == 1
    return ptex.replace(good, b"\xff" * len(good))


for name, data in (
        ("tiled.ptx", ptex),
        # Tile 5 of face 0, which is not constant.
        ("corrupt-tile.ptx", corrupt([r[4:8] for r in faces[0][2][4:8]])),
        ("corrupt-face.ptx", corrupt(faces[2][2]))):
    with open(name, "wb") as f:
        f.write(data)
    print("wrote %s (%d bytes)" % (name, len(data)))
