#!/usr/bin/env python

# Copyright Contributors to the OpenImageIO project.
# SPDX-License-Identifier: Apache-2.0
# https://github.com/AcademySoftwareFoundation/OpenImageIO

from __future__ import annotations

import pickle

import numpy
import OpenImageIO as oiio


# Print the contents of an ImageSpec
def print_imagespec (spec: oiio.ImageSpec, msg="") :
    if msg != "" :
        print (str(msg))
    print ("  resolution (width,height,depth) = ", spec.width, spec.height, spec.depth)
    print ("  origin (x,y,z) = ", spec.x, spec.y, spec.z)
    print ("  full res = ", spec.full_width, spec.full_height, spec.full_depth)
    print ("  full origin = ", spec.full_x, spec.full_y, spec.full_z)
    if spec.tile_width :
        print ("  tile size = ", spec.tile_width, spec.tile_height, spec.tile_depth)
    else :
        print ("  untiled")
    print ("  format = ", str(spec.format))
    print ("  nchannels = ", spec.nchannels)
    print ("  channelformats = ", spec.channelformats)
    print ("  channel names = ", spec.channelnames)
    print ("  alpha channel = ", spec.alpha_channel)
    print ("  z channel = ", spec.z_channel)
    print ("  deep = ", spec.deep)
    # print ("  quantization: black=%d, white=%d, min=%d, max=%d" 
    #        % (spec.quant_black, spec.quant_white, spec.quant_min, spec.quant_max))
    for i in range(len(spec.extra_attribs)) :
        print ("  ", spec.extra_attribs[i].name, "=", spec.extra_attribs[i].value)
    print ()



######################################################################
# main test starts here

