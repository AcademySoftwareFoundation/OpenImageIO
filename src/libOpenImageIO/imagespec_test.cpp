// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO


#include <limits>

#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/unittest.h>

using namespace OIIO;

const char* imagespec_xml_string = R"EOF(
<ImageSpec version="24">
<x>0</x>
<y>0</y>
<z>0</z>
<width>1920</width>
<height>1080</height>
<depth>1</depth>
<full_x>0</full_x>
<full_y>0</full_y>
<full_z>0</full_z>
<full_width>1920</full_width>
<full_height>1080</full_height>
<full_depth>1</full_depth>
<tile_width>1920</tile_width>
<tile_height>1080</tile_height>
<tile_depth>1</tile_depth>
<format>float</format>
<nchannels>4</nchannels>
<channelnames>
<channelname>R</channelname>
<channelname>G</channelname>
<channelname>B</channelname>
<channelname>A</channelname>
</channelnames>
<alpha_channel>3</alpha_channel>
<z_channel>-1</z_channel>
<deep>0</deep>
<attrib name="oiio:ColorSpace" type="string">scene_linear</attrib>
<attrib name="compression" type="string">none</attrib>
<attrib name="acesImageContainerFlag" type="int">1</attrib>
<attrib name="chromaticities" type="float[8]">0.7347, 0.2653, 0, 1, 0.0001, -0.077, 0.32168, 0.33767</attrib>
<attrib name="PixelAspectRatio" type="float">1</attrib>
<attrib name="screenWindowCenter" type="float2">0, 0</attrib>
<attrib name="screenWindowWidth" type="float">1</attrib>
<attrib name="oiio:subimages" type="int">1</attrib>
<attrib name="FramesPerSecond" type="rational">30000/1001</attrib>
</ImageSpec>
)EOF";

