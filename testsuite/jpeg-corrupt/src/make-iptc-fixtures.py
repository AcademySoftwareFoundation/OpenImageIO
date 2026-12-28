#!/usr/bin/env python3

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

"""Generator for the IPTC .jpg fixtures in this directory.

The files it writes are committed, so this only needs to be run if they must
be regenerated:

    python3 make-iptc-fixtures.py .

  iptc-repeated.jpg           Repeatable Keywords and Creator records split
                              over three APP13 segments, with an XMP
                              dc:title between the first two. The last
                              segment's ObjectName must win over the XMP.
                              One Keywords record has an embedded NUL, which
                              ends that record but not the ones after it.
  iptc-xmp-precedence.jpg     APP13 ObjectName "Title", XMP dc:title "XMP",
                              then an APP13 with only Keywords. IPTC is
                              decoded as one block at the last APP13, so
                              ObjectName is "Title".
  iptc-xmp-thumbnail.jpg      APP13 ObjectName "Title", XMP dc:title "XMP",
                              then a Photoshop APP13 holding only a
                              thumbnail resource. That segment has no IPTC,
                              so it must not move where the IPTC applies:
                              ObjectName is "XMP".
  iptc-truncated-segment.jpg  Two APP13 IPTC segments. The first holds an
                              AuthorsPosition record whose declared length
                              runs past the end of its segment; the second
                              holds a Keywords record. The overlong record
                              must be clipped at its own segment, leaving
                              AuthorsPosition "First" and Keywords "kw".
"""

import struct
import sys
import os

# The same valid 1x1 grayscale JPEG that make-xmp-fixtures.py uses.
BASE_JPEG = bytes.fromhex(
    'ffd8ffe000104a46494600010100000100010000ffdb004300010101010101010101'
    '01010101010102010101010102010101020202020202020202030304030303030302'
    '020304030304040404040203050504040504040404ffc0000b080001000101011100'
    'ffc4001f0000010501010101010100000000000000000102030405060708090a0bff'
    'c400b5100002010303020403050504040000017d0102030004110512213141061351'
    '6107227114328191a1082342b1c11552d1f02433627282090a161718191a25262728'
    '292a3435363738393a434445464748494a535455565758595a636465666768696a73'
    '7475767778797a838485868788898a92939495969798999aa2a3a4a5a6a7a8a9aab2'
    'b3b4b5b6b7b8b9bac2c3c4c5c6c7c8c9cad2d3d4d5d6d7d8d9dae1e2e3e4e5e6e7e8'
    'e9eaf1f2f3f4f5f6f7f8f9faffda0008010100003f00ff003ffaffd9')

IIM_OBJECTNAME = 5
IIM_KEYWORDS = 25
IIM_CREATOR = 80
IIM_AUTHORSPOSITION = 85


def iim_record(tag, value):
    data = value.encode('utf-8')
    return b'\x1c\x02' + bytes([tag]) + struct.pack('>H', len(data)) + data


def app13_iptc(*records):
    iim = b''.join(records)
    body = (b'Photoshop 3.0\0' + b'8BIM' + struct.pack('>H', 0x0404) +
            b'\0\0' + struct.pack('>I', len(iim)) + iim)
    if len(iim) % 2:
        body += b'\0'
    return b'\xff\xed' + struct.pack('>H', len(body) + 2) + body


def app13_thumbnail():
    # A Photoshop thumbnail resource (0x040c); its contents are not parsed.
    data = b'\0' * 28
    body = (b'Photoshop 3.0\0' + b'8BIM' + struct.pack('>H', 0x040c) +
            b'\0\0' + struct.pack('>I', len(data)) + data)
    return b'\xff\xed' + struct.pack('>H', len(body) + 2) + body


def app1_xmp_title(value):
    xmp = ('<x:xmpmeta xmlns:x="adobe:ns:meta/">'
           '<rdf:RDF xmlns:rdf="http://www.w3.org/1999/02/22-rdf-syntax-ns#">'
           '<rdf:Description rdf:about="" '
           'xmlns:dc="http://purl.org/dc/elements/1.1/">'
           '<dc:title>' + value + '</dc:title>'
           '</rdf:Description></rdf:RDF></x:xmpmeta>')
    body = b'http://ns.adobe.com/xap/1.0/\0' + xmp.encode('utf-8')
    return b'\xff\xe1' + struct.pack('>H', len(body) + 2) + body


def write(dir, name, *markers):
    with open(os.path.join(dir, name), 'wb') as f:
        f.write(BASE_JPEG[:2] + b''.join(markers) + BASE_JPEG[2:])


def main(dir):
    write(dir, 'iptc-repeated.jpg',
          app13_iptc(iim_record(IIM_KEYWORDS, 'alpha'),
                     iim_record(IIM_OBJECTNAME, 'Title')),
          app1_xmp_title('XMP'),
          app13_iptc(iim_record(IIM_KEYWORDS, 'beta\0junk'),
                     iim_record(IIM_CREATOR, 'Ann')),
          app13_iptc(iim_record(IIM_CREATOR, 'Bob'),
                     iim_record(IIM_KEYWORDS, 'gamma'),
                     iim_record(IIM_OBJECTNAME, 'Last')))
    write(dir, 'iptc-xmp-precedence.jpg',
          app13_iptc(iim_record(IIM_OBJECTNAME, 'Title')),
          app1_xmp_title('XMP'),
          app13_iptc(iim_record(IIM_KEYWORDS, 'kw')))
    overlong = iim_record(IIM_AUTHORSPOSITION, 'First')
    overlong = overlong[:3] + struct.pack('>H', 100) + overlong[5:]
    write(dir, 'iptc-xmp-thumbnail.jpg',
          app13_iptc(iim_record(IIM_OBJECTNAME, 'Title')),
          app1_xmp_title('XMP'), app13_thumbnail())
    write(dir, 'iptc-truncated-segment.jpg', app13_iptc(overlong),
          app13_iptc(iim_record(IIM_KEYWORDS, 'kw')))


if __name__ == '__main__':
    main(sys.argv[1] if len(sys.argv) > 1 else '.')