try:
    # test contstructors
    print_imagespec (oiio.ImageSpec(), "ctr: null")
    print_imagespec (oiio.ImageSpec(oiio.UINT16), "ctr: UINT16")
    print_imagespec (oiio.ImageSpec(640, 480, 3, oiio.UINT8), "ctr: 640x480,3 UINT8")

    # test setting fields
    s = oiio.ImageSpec()
    s.set_format (oiio.FLOAT)
    s.x = 1
    s.y = 2
    s.z = 3
    s.width = 640
    s.height = 480
    s.depth = 1
    s.full_x = 4
    s.full_y = 5
    s.full_z = 6
    s.full_width = 1280
    s.full_height = 960
    s.full_depth = 7
    s.tile_width = 32
    s.tile_height = 64
    s.tile_depth = 16
    s.nchannels = 5;
    s.alpha_channel = 3;
    s.z_channel = 4;
    s.default_channel_names()
    s.channelformats = (oiio.UINT8, oiio.UINT8, oiio.UINT8, oiio.UINT8, oiio.FLOAT)
    print_imagespec (s, "lots of fields")
    print (" B channel =", s.channelindex("B"))
    print (" foo channel =", s.channelindex("foo"))

    print ("channel bytes =", s.channel_bytes())
    print ("  channel_bytes(1) =", s.channel_bytes(1), "native", s.channel_bytes(1,True))
    print ("  channel_bytes(4) =", s.channel_bytes(4), "native", s.channel_bytes(4,True))
    print ("pixel bytes =", s.pixel_bytes(), "native", s.pixel_bytes(True))
    print ("scanline bytes =", s.scanline_bytes(), "native", s.scanline_bytes(True), "if uint16", s.scanline_bytes("uint16"))
    print ("tile bytes =", s.tile_bytes(), "native", s.tile_bytes(True), "if uint16", s.tile_bytes("uint16"))
    print ("image bytes =", s.image_bytes(), "native", s.image_bytes(True), "if uint16", s.image_bytes("uint16"))
    print ("tile pixels =", s.tile_pixels())
    print ("image_pixels =", s.image_pixels())
    print ("size_t_safe =", s.size_t_safe())
    print ("get_channelformats:", s.get_channelformats())
    print ("channelindex('G') =", s.channelindex('G'))
    print ("channel_name(1) =", s.channel_name(1))
    print ("channelformat(1) =", s.channelformat(1))
    print ()

    s.attribute ("foo_str", "blah")
    s.attribute ("foo_int", 14)
    s.attribute ("foo_float", 3.14)
    s.attribute ("foo_vector", oiio.TypeVector, (1, 0, 11))
    s.attribute ("foo_matrix", oiio.TypeMatrix,
                 (1, 0, 0, 0, 0, 2, 0, 0, 0, 0, 1, 0, 1, 2, 3, 1))
    s.attribute ("smpte:TimeCode", oiio.TypeTimeCode, (18356486, 4294967295))
    s.attribute ("ucarr", "uint8[10]", numpy.array([49, 50, 51, 0, 0, 97, 98, 99, 1, 88], dtype='B'))
    # uint8[2] attribute with a uint16 buffer: element type does not match, and
    # 300 is not a uint8; the attribute should not be stored.
    s.attribute ("u8_from_u16_probe", "uint8[2]",
                 numpy.array([300, 2], dtype=numpy.uint16))
    print ("get u8_from_u16_probe (reject uint16 buffer):",
           s.get("u8_from_u16_probe", "REJECTED"))
    s["delfoo_str"] =  "egg"
    s["delfoo_int"] = 29
    s["delfoo_float"] = 99.5
    print ("get_int_attribute('foo_int') retrieves", s.get_int_attribute ("foo_int"))
    print ("get_int_attribute('foo_int',21) with default retrieves", s.get_int_attribute ("foo_int", 21))
    print ("get_int_attribute('foo_no',23) retrieves", s.get_int_attribute ("foo_no", 23))
    print ("get_float_attribute('foo_float') retrieves", s.get_float_attribute ("foo_float"))
    print ("get_float_attribute('foo_float_no') retrieves", s.get_float_attribute ("foo_float_no"))
    print ("get_float_attribute('foo_float_no',2.7) retrieves", s.get_float_attribute ("foo_float_no", 2.7))
    print ("get_string_attribute('foo_str') retrieves", s.get_string_attribute ("foo_str"))
    print ("get_string_attribute('foo_str_no') retrieves", s.get_string_attribute ("foo_str_no"))
    print ("get_string_attribute('foo_str_no','xx') retrieves", s.get_string_attribute ("foo_str_no", "xx"))
    gb = s.get_bytes_attribute ("foo_str", "")
    print ("get_bytes_attribute('foo_str') type is bytes:", isinstance (gb, bytes))
    print ("get_bytes_attribute('foo_str') == foo_str bytes:", gb == b"blah")
    print ()
    print ("getattribute('foo_int') retrieves", s.getattribute("foo_int"))
    print ("getattribute('foo_float') retrieves", s.getattribute("foo_float"))
    print ("getattribute('foo_str') retrieves", s.getattribute("foo_str"))
    print ("getattribute('foo_vector') retrieves", s.getattribute("foo_vector"))
    print ("getattribute('foo_matrix') retrieves", s.getattribute("foo_matrix"))
    print ("getattribute('foo_no') retrieves", s.getattribute("foo_no"))
    print ("getattribute('smpte:TimeCode') retrieves", s.getattribute("smpte:TimeCode"))
    print ("getattribute('ucarr') retrieves", s.getattribute("ucarr"))
    print ("getattribute('unknown') retrieves", s.getattribute("unknown"))
    print ()
    print ("Conversion helper roundtrips (py_to_stdvector, C_to_tuple):")
    s_conv = oiio.ImageSpec()
    s_conv.attribute("foo_vector", oiio.TypeVector, (1.0, 0.0, 11.0))
    vec = s_conv.getattribute("foo_vector")
    if tuple(vec) == (1.0, 0.0, 11.0):
        print ("Passed: C_to_tuple vector getattribute")
    else:
        print ("Failed: C_to_tuple vector getattribute expected (1.0, 0.0, 11.0) got", vec)
    s_conv.attribute("float_buf_probe", oiio.TypeDesc("float[4]"),
                      numpy.array([1.0, 2.0, 3.0, 4.0], dtype="f"))
    fb = s_conv.getattribute("float_buf_probe")
    if fb is not None and tuple(fb) == (1.0, 2.0, 3.0, 4.0):
        print ("Passed: py_buffer_to_stdvector float numpy buffer")
    else:
        print ("Failed: py_buffer_to_stdvector float numpy buffer got", fb)
    s_conv.attribute("float_from_int_probe", oiio.TypeDesc("float[2]"),
                      numpy.array([3, 4], dtype="i"))
    fi = s_conv.getattribute("float_from_int_probe")
    if fi is not None and tuple(fi) == (3.0, 4.0):
        print ("Passed: buffer_format int buffer to float[2]")
    else:
        print ("Failed: buffer_format int buffer to float[2] got", fi)
    s_conv.attribute("list_float_probe", oiio.TypeDesc("float[4]"),
                      [1.0, 2.0, 3.0, 4.0])
    lf = s_conv.getattribute("list_float_probe")
    if lf is not None and tuple(lf) == (1.0, 2.0, 3.0, 4.0):
        print ("Passed: py_indexable list to float vector")
    else:
        print ("Failed: py_indexable list to float vector got", lf)
    s_conv.attribute("tuple_float_probe", oiio.TypeDesc("float[2]"), (5.0, 6.0))
    tf = s_conv.getattribute("tuple_float_probe")
    if tf is not None and tuple(tf) == (5.0, 6.0):
        print ("Passed: py_indexable tuple to float vector")
    else:
        print ("Failed: py_indexable tuple to float vector got", tf)
    print ("s.get('foo_int') =", s.get('foo_int'))
    print ("s.get('ucarr') retrieves", s.get("ucarr"))
    try :
        print ("s['ucarr'] retrieves", s['ucarr'])
    except KeyError :
        print ("s['ucarr'] not found")
    print ("s.get('unknown') =", s.get('unknown'))
    print ("s.get('unknown', 123) =", s.get('unknown'))
    print ("s['delfoo_float'] =", s['delfoo_float'])
    print ("s['delfoo_int'] =", s['delfoo_int'])
    print ("s['delfoo_str'] =", s['delfoo_str'])
    try :
        print ("s['unknown'] =", s['unknown'])
    except KeyError :
        print ("s['unknown'] raised a KeyError (as expected)")
    except :
        print ("s['unknown'] threw an unknown exception (oh no!)")
    print("'foo_int' in s =", "foo_int" in s)
    print("'unknown' in s =", "unknown" in s)
    s["extra"] = 1  # add 'extra', then delete it
    del s["extra"]  # it should not appear in the serialization below
    print ()

    print ("extra_attribs size is", len(s.extra_attribs))
    for i in range(len(s.extra_attribs)) :
        print (i, s.extra_attribs[i].name, s.extra_attribs[i].type, s.extra_attribs[i].value)
        print (s.metadata_val (s.extra_attribs[i], True))
    print ()
    print ("seralize(xml):")
    print (s.serialize("xml"))
    print ("serialize(text, human):")
    print (s.serialize("text", "detailedhuman"))
    print ()

    repl = oiio.ParamValueList ()
    repl.attribute ("replaced", "yes")
    s.extra_attribs = repl
    print ("after extra_attribs assignment, len =", len (s.extra_attribs))
    print ("  replaced =", s.get_string_attribute ("replaced", ""))

    xml = s.to_xml ()
    print ("to_xml starts with <ImageSpec:", xml.strip().startswith ("<ImageSpec"))
    s2 = oiio.ImageSpec()
    s2.from_xml (xml)
    print ("from_xml preserved replaced:", s2.get_string_attribute ("replaced", ""))

    print ("valid_tile_range aligned:", s.valid_tile_range (1, 641, 2, 482, 3, 4))
    print ("valid_tile_range misaligned:", s.valid_tile_range (2, 640, 2, 480, 3, 4))

    dimsrc = oiio.ImageSpec (11, 22, 1, oiio.HALF)
    s3 = oiio.ImageSpec()
    s3.attribute ("keep_me", "still_here")
    s3.copy_dimensions (dimsrc)
    print ("copy_dimensions:", s3.width, s3.height, s3.format, "keep_me =", s3.get_string_attribute ("keep_me", ""))
    print ()

    s.attribute("dog", "Spot")
    print ("Added dog: ", s.getattribute("dog"))
    s.erase_attribute("dog")
    print ("After erasing dog, dog = ", s.getattribute("dog"))
    print()

    # test initialization from ROI
    print ("Testing construction from ROI:")
    sroi = oiio.ImageSpec (oiio.ROI(0,640,0,480,0,1,0,3), oiio.FLOAT);
    print_imagespec (sroi)

    print ("\nTesting set_colorspace:")
    s = oiio.ImageSpec()
    s.set_colorspace("sRGB")
    print ("  after set_colorspace('sRGB'):", s.get_string_attribute("oiio:ColorSpace"))
    s.set_colorspace("")
    print ("  after set_colorspace(''):", s.get_string_attribute("oiio:ColorSpace"))

    # Also test global OIIO functions here
    print ("\nTesting global attribute store/retrieve:")
    oiio.attribute ("plugin_searchpath", "perfect")
    print ("get_string_attribute plugin_searchpath : ", oiio.get_string_attribute ("plugin_searchpath", "bad"))
    print ("get_int_attribute plugin_searchpath : ", oiio.get_int_attribute ("plugin_searchpath", 0))
    print ("getattribute TypeString plugin_searchpath : ", oiio.getattribute ("plugin_searchpath", oiio.TypeString))
    print ("getattribute TypeFloat plugin_searchpath : ", oiio.getattribute ("plugin_searchpath", oiio.TypeFloat))
    print ("getattribute TypeString blahblah : ", oiio.getattribute ("blahblah", oiio.TypeString))

    print("\nTesting ImageSpec pickling:")
    sp = oiio.ImageSpec(64, 32, 3, oiio.FLOAT)
    sp.x = 2
    sp.y = 3
    sp.z = 1
    sp.full_x = 4
    sp.full_y = 5
    sp.full_z = 6
    sp.full_width = 128
    sp.full_height = 64
    sp.full_depth = 2
    sp.tile_width = 8
    sp.tile_height = 8
    sp.tile_depth = 1
    sp.channelnames = ("R", "G", "B")
    sp.channelformats = (oiio.UINT8, oiio.UINT8, oiio.FLOAT)
    sp.alpha_channel = 2
    sp.z_channel = 1
    sp.deep = True
    sp.attribute("str_attr", "hello")
    sp.attribute("int_attr", 42)
    sp.attribute("float_attr", 3.5)
    sp.attribute("vector_attr", oiio.TypeVector, (1, 2, 3))
    sp.attribute("matrix_attr", oiio.TypeMatrix,
                 (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16))
    sp.attribute("bytes_attr", "uint8[4]",
                 numpy.array([1, 2, 3, 4], dtype="B"))

    props = tuple(a.name for a in sp.extra_attribs)
    spec_pickle_ok = True
    for proto in range(2, pickle.HIGHEST_PROTOCOL + 1):
        pp = pickle.loads(pickle.dumps(sp, proto))
        fields_ok = ((pp.x, pp.y, pp.z, pp.width, pp.height, pp.depth,
                      pp.full_x, pp.full_y, pp.full_z, pp.full_width,
                      pp.full_height, pp.full_depth, pp.tile_width,
                      pp.tile_height, pp.tile_depth, pp.nchannels,
                      pp.alpha_channel, pp.z_channel, pp.deep)
                     == (sp.x, sp.y, sp.z, sp.width, sp.height, sp.depth,
                         sp.full_x, sp.full_y, sp.full_z, sp.full_width,
                         sp.full_height, sp.full_depth, sp.tile_width,
                         sp.tile_height, sp.tile_depth, sp.nchannels,
                         sp.alpha_channel, sp.z_channel, sp.deep))
        types_ok = (pp.format == sp.format
                    and pp.channelformats == sp.channelformats
                    and pp.channelnames == sp.channelnames)
        attrs_ok = (tuple(a.name for a in pp.extra_attribs) == props
                    and pp.get_string_attribute("str_attr") == "hello"
                    and pp.get_int_attribute("int_attr") == 42
                    and pp.get_float_attribute("float_attr") == 3.5
                    and tuple(pp.getattribute("vector_attr")) == (1.0, 2.0, 3.0)
                    and tuple(int(v) for v in pp.getattribute("bytes_attr")) == (1, 2, 3, 4))
        spec_pickle_ok = spec_pickle_ok and fields_ok and types_ok and attrs_ok
    print("  ImageSpec pickle round trip (all protocols):",
           "ok" if spec_pickle_ok else "FAILED")

    empty = oiio.ImageSpec()
    pempty = pickle.loads(pickle.dumps(empty))
    print("  empty ImageSpec pickle round trip:",
           "ok" if (pempty.format == empty.format and pempty.nchannels == empty.nchannels
                    and pempty.width == empty.width and pempty.channelnames == empty.channelnames)
           else "FAILED")

    print("Done.")
except Exception as detail:
    print ("Unknown exception:", detail)