void
test_imagespec_pixels()
{
    std::cout << "test_imagespec_pixels\n";
    // images with dimensions > 2^16 (65536) on a side have > 2^32 pixels
    const long long WIDTH          = 456789;
    const long long HEIGHT         = 345678;
    const long long CHANNELS       = 3;
    const long long BYTES_IN_FLOAT = 4;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);

    std::cout << "sizeof (int) = " << sizeof(int) << std::endl;
    std::cout << "sizeof (long) = " << sizeof(long) << std::endl;
    std::cout << "sizeof (long long) = " << sizeof(long long) << std::endl;
    std::cout << "sizeof (size_t) = " << sizeof(size_t) << std::endl;
    std::cout << "sizeof (imagesize_t) = " << sizeof(imagesize_t) << std::endl;
    std::cout << "sizeof (stride_t) = " << sizeof(stride_t) << std::endl;
    std::cout << "sizeof (float) = " << sizeof(float) << std::endl;

    OIIO_CHECK_EQUAL((size_t)BYTES_IN_FLOAT, sizeof(float));
    OIIO_CHECK_EQUAL(CHANNELS, spec.nchannels);
    OIIO_CHECK_EQUAL(WIDTH, spec.width);
    OIIO_CHECK_EQUAL(HEIGHT, spec.height);
    OIIO_CHECK_EQUAL(1, spec.depth);
    OIIO_CHECK_EQUAL(WIDTH, spec.full_width);
    OIIO_CHECK_EQUAL(HEIGHT, spec.full_height);
    OIIO_CHECK_EQUAL(1, spec.full_depth);
    // FIXME(nemec): uncomment after figuring out linking
    //   OIIO_CHECK_EQUAL (TypeDesc::UINT8, spec.format);
    OIIO_CHECK_EQUAL((size_t)BYTES_IN_FLOAT, spec.channel_bytes());
    OIIO_CHECK_EQUAL((size_t)(BYTES_IN_FLOAT * CHANNELS), spec.pixel_bytes());
    OIIO_CHECK_EQUAL((imagesize_t)(BYTES_IN_FLOAT * CHANNELS * WIDTH),
                     spec.scanline_bytes());
    OIIO_CHECK_EQUAL((imagesize_t)(sizeof(uint16_t) * CHANNELS * WIDTH),
                     spec.scanline_bytes(TypeUInt16));
    OIIO_CHECK_EQUAL(spec.scanline_bytes(true),
                     spec.scanline_bytes(TypeUnknown));
    OIIO_CHECK_EQUAL((imagesize_t)(WIDTH * HEIGHT), spec.image_pixels());

    // check that the magnitude is right (not clamped) -- should be about > 2^40
    uint64_t expected_bytes = BYTES_IN_FLOAT * CHANNELS * WIDTH * HEIGHT;
    // log (x) / log (2) = log2 (x)
    // log (2^32) / log (2) = log2 (2^32) = 32
    // log (2^32) * M_LOG2E = 32
    double log2_result = log((double)expected_bytes) * M_LOG2E;
    OIIO_CHECK_LT(40, log2_result);
    OIIO_CHECK_EQUAL(expected_bytes, spec.image_bytes());

    std::cout << "expected_bytes = " << expected_bytes << ", log "
              << log((double)expected_bytes) << std::endl;

    OIIO_CHECK_EQUAL(spec.image_bytes(true), spec.image_bytes(TypeUnknown));
    OIIO_CHECK_EQUAL(spec.image_bytes(false), spec.image_bytes(TypeFloat));

    // Check tiles -- should be zero
    OIIO_CHECK_EQUAL(spec.tile_bytes(), 0);
    OIIO_CHECK_EQUAL(spec.tile_bytes(TypeUnknown), 0);
    OIIO_CHECK_EQUAL(spec.tile_bytes(TypeUInt16), 0);
    // Make apparent tiles and check
    spec.tile_width  = 7;
    spec.tile_height = 5;
    spec.tile_depth  = 3;
    OIIO_CHECK_EQUAL((imagesize_t)(BYTES_IN_FLOAT * spec.nchannels
                                   * spec.tile_pixels()),
                     spec.tile_bytes());
    OIIO_CHECK_EQUAL((imagesize_t)(sizeof(uint16_t) * spec.nchannels
                                   * spec.tile_pixels()),
                     spec.tile_bytes(TypeUInt16));
    OIIO_CHECK_EQUAL(spec.tile_bytes(true), spec.tile_bytes(TypeUnknown));
}



static void
metadata_val_test(void* data, int num_elements, TypeDesc type, std::string& val)
{
    static ImageSpec spec;
    ParamValue p;

    p.init("name", type, num_elements, data);
    val = spec.metadata_val(p);
}



void
test_imagespec_metadata_val()
{
    std::cout << "test_imagespec_metadata_val\n";
    std::string ret;

    int imatrix[] = { 100, 200, 300, 400 };
    metadata_val_test(&imatrix[0], 1, TypeInt, ret);
    OIIO_CHECK_EQUAL(ret, "100");
    metadata_val_test(imatrix, sizeof(imatrix) / sizeof(int), TypeInt, ret);
    OIIO_CHECK_EQUAL(ret, "100, 200, 300, 400");
    OIIO_CHECK_NE(ret, "100, 200, 300, 400,");

    float fmatrix[] = { 10.12f, 200.34f, 300.11f, 400.9f };
    metadata_val_test(&fmatrix[0], 1, TypeFloat, ret);
    OIIO_CHECK_EQUAL(ret, "10.12");
    metadata_val_test(fmatrix, sizeof(fmatrix) / sizeof(float), TypeFloat, ret);
    OIIO_CHECK_EQUAL(ret, "10.12, 200.34, 300.11, 400.9");
    OIIO_CHECK_NE(ret, "10, 200, 300, 400");
    OIIO_CHECK_NE(ret, "10.12, 200.34, 300.11, 400.9,");

    unsigned long long ullmatrix[] = { 0xffffffffffffffffULL,
                                       0xffffffffffffffffULL };
    metadata_val_test(&ullmatrix, 1, TypeDesc::UINT64, ret);
    OIIO_CHECK_EQUAL(ret, "18446744073709551615");
    metadata_val_test(&ullmatrix,
                      sizeof(ullmatrix) / sizeof(unsigned long long),
                      TypeDesc::UINT64, ret);
    OIIO_CHECK_EQUAL(ret, "18446744073709551615, 18446744073709551615");
    OIIO_CHECK_NE(ret, "-1, -1");
    OIIO_CHECK_NE(ret, "18446744073709551615, 18446744073709551615,");

    const char* smatrix[] = { "this is \"a test\"", "this is another test" };
    metadata_val_test(smatrix, 1, TypeString, ret);
    OIIO_CHECK_EQUAL(ret, "\"this is \\\"a test\\\"\"");
    OIIO_CHECK_NE(ret, smatrix[0]);
    OIIO_CHECK_NE(ret, "\"this is \"a test\"\",");
    metadata_val_test(smatrix, sizeof(smatrix) / sizeof(char*), TypeString,
                      ret);
    OIIO_CHECK_EQUAL(ret,
                     "\"this is \\\"a test\\\"\", \"this is another test\"");

    float matrix16[2][16] = {
        { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16 },
        { 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25 }
    };
    metadata_val_test(&matrix16[0], 1, TypeMatrix, ret);
    OIIO_CHECK_EQUAL(ret,
                     "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16");
    OIIO_CHECK_NE(ret,
                  "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16,");
    metadata_val_test(matrix16, sizeof(matrix16) / (16 * sizeof(float)),
                      TypeMatrix, ret);
    OIIO_CHECK_EQUAL(
        ret,
        "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25");
}



static void
attribute_test(const std::string& data, TypeDesc type, std::string& ret)
{
    ImageSpec spec;
    spec.attribute("name", type, data);
    ret = spec.metadata_val(spec.extra_attribs[0]);
}



void
test_imagespec_attribute_from_string()
{
    std::cout << "test_imagespec_attribute_from_string\n";
    TypeDesc type = TypeInt;
    std::string ret, data, invalid_data;

    data = "142";
    attribute_test(data, type, ret);
    OIIO_CHECK_EQUAL(ret, data);

    type = TypeFloat;
    data = "1.23";
    attribute_test(data, type, ret);
    OIIO_CHECK_EQUAL(ret, data);

    type = TypeDesc(TypeDesc::FLOAT, 5);
    data = "1.23, 34.23, 35.11, 99.99, 1999.99";
    attribute_test(data, type, ret);
    OIIO_CHECK_EQUAL(ret, data);

    type = TypeDesc::UINT64;
    data = "18446744073709551615";
    attribute_test(data, type, ret);
    OIIO_CHECK_EQUAL(ret, data);

    type = TypeMatrix;
    data = "1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16";
    attribute_test(data, type, ret);
    OIIO_CHECK_EQUAL(ret, data);

    type = TypeString;
    data = "foo";
    attribute_test(data, type, ret);
    OIIO_CHECK_EQUAL(ret, "\"foo\"");
}



static void
test_get_attribute()
{
    std::cout << "test_get_attribute\n";
    ImageSpec spec(640, 480, 4, TypeDesc::FLOAT);
    spec.x           = 10;
    spec.y           = 12;
    spec.full_x      = -5;
    spec.full_y      = -8;
    spec.full_width  = 1024;
    spec.full_height = 800;
    spec.tile_width  = 64;
    spec.tile_height = 32;
    spec.attribute("foo", int(42));
    spec.attribute("pi", float(M_PI));
    spec.attribute("bar", "barbarbar?");
    spec["baz"] = (unsigned int)14;
    spec.attribute("foostring", "42");
    spec.attribute("pistring", Strutil::to_string(float(M_PI)));

    OIIO_CHECK_EQUAL(spec.get_int_attribute("width"), 640);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("height"), 480);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("nchannels"), 4);
    OIIO_CHECK_EQUAL(spec.channelnames.size(), 4);
    OIIO_CHECK_EQUAL(spec.channel_name(0), "R");
    OIIO_CHECK_EQUAL(spec.channel_name(1), "G");
    OIIO_CHECK_EQUAL(spec.channel_name(2), "B");
    OIIO_CHECK_EQUAL(spec.channel_name(3), "A");
    OIIO_CHECK_EQUAL(spec.channel_name(4), "");
    OIIO_CHECK_EQUAL(spec.get_int_attribute("x"), 10);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("y"), 12);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("full_x"), -5);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("full_y"), -8);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("full_width"), 1024);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("full_height"), 800);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("tile_width"), 64);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("tile_height"), 32);
    OIIO_CHECK_EQUAL(spec.get_string_attribute("geom"), "640x480+10+12");
    OIIO_CHECK_EQUAL(spec.get_string_attribute("full_geom"), "1024x800-5-8");
    OIIO_CHECK_EQUAL(spec.get_int_attribute("foo"), 42);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("pi", 4), 4);  // should fail int
    OIIO_CHECK_EQUAL(spec.get_float_attribute("pi"), float(M_PI));
    OIIO_CHECK_EQUAL(spec.get_float_attribute("foo"), 42.0f);
    OIIO_CHECK_EQUAL(spec.get_float_attribute("pistring"),
                     spec.get_float_attribute("pi"));
    OIIO_CHECK_EQUAL(spec.get_int_attribute("bar"), 0);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("foostring"), 42);
    OIIO_CHECK_EQUAL(spec.get_string_attribute("foostring"), "42");
    OIIO_CHECK_EQUAL(spec.get_string_attribute("foo"), "42");
    OIIO_CHECK_EQUAL(spec.get_string_attribute("bar"), "barbarbar?");
    OIIO_CHECK_ASSERT(spec.find_attribute("foo") != NULL);
    OIIO_CHECK_ASSERT(spec.find_attribute("Foo") != NULL);
    OIIO_CHECK_ASSERT(spec.find_attribute("Foo", TypeDesc::UNKNOWN, false)
                      != NULL);
    OIIO_CHECK_ASSERT(spec.find_attribute("Foo", TypeDesc::UNKNOWN, true)
                      == NULL);
    OIIO_CHECK_ASSERT(spec.find_attribute("foo", TypeDesc::INT) != NULL);
    OIIO_CHECK_ASSERT(spec.find_attribute("foo", TypeDesc::FLOAT) == NULL);

    ParamValue tmp;
    const ParamValue* p;
    int datawin[] = { 10, 12, 649, 491 };
    int dispwin[] = { -5, -8, 1018, 791 };
    bool ok;
    p  = spec.find_attribute("datawindow", tmp);
    ok = cspan<int>((const int*)p->data(), 4) == cspan<int>(datawin);
    OIIO_CHECK_ASSERT(ok);
    p  = spec.find_attribute("displaywindow", tmp);
    ok = cspan<int>((const int*)p->data(), 4) == cspan<int>(dispwin);
    OIIO_CHECK_ASSERT(ok);

    // Check [] syntax using AttribDelegate
    OIIO_CHECK_EQUAL(spec["pi"].get<float>(), float(M_PI));
    OIIO_CHECK_EQUAL(spec["foo"].get<int>(), 42);
    OIIO_CHECK_EQUAL(spec["foo"].get<std::string>(), "42");
    OIIO_CHECK_EQUAL(spec.getattributetype("baz"), TypeUInt32);
    OIIO_CHECK_EQUAL(spec["baz"].get<unsigned int>(), (unsigned int)14);
}



// The untyped byte versions of attribute() should accept spans of both const
// and non-const bytes, as well as containers of bytes.
static void
test_attribute_byte_span()
{
    print("test_attribute_byte_span\n");
    int val = 42;
    std::vector<std::byte> bytes(sizeof(val));
    memcpy(bytes.data(), &val, sizeof(val));
    span<std::byte> mutable_span(bytes);
    cspan<std::byte> const_span(bytes);

    ImageSpec spec(64, 64, 3, TypeDesc::FLOAT);
    spec.attribute("a", TypeInt, mutable_span);
    spec.attribute("b", TypeInt, const_span);
    spec.attribute("c", TypeInt, bytes);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("a"), 42);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("b"), 42);
    OIIO_CHECK_EQUAL(spec.get_int_attribute("c"), 42);

    int orig = OIIO::get_int_attribute("limits:channels");
    OIIO_CHECK_ASSERT(
        OIIO::attribute("limits:channels", TypeInt, mutable_span));
    OIIO_CHECK_EQUAL(OIIO::get_int_attribute("limits:channels"), 42);
    OIIO::attribute("limits:channels", orig);
}



// Typed-span global getattribute, and string spans of non-const char*.
static void
test_global_getattribute_span()
{
    print("test_global_getattribute_span\n");
    int orig = OIIO::get_int_attribute("limits:channels");
    int val  = 0;
    OIIO_CHECK_ASSERT(
        OIIO::getattribute("limits:channels", TypeInt, make_span(&val, 1)));
    OIIO_CHECK_EQUAL(val, orig);
    ustring version;
    OIIO_CHECK_ASSERT(
        OIIO::getattribute("version", TypeString, make_span(&version, 1)));
    OIIO_CHECK_EQUAL(version, OIIO_VERSION_STRING);

    char str[] = "hello";
    char* cstr = str;
    ImageSpec spec;
    spec.attribute("s", TypeString, cspan<char*>(&cstr, 1));
    OIIO_CHECK_EQUAL(spec.get_string_attribute("s"), "hello");
}



static void
test_default_channel_names()
{
    ImageSpec spec(2, 2, 6, TypeFloat);
    OIIO_CHECK_EQUAL(spec.channelnames.size(), 6);
    OIIO_CHECK_EQUAL(spec.channel_name(5), "channel5");

    // Beyond limits:channels, only the first `limit` channels get names
    int oldlimit = OIIO::get_int_attribute("limits:channels");
    OIIO::attribute("limits:channels", 4);
    spec.default_channel_names();
    OIIO_CHECK_EQUAL(spec.channelnames.size(), 4);
    OIIO_CHECK_EQUAL(spec.channel_name(3), "A");
    OIIO_CHECK_EQUAL(spec.alpha_channel, 3);
    OIIO_CHECK_EQUAL(spec.channel_name(4), "");
    OIIO_CHECK_EQUAL(spec.channel_name(5), "");
    OIIO::attribute("limits:channels", oldlimit);
}



static void
test_imagespec_from_ROI()
{
    ROI roi(0, 640, 0, 480, 0, 1, 0, 3);
    ImageSpec spec(roi, "float");
    OIIO_CHECK_EQUAL(spec.nchannels, 3);
    OIIO_CHECK_EQUAL(spec.width, 640);
    OIIO_CHECK_EQUAL(spec.height, 480);
    OIIO_CHECK_EQUAL(spec.depth, 1);
    OIIO_CHECK_EQUAL(spec.full_width, 640);
    OIIO_CHECK_EQUAL(spec.full_height, 480);
    OIIO_CHECK_EQUAL(spec.full_depth, 1);
    OIIO_CHECK_EQUAL(spec.format, TypeFloat);
}

static void
test_imagespec_from_xml()
{
    std::cout << "test_imagespec_from_xml\n";
    ImageSpec spec;
    spec.from_xml(imagespec_xml_string);
    print("  spec heapsize = {}\n", pvt::heapsize(spec));
    print("  spec footprint = {}\n", pvt::footprint(spec));

    OIIO_CHECK_EQUAL(spec.nchannels, 4);
    OIIO_CHECK_EQUAL(spec.width, 1920);
    OIIO_CHECK_EQUAL(spec.height, 1080);
    OIIO_CHECK_EQUAL(spec.depth, 1);
    OIIO_CHECK_EQUAL(spec.full_width, 1920);
    OIIO_CHECK_EQUAL(spec.full_height, 1080);
    OIIO_CHECK_EQUAL(spec.full_depth, 1);
    OIIO_CHECK_EQUAL(spec.format, TypeFloat);
    OIIO_CHECK_EQUAL(spec.get_string_attribute("oiio:ColorSpace"),
                     "scene_linear");
    OIIO_CHECK_EQUAL(spec.getattributetype("FramesPerSecond"), TypeRational);
    OIIO_CHECK_EQUAL_THRESH(spec.get_float_attribute("FramesPerSecond", -1.0f),
                            30000.0f / 1001.0f, 1.0e-5f);

    std::string xml = spec.to_xml();
    OIIO_CHECK_ASSERT(xml.find("name=\"FramesPerSecond\" type=\"rational\"")
                      != std::string::npos);
    ImageSpec roundtripped;
    roundtripped.from_xml(xml.c_str());
    OIIO_CHECK_EQUAL(roundtripped.getattributetype("FramesPerSecond"),
                     TypeRational);
    OIIO_CHECK_EQUAL_THRESH(roundtripped.get_float_attribute("FramesPerSecond",
                                                             -1.0f),
                            30000.0f / 1001.0f, 1.0e-5f);
}



static void
test_valid_tile_range()
{
    std::cout << "test_valid_tile_range\n";
    // 100x50 image at origin (10,20), 32x32 tiles, so the last tiles are
    // partial: x tiles at 10,42,74,106 and y tiles at 20,52.
    ImageSpec spec(100, 50, 3, TypeFloat);
    spec.x          = 10;
    spec.y          = 20;
    spec.tile_width = spec.tile_height = 32;
    OIIO_CHECK_ASSERT(spec.valid_tile_range(10, 110, 20, 70));   // whole
    OIIO_CHECK_ASSERT(spec.valid_tile_range(42, 74, 52, 70));    // one tile
    OIIO_CHECK_ASSERT(spec.valid_tile_range(106, 138, 52, 84));  // padded edge
    OIIO_CHECK_ASSERT(spec.valid_tile_range(42, 42, 20, 20));    // empty
    OIIO_CHECK_ASSERT(spec.valid_tile_range(42, 74, 52, 70, 0, 1));
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(11, 42, 20, 52));    // misaligned
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(10, 41, 20, 52));    // misaligned
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(-22, 10, 20, 52));   // before
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(138, 170, 20, 52));  // past end
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(42, 10, 20, 52));    // reversed
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(42, 74, 52, 70, 1, 2));
    // Hostile coordinates must not overflow
    const int imin = std::numeric_limits<int>::min();
    const int imax = std::numeric_limits<int>::max();
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(imin, imax, 20, 52));
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(10, 42, imin, imax, imin, imax));
    spec.x = imin;
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(imax - 31, imax, 20, 52));
    spec.x = 10;
    // Not tiled, or a zero tile dimension, is never valid (and must not
    // divide by zero)
    spec.tile_depth = 0;
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(42, 74, 52, 70, 0, 1));
    spec.tile_height = 0;
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(42, 74, 52, 70));
    spec.tile_width = 0;
    OIIO_CHECK_ASSERT(!spec.valid_tile_range(42, 74, 52, 70));
}



int
main(int /*argc*/, char* /*argv*/[])
{
    print("sizeof(ImageSpec) = {}\n", sizeof(ImageSpec));

    test_imagespec_pixels();
    test_imagespec_metadata_val();
    test_imagespec_attribute_from_string();
    test_get_attribute();
    test_attribute_byte_span();
    test_global_getattribute_span();
    test_default_channel_names();
    test_imagespec_from_ROI();
    test_imagespec_from_xml();
    test_valid_tile_range();

    return unit_test_failures;
}
