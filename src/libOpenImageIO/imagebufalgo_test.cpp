// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO


#include <algorithm>
#include <cstdio>
#include <functional>
#include <iomanip>
#include <iostream>
#include <string>

// Must be first to ensure that half is defined before typedesc.h included
#include <OpenImageIO/half.h>

#include <OpenImageIO/platform.h>

#include <OpenImageIO/argparse.h>
#include <OpenImageIO/benchmark.h>
#include <OpenImageIO/color.h>
#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/half.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imagebufalgo.h>
#include <OpenImageIO/imagebufalgo_util.h>
#include <OpenImageIO/imagecache.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/timer.h>
#include <OpenImageIO/unittest.h>

#include "imagebufalgo_demosaic_prv.h"

#if USE_OPENCV
#    include <OpenImageIO/imagebufalgo_opencv.h>
#endif

using namespace OIIO;


static int iterations     = 1;
static int numthreads     = 16;
static int ntrials        = 1;
static bool verbose       = false;
static bool wedge         = false;
static int threadcounts[] = { 1,  2,  4,  8,  12,  16,   20,
                              24, 28, 32, 64, 128, 1024, 1 << 30 };

static const int hwy_build = OIIO_USE_HWY;
static int hwy_on          = hwy_build;



static void
getargs(int argc, char* argv[])
{
    ArgParse ap;
    // clang-format off
    ap.intro("imagebufalgo_test\n" OIIO_INTRO_STRING)
      .usage("imagebufalgo_test [options]");

    ap.arg("-v", &verbose)
      .help("Verbose mode");
    ap.arg("--threads %d", &numthreads)
      .help(Strutil::fmt::format("Number of threads (default: {})", numthreads));
    ap.arg("--iters %d", &iterations)
      .help(Strutil::fmt::format("Number of iterations (default: {})", iterations));
    ap.arg("--trials %d", &ntrials)
      .help("Number of trials");
    ap.arg("--wedge", &wedge)
      .help("Do a wedge test");
    // clang-format on

    ap.parse(argc, (const char**)argv);
}



void
test_type_merge()
{
    std::cout << "test type_merge\n";
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::UINT8, TypeDesc::UINT8),
                     TypeDesc::UINT8);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::UINT8, TypeDesc::FLOAT),
                     TypeDesc::FLOAT);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::FLOAT, TypeDesc::UINT8),
                     TypeDesc::FLOAT);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::UINT8, TypeDesc::UINT16),
                     TypeDesc::UINT16);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::UINT16, TypeDesc::FLOAT),
                     TypeDesc::FLOAT);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::HALF, TypeDesc::FLOAT),
                     TypeDesc::FLOAT);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::HALF, TypeDesc::UINT8),
                     TypeDesc::HALF);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::HALF, TypeDesc::UNKNOWN),
                     TypeDesc::HALF);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::FLOAT,
                                              TypeDesc::UNKNOWN),
                     TypeDesc::FLOAT);
    OIIO_CHECK_EQUAL(TypeDesc::basetype_merge(TypeDesc::UINT8,
                                              TypeDesc::UNKNOWN),
                     TypeDesc::UINT8);
}



// Helper: make an IB filled with a constant value, with a spec that
// describes the image shape.
static ImageBuf
filled_image(cspan<float> value, const ImageSpec& spec)
{
    ImageBuf buf(spec);
    ImageBufAlgo::fill(buf, value);
    return buf;
}

// Helper: make an IB filled with a constant value, with given resolution and
// data type (defaulting to 4x4 float), with number of channels determined by
// the size of the value array).
static ImageBuf
filled_image(cspan<float> value, int width = 4, int height = 4,
             TypeDesc dtype = TypeDesc::FLOAT)
{
    ImageSpec spec(width, height, std::ssize(value), dtype);
    return filled_image(value, spec);
}

// Helper: make a 4x4 IB filled with a constant value, with given data type
// (defaulting to float), with number of channels determined by the size of
// the value array).
inline ImageBuf
filled_image(cspan<float> value, TypeDesc dtype)
{
    return filled_image(value, 4, 4, dtype);
}



// Test ImageBuf::zero and ImageBuf::fill
void
test_zero_fill()
{
    std::cout << "test zero_fill\n";
    const int WIDTH    = 8;
    const int HEIGHT   = 6;
    const int CHANNELS = 4;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    spec.alpha_channel = 3;

    // Create a buffer -- pixels should be undefined
    ImageBuf A(spec);

    // Set a pixel to an odd value, make sure it takes
    const float arbitrary1[CHANNELS] = { 0.2f, 0.3f, 0.4f, 0.5f };
    A.setpixel(1, 1, make_span(arbitrary1));
    float pixel[CHANNELS];  // test pixel
    A.getpixel(1, 1, make_span(pixel));
    for (int c = 0; c < CHANNELS; ++c)
        OIIO_CHECK_EQUAL(pixel[c], arbitrary1[c]);

    // Zero out and test that it worked
    ImageBufAlgo::zero(A);
    for (int j = 0; j < HEIGHT; ++j) {
        for (int i = 0; i < WIDTH; ++i) {
            float pixel[CHANNELS];
            A.getpixel(i, j, make_span(pixel));
            for (int c = 0; c < CHANNELS; ++c)
                OIIO_CHECK_EQUAL(pixel[c], 0.0f);
        }
    }

    // Test fill of whole image
    const float arbitrary2[CHANNELS] = { 0.6f, 0.7f, 0.3f, 0.9f };
    ImageBufAlgo::fill(A, cspan<float>(arbitrary2));
    for (int j = 0; j < HEIGHT; ++j) {
        for (int i = 0; i < WIDTH; ++i) {
            float pixel[CHANNELS];
            A.getpixel(i, j, make_span(pixel));
            for (int c = 0; c < CHANNELS; ++c)
                OIIO_CHECK_EQUAL(pixel[c], arbitrary2[c]);
        }
    }

    // Test fill of partial image
    const float arbitrary3[CHANNELS] = { 0.42f, 0.43f, 0.44f, 0.45f };
    {
        const int xbegin = 3, xend = 5, ybegin = 0, yend = 4;
        ImageBufAlgo::fill(A, cspan<float>(arbitrary3),
                           ROI(xbegin, xend, ybegin, yend));
        for (int j = 0; j < HEIGHT; ++j) {
            for (int i = 0; i < WIDTH; ++i) {
                float pixel[CHANNELS];
                A.getpixel(i, j, make_span(pixel));
                if (j >= ybegin && j < yend && i >= xbegin && i < xend) {
                    for (int c = 0; c < CHANNELS; ++c)
                        OIIO_CHECK_EQUAL(pixel[c], arbitrary3[c]);
                } else {
                    for (int c = 0; c < CHANNELS; ++c)
                        OIIO_CHECK_EQUAL(pixel[c], arbitrary2[c]);
                }
            }
        }
    }

    // Timing
    Benchmarker bench;
    bench.trials(ntrials);
    bench.iterations(iterations);
#if defined(NDEBUG) || !defined(OIIO_CI)
    const int rez = 1000;
#else
    // Only for debug builds that are part of OIIO's CI - reduce resolution to
    // make it run faster
    const int rez = 256;
#endif
    ImageBuf buf_rgba_float(ImageSpec(rez, rez, 4, TypeFloat));
    ImageBuf buf_rgba_uint8(ImageSpec(rez, rez, 4, TypeUInt8));
    ImageBuf buf_rgba_half(ImageSpec(rez, rez, 4, TypeHalf));
    ImageBuf buf_rgba_uint16(ImageSpec(rez, rez, 4, TypeDesc::UINT16));
    float vals[] = { 0, 0, 0, 0 };
    bench("  IBA::fill float[4] ",
          [&]() { ImageBufAlgo::fill(buf_rgba_float, cspan<float>(vals)); });
    bench("  IBA::fill uint8[4] ",
          [&]() { ImageBufAlgo::fill(buf_rgba_uint8, cspan<float>(vals)); });
    bench("  IBA::fill uint16[4] ",
          [&]() { ImageBufAlgo::fill(buf_rgba_uint16, cspan<float>(vals)); });
    bench("  IBA::fill half[4] ",
          [&]() { ImageBufAlgo::fill(buf_rgba_half, cspan<float>(vals)); });
}



// Test ImageBuf::copy
void
test_copy()
{
    std::cout << "test copy\n";

    // Make image A red, image B green, copy part of B to A and check result
    const int WIDTH = 4, HEIGHT = 4, CHANNELS = 4;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    // copy region we'll work with
    ROI roi(2, 4, 1, 3);
    ImageBuf A(spec), B(spec);
    float red[4]   = { 1, 0, 0, 1 };
    float green[4] = { 0, 0, 0.5, 0.5 };
    ImageBufAlgo::fill(A, cspan<float>(red));
    ImageBufAlgo::fill(B, cspan<float>(green));
    ImageBufAlgo::copy(A, B, TypeUnknown, roi);
    for (ImageBuf::ConstIterator<float> r(A); !r.done(); ++r) {
        if (roi.contains(r.x(), r.y())) {
            for (int c = 0; c < CHANNELS; ++c)
                OIIO_CHECK_EQUAL(r[c], green[c]);
        } else {
            for (int c = 0; c < CHANNELS; ++c)
                OIIO_CHECK_EQUAL(r[c], red[c]);
        }
    }

    // Test copying into a blank image
    A.clear();
    ImageBufAlgo::copy(A, B, TypeUnknown, roi);
    for (ImageBuf::ConstIterator<float> r(A); !r.done(); ++r) {
        if (roi.contains(r.x(), r.y())) {
            for (int c = 0; c < CHANNELS; ++c)
                OIIO_CHECK_EQUAL(r[c], green[c]);
        } else {
            for (int c = 0; c < CHANNELS; ++c)
                OIIO_CHECK_EQUAL(r[c], 0.0f);
        }
    }

    // Copy/circular_shift from a 1-channel src into an existing 5-channel
    // dst with default ROI: channels absent from src must be left alone,
    // not read past the end of each src pixel (issue #5661).
    {
        ImageBuf src(ImageSpec(4, 4, 1, TypeDesc::FLOAT));
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x) {
                float v = float(y * 4 + x);
                src.setpixel(x, y, &v, 1);
            }
        for (int shift = 0; shift < 2; ++shift) {
            ImageBuf dst(ImageSpec(4, 4, 5, TypeDesc::FLOAT));
            float fill[5] = { -1, -1, -1, -1, -1 };
            ImageBufAlgo::fill(dst, fill);
            bool ok = shift ? ImageBufAlgo::circular_shift(dst, src, 0, 0)
                            : ImageBufAlgo::copy(dst, src);
            OIIO_CHECK_ASSERT(ok);
            for (ImageBuf::ConstIterator<float> r(dst); !r.done(); ++r) {
                OIIO_CHECK_EQUAL(r[0], float(r.y() * 4 + r.x()));
                for (int c = 1; c < 5; ++c)
                    OIIO_CHECK_EQUAL(r[c], -1.0f);
            }
        }
    }

    // Timing
    Benchmarker bench;
    bench.trials(ntrials);
    bench.iterations(iterations);
    ImageSpec spec_rgba_float(1000, 1000, 4, TypeFloat);
    ImageSpec spec_rgba_uint8(1000, 1000, 4, TypeUInt8);
    ImageSpec spec_rgba_half(1000, 1000, 4, TypeHalf);
    ImageSpec spec_rgba_int16(1000, 1000, 4, TypeDesc::INT16);
    ImageBuf buf_rgba_uint8(spec_rgba_uint8);
    ImageBuf buf_rgba_float(spec_rgba_float);
    ImageBuf buf_rgba_float2(spec_rgba_float);
    ImageBuf buf_rgba_half(spec_rgba_half);
    ImageBuf buf_rgba_half2(spec_rgba_half);
    ImageBuf empty;
    bench("  IBA::copy float[4] -> float[4] ",
          [&]() { ImageBufAlgo::copy(buf_rgba_float, buf_rgba_float2); });
    bench("  IBA::copy float[4] -> empty ", [&]() {
        empty.clear();
        ImageBufAlgo::copy(empty, buf_rgba_float2);
    });
    bench("  IBA::copy float[4] -> uint8[4] ",
          [&]() { ImageBufAlgo::copy(buf_rgba_uint8, buf_rgba_float2); });
    bench("  IBA::copy half[4] -> half[4] ",
          [&]() { ImageBufAlgo::copy(buf_rgba_half, buf_rgba_half2); });
    bench("  IBA::copy half[4] -> empty ", [&]() {
        empty.clear();
        ImageBufAlgo::copy(empty, buf_rgba_half2);
    });
}



// Test ImageBuf::crop
void
test_crop()
{
    std::cout << "test crop\n";
    int WIDTH = 8, HEIGHT = 6, CHANNELS = 4;
    // Crop region we'll work with
    int xbegin = 3, xend = 5, ybegin = 0, yend = 4;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    spec.alpha_channel = 3;
    ImageBuf A, B;
    A.reset(spec);
    B.reset(spec);
    float arbitrary1[4];
    arbitrary1[0] = 0.2f;
    arbitrary1[1] = 0.3f;
    arbitrary1[2] = 0.4f;
    arbitrary1[3] = 0.5f;
    ImageBufAlgo::fill(A, cspan<float>(arbitrary1));

    // Test CUT crop
    ImageBufAlgo::crop(B, A, ROI(xbegin, xend, ybegin, yend));

    // Should have changed the data window (origin and width/height)
    OIIO_CHECK_EQUAL(B.spec().x, xbegin);
    OIIO_CHECK_EQUAL(B.spec().width, xend - xbegin);
    OIIO_CHECK_EQUAL(B.spec().y, ybegin);
    OIIO_CHECK_EQUAL(B.spec().height, yend - ybegin);
    span<float> pixel = OIIO_ALLOCA_SPAN(float, CHANNELS);
    for (int j = 0; j < B.spec().height; ++j) {
        for (int i = 0; i < B.spec().width; ++i) {
            B.getpixel(i + B.xbegin(), j + B.ybegin(), pixel);
            // Inside the crop region should match what it always was
            for (int c = 0; c < CHANNELS; ++c)
                OIIO_CHECK_EQUAL(pixel[c], arbitrary1[c]);
        }
    }
}



void
test_paste()
{
    std::cout << "test paste\n";
    // Create the source image, make it a color gradient
    ImageSpec Aspec(4, 4, 3, TypeDesc::FLOAT);
    ImageBuf A(Aspec);
    for (ImageBuf::Iterator<float> it(A); !it.done(); ++it) {
        it[0] = float(it.x()) / float(Aspec.width - 1);
        it[1] = float(it.y()) / float(Aspec.height - 1);
        it[2] = 0.1f;
    }

    // Create destination image -- fill with grey
    ImageSpec Bspec(8, 8, 3, TypeDesc::FLOAT);
    ImageBuf B(Bspec);
    float gray[3] = { 0.1f, 0.1f, 0.1f };
    ImageBufAlgo::fill(B, cspan<float>(gray));

    // Paste a few pixels from A into B -- include offsets
    ImageBufAlgo::paste(B, 2, 2, 0, 1 /* chan offset */,
                        ImageBufAlgo::cut(A, ROI(1, 4, 1, 4)));

    // Spot check
    float a[3], b[3];
    B.getpixel(1, 1, 0, make_span(b));
    OIIO_CHECK_EQUAL(b[0], gray[0]);
    OIIO_CHECK_EQUAL(b[1], gray[1]);
    OIIO_CHECK_EQUAL(b[2], gray[2]);

    B.getpixel(2, 2, 0, make_span(b));
    A.getpixel(1, 1, 0, make_span(a));
    OIIO_CHECK_EQUAL(b[0], gray[0]);
    OIIO_CHECK_EQUAL(b[1], a[0]);
    OIIO_CHECK_EQUAL(b[2], a[1]);

    B.getpixel(3, 4, 0, make_span(b));
    A.getpixel(2, 3, 0, make_span(a));
    OIIO_CHECK_EQUAL(b[0], gray[0]);
    OIIO_CHECK_EQUAL(b[1], a[0]);
    OIIO_CHECK_EQUAL(b[2], a[1]);
}



static void
test_paste_deep()
{
    std::cout << "test paste deep\n";
    // Deep source: pixel (x,y) has x+1 samples, Z value of sample s is
    // 100*y + 10*x + s.
    ImageSpec spec(4, 4, 2, TypeDesc::FLOAT);
    spec.channelnames = { "A", "Z" };
    spec.deep         = true;
    ImageBuf src(spec);
    for (int y = 0; y < 4; ++y)
        for (int x = 0; x < 4; ++x) {
            src.set_deep_samples(x, y, 0, x + 1);
            for (int s = 0; s <= x; ++s)
                src.set_deep_value(x, y, 0, 1, s, 100.0f * y + 10.0f * x + s);
        }

    // Paste into an existing deep image, partly off the right edge. The
    // overhang must be clipped, not wrapped onto the next scanline.
    {
        ImageBuf dst(spec);
        OIIO_CHECK_ASSERT(ImageBufAlgo::paste(dst, 2, 0, 0, 0, src));
        for (int y = 0; y < 4; ++y) {
            OIIO_CHECK_EQUAL(dst.deep_samples(0, y, 0), 0);
            OIIO_CHECK_EQUAL(dst.deep_samples(1, y, 0), 0);
            OIIO_CHECK_EQUAL(dst.deep_samples(2, y, 0), 1);
            OIIO_CHECK_EQUAL(dst.deep_samples(3, y, 0), 2);
            OIIO_CHECK_EQUAL(dst.deep_value(3, y, 0, 1, 1), 100.0f * y + 11.0f);
        }
    }

    // Paste entirely outside dst: nothing changes.
    {
        ImageBuf dst(spec);
        OIIO_CHECK_ASSERT(ImageBufAlgo::paste(dst, 10, 0, 0, 0, src));
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                OIIO_CHECK_EQUAL(dst.deep_samples(x, y, 0), 0);
    }

    // Paste into an uninitialized ImageBuf: it takes the destination
    // region, as in the flat case.
    {
        ImageBuf dst;
        OIIO_CHECK_ASSERT(ImageBufAlgo::paste(dst, 3, 5, 0, 0, src));
        OIIO_CHECK_ASSERT(dst.deep());
        OIIO_CHECK_EQUAL(dst.roi(), ROI(3, 7, 5, 9, 0, 1, 0, 2));
        OIIO_CHECK_EQUAL(dst.deep_samples(6, 8, 0), 4);
        OIIO_CHECK_EQUAL(dst.deep_value(6, 8, 0, 1, 3), 333.0f);
    }

    // Source ROI larger than src: dst gets the whole region, but pixels
    // outside src's data window must get no samples, not wrapped ones.
    {
        ImageBuf dst;
        OIIO_CHECK_ASSERT(ImageBufAlgo::paste(dst, 0, 0, 0, 0, src,
                                              ROI(0, 5, 0, 4, 0, 1, 0, 2)));
        OIIO_CHECK_EQUAL(dst.roi(), ROI(0, 5, 0, 4, 0, 1, 0, 2));
        for (int y = 0; y < 4; ++y) {
            OIIO_CHECK_EQUAL(dst.deep_samples(3, y, 0), 4);
            OIIO_CHECK_EQUAL(dst.deep_samples(4, y, 0), 0);
        }
    }

    // Empty source ROI into an uninitialized dst: an error, not a crash.
    {
        ImageBuf dst;
        OIIO_CHECK_FALSE(ImageBufAlgo::paste(dst, 0, 0, 0, 0, src,
                                             ROI(0, 0, 0, 4, 0, 1, 0, 2)));
        OIIO_CHECK_ASSERT(dst.has_error());
        dst.geterror();
    }

    // Deep pixels are copied whole, so a channel offset is an error.
    {
        ImageBuf dst;
        OIIO_CHECK_FALSE(ImageBufAlgo::paste(dst, 0, 0, 0, 1, src));
        OIIO_CHECK_ASSERT(dst.has_error());
        dst.geterror();
    }
}



static void
test_make_kernel()
{
    std::cout << "test make_kernel\n";
    // Binomial kernels of even or fractional size get rounded up to odd,
    // and must fill the whole rounded-up image.
    {
        ImageBuf K = ImageBufAlgo::make_kernel("binomial", 3, 3);
        OIIO_CHECK_EQUAL(K.roi(), ROI(-1, 2, -1, 2, 0, 1, 0, 1));
        OIIO_CHECK_EQUAL(K.getchannel(0, 0, 0, 0), 4.0f / 16.0f);
        OIIO_CHECK_EQUAL(K.getchannel(-1, -1, 0, 0), 1.0f / 16.0f);
    }
    for (float size : { 4.0f, 4.5f, 5.0f }) {
        ImageBuf K = ImageBufAlgo::make_kernel("binomial", size, size);
        OIIO_CHECK_EQUAL(K.roi(), ROI(-2, 3, -2, 3, 0, 1, 0, 1));
        OIIO_CHECK_EQUAL(K.getchannel(0, 0, 0, 0), 36.0f / 256.0f);
        OIIO_CHECK_EQUAL(K.getchannel(2, 2, 0, 0), 1.0f / 256.0f);
        OIIO_CHECK_EQUAL(K.getchannel(-2, 0, 0, 0), 6.0f / 256.0f);
    }
    {
        ImageBuf K = ImageBufAlgo::make_kernel("binomial", 1, 4);
        OIIO_CHECK_EQUAL(K.roi(), ROI(0, 1, -2, 3, 0, 1, 0, 1));
        OIIO_CHECK_EQUAL(K.getchannel(0, 0, 0, 0), 6.0f / 16.0f);
        OIIO_CHECK_EQUAL(K.getchannel(0, -2, 0, 0), 1.0f / 16.0f);
        OIIO_CHECK_EQUAL(K.getchannel(0, 2, 0, 0), 1.0f / 16.0f);
    }
}



void
test_channel_append()
{
    std::cout << "test channel_append\n";
    ImageSpec spec(2, 2, 1, TypeDesc::FLOAT);
    ImageBuf A(spec);
    ImageBuf B(spec);
    float Acolor = 0.1, Bcolor = 0.2;
    ImageBufAlgo::fill(A, Acolor);
    ImageBufAlgo::fill(B, Bcolor);

    ImageBuf R = ImageBufAlgo::channel_append(A, B);
    OIIO_CHECK_EQUAL(R.spec().width, spec.width);
    OIIO_CHECK_EQUAL(R.spec().height, spec.height);
    OIIO_CHECK_EQUAL(R.nchannels(), 2);
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r) {
        OIIO_CHECK_EQUAL(r[0], Acolor);
        OIIO_CHECK_EQUAL(r[1], Bcolor);
    }

    // Results with more channels than limits:channels must still get
    // one channel name per channel.
    int oldlimit = OIIO::get_int_attribute("limits:channels");
    OIIO::attribute("limits:channels", 4);
    ImageSpec spec3(2, 2, 3, TypeDesc::FLOAT);
    spec3.channelnames = { "a_rather_long_channel_name_0",
                           "a_rather_long_channel_name_1",
                           "a_rather_long_channel_name_2" };
    ImageBuf C(spec3);
    ImageBuf R6 = ImageBufAlgo::channel_append(C, C);
    OIIO_CHECK_EQUAL(R6.nchannels(), 6);
    ImageBuf F = ImageBufAlgo::flip(R6);
    ImageBuf M = ImageBufAlgo::mul(R6, 2.0f);
    ImageBuf S = ImageBufAlgo::channels(R6, 6, {});
    for (const ImageBuf* X : { &F, &M, &S }) {
        OIIO_CHECK_EQUAL(X->spec().channelnames.size(), 6);
        for (int c = 0; c < 6; ++c)
            OIIO_CHECK_EQUAL(X->spec().channel_name(c),
                             R6.spec().channel_name(c));
    }
    OIIO::attribute("limits:channels", oldlimit);
}



// Tests ImageBufAlgo::add
void
test_add()
{
    print("test add{}\n", hwy_on ? " (HWY)" : "");

    // Create buffers
    const float Aval[] = { 0.1f, 0.2f, 0.3f, 0.4f };
    const float Bval[] = { 0.01f, 0.02f, 0.03f, 0.04f };
    ImageBuf A         = filled_image(Aval);
    ImageBuf B         = filled_image(Bval);

    // Test addition of images
    ImageBuf R = ImageBufAlgo::add(A, B);
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r)
        for (int c = 0, nc = R.nchannels(); c < nc; ++c)
            OIIO_CHECK_EQUAL(r[c], Aval[c] + Bval[c]);

    // Test addition of image and constant color
    ImageBuf D = ImageBufAlgo::add(A, Bval);
    auto comp  = ImageBufAlgo::compare(R, D, 1e-6f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
}



// Tests ImageBufAlgo::sub
void
test_sub()
{
    print("test sub{}\n", hwy_on ? " (HWY)" : "");

    // Create buffers
    const float Aval[] = { 0.1f, 0.2f, 0.3f, 0.4f };
    const float Bval[] = { 0.01f, 0.02f, 0.03f, 0.04f };
    ImageBuf A         = filled_image(Aval);
    ImageBuf B         = filled_image(Bval);

    // Test subtraction of images
    ImageBuf R = ImageBufAlgo::sub(A, B);
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r)
        for (int c = 0, nc = R.nchannels(); c < nc; ++c)
            OIIO_CHECK_EQUAL(r[c], Aval[c] - Bval[c]);

    // Test subtraction of image and constant color
    ImageBuf D = ImageBufAlgo::sub(A, Bval);
    auto comp  = ImageBufAlgo::compare(R, D, 1e-6f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
}



// Tests ImageBufAlgo::mul
void
test_mul()
{
    print("test mul{}\n", hwy_on ? " (HWY)" : "");

    // Create buffers
    // Create buffers
    const float Aval[] = { 0.1f, 0.2f, 0.3f, 0.4f };
    const float Bval[] = { 0.01f, 0.02f, 0.03f, 0.04f };
    ImageBuf A         = filled_image(Aval);
    ImageBuf B         = filled_image(Bval);

    // Test multiplication of images
    ImageBuf R = ImageBufAlgo::mul(A, B);
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r)
        for (int c = 0, nc = R.nchannels(); c < nc; ++c)
            OIIO_CHECK_EQUAL(r[c], Aval[c] * Bval[c]);

    // Test multiplication of image and constant color
    ImageBuf D = ImageBufAlgo::mul(A, Bval);
    auto comp  = ImageBufAlgo::compare(R, D, 1e-6f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
}



// Tests ImageBufAlgo::mad
void
test_mad()
{
    print("test mad{}\n", hwy_on ? " (HWY)" : "");
    const int WIDTH = 4, HEIGHT = 4, CHANNELS = 4;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);

    // Create buffers
    ImageBuf A(spec);
    const float Aval[CHANNELS] = { 0.1f, 0.2f, 0.3f, 0.4f };
    ImageBufAlgo::fill(A, cspan<float>(Aval));
    ImageBuf B(spec);
    const float Bval[CHANNELS] = { 1, 2, 3, 4 };
    ImageBufAlgo::fill(B, cspan<float>(Bval));
    ImageBuf C(spec);
    const float Cval[CHANNELS] = { 0.01f, 0.02f, 0.03f, 0.04f };
    ImageBufAlgo::fill(C, cspan<float>(Cval));

    // Test multiplication of images
    ImageBuf R(spec);
    ImageBufAlgo::mad(R, A, B, C);
    for (int j = 0; j < spec.height; ++j)
        for (int i = 0; i < spec.width; ++i)
            for (int c = 0; c < spec.nchannels; ++c)
                OIIO_CHECK_EQUAL(R.getchannel(i, j, 0, c),
                                 Aval[c] * Bval[c] + Cval[c]);

    // Test multiplication of image and constant color
    ImageBuf D(spec);
    ImageBufAlgo::mad(D, A, cspan<float>(Bval), cspan<float>(Cval));
    auto comp = ImageBufAlgo::compare(R, D, 1e-6f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
}



void
test_hwy_strided_roi_fallback()
{
#if OIIO_USE_HWY
    std::cout << "test hwy strided roi fallback\n";

    int prev_enable_hwy = 0;
    OIIO::getattribute("enable_hwy", prev_enable_hwy);

    ImageSpec spec(64, 64, 4, TypeDesc::UINT8);
    ImageBuf A(spec), B(spec), C(spec);
    ImageBufAlgo::fill(A, { 0.2f, 0.4f, 0.6f, 0.8f });
    ImageBufAlgo::fill(B, { 0.1f, 0.3f, 0.5f, 0.7f });
    ImageBufAlgo::fill(C, { 0.05f, 0.05f, 0.05f, 0.05f });

    ROI roi     = get_roi(A.spec());
    roi.chbegin = 0;
    roi.chend   = 3;  // RGB only => non-contiguous for RGBA interleaving

    {
        ImageBuf R0(spec), R1(spec);
        ImageBufAlgo::fill(R0, { 0.9f, 0.8f, 0.7f, 0.6f });
        ImageBufAlgo::fill(R1, { 0.9f, 0.8f, 0.7f, 0.6f });
        OIIO::attribute("enable_hwy", 0);
        ImageBufAlgo::add(R0, A, B, roi);
        OIIO::attribute("enable_hwy", 1);
        ImageBufAlgo::add(R1, A, B, roi);
        auto comp = ImageBufAlgo::compare(R0, R1, 0.0f, 0.0f);
        OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
    }
    {
        ImageBuf R0(spec), R1(spec);
        ImageBufAlgo::fill(R0, { 0.9f, 0.8f, 0.7f, 0.6f });
        ImageBufAlgo::fill(R1, { 0.9f, 0.8f, 0.7f, 0.6f });
        OIIO::attribute("enable_hwy", 0);
        ImageBufAlgo::sub(R0, A, B, roi);
        OIIO::attribute("enable_hwy", 1);
        ImageBufAlgo::sub(R1, A, B, roi);
        auto comp = ImageBufAlgo::compare(R0, R1, 0.0f, 0.0f);
        OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
    }
    {
        ImageBuf R0(spec), R1(spec);
        ImageBufAlgo::fill(R0, { 0.9f, 0.8f, 0.7f, 0.6f });
        ImageBufAlgo::fill(R1, { 0.9f, 0.8f, 0.7f, 0.6f });
        OIIO::attribute("enable_hwy", 0);
        ImageBufAlgo::mul(R0, A, B, roi);
        OIIO::attribute("enable_hwy", 1);
        ImageBufAlgo::mul(R1, A, B, roi);
        auto comp = ImageBufAlgo::compare(R0, R1, 0.0f, 0.0f);
        OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
    }
    {
        ImageBuf R0(spec), R1(spec);
        ImageBufAlgo::fill(R0, { 0.9f, 0.8f, 0.7f, 0.6f });
        ImageBufAlgo::fill(R1, { 0.9f, 0.8f, 0.7f, 0.6f });
        OIIO::attribute("enable_hwy", 0);
        ImageBufAlgo::div(R0, A, B, roi);
        OIIO::attribute("enable_hwy", 1);
        ImageBufAlgo::div(R1, A, B, roi);
        auto comp = ImageBufAlgo::compare(R0, R1, 0.0f, 0.0f);
        OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
    }
    {
        ImageBuf R0(spec), R1(spec);
        ImageBufAlgo::fill(R0, { 0.9f, 0.8f, 0.7f, 0.6f });
        ImageBufAlgo::fill(R1, { 0.9f, 0.8f, 0.7f, 0.6f });
        OIIO::attribute("enable_hwy", 0);
        ImageBufAlgo::mad(R0, A, B, C, roi);
        OIIO::attribute("enable_hwy", 1);
        ImageBufAlgo::mad(R1, A, B, C, roi);
        auto comp = ImageBufAlgo::compare(R0, R1, 0.0f, 0.0f);
        OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
    }

    OIIO::attribute("enable_hwy", prev_enable_hwy);
#endif
}


// Tests ImageBufAlgo::min
void
test_min()
{
    std::cout << "test min\n";

    // Create buffers
    const float Aval[] = { 0.1f, 0.02f, 0.3f, 0.04f };
    const float Bval[] = { 0.01f, 0.2f, 0.03f, 0.4f };
    ImageBuf A         = filled_image(Aval);
    ImageBuf B         = filled_image(Bval);

    // Test min of images
    ImageBuf R = ImageBufAlgo::min(A, B);
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r)
        for (int c = 0, nc = R.nchannels(); c < nc; ++c)
            OIIO_CHECK_EQUAL(r[c], std::min(Aval[c], Bval[c]));

    // Test min of image and constant color
    ImageBuf D = ImageBufAlgo::min(A, Bval);
    auto comp  = ImageBufAlgo::compare(R, D, 1e-6f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
}



// Tests ImageBufAlgo::max
void
test_max()
{
    std::cout << "test max\n";

    // Create buffers
    const float Aval[] = { 0.1f, 0.02f, 0.3f, 0.04f };
    const float Bval[] = { 0.01f, 0.2f, 0.03f, 0.4f };
    ImageBuf A         = filled_image(Aval);
    ImageBuf B         = filled_image(Bval);

    // Test max of images
    ImageBuf R = ImageBufAlgo::max(A, B);
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r)
        for (int c = 0, nc = R.nchannels(); c < nc; ++c)
            OIIO_CHECK_EQUAL(r[c], std::max(Aval[c], Bval[c]));

    // Test max of image and constant color
    ImageBuf D = ImageBufAlgo::max(A, Bval);
    auto comp  = ImageBufAlgo::compare(R, D, 1e-6f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
}



// Test ImageBuf::over
void
test_over(TypeDesc dtype = TypeFloat)
{
    std::cout << "test over " << dtype << "\n";

    ROI roi(2, 4, 1, 3);  // region with fg

    // Create buffers
    const float BGval[] = { 0.5f, 0.0f, 0.0f, 0.5f };
    ImageBuf BG         = filled_image(BGval, dtype);

    ImageBuf FG         = filled_image({ 0.0f, 0.0f, 0.0f, 0.0f }, dtype);
    const float FGval[] = { 0.0f, 0.5f, 0.0f, 0.5f };
    ImageBufAlgo::fill(FG, cspan<float>(FGval), roi);

    // value it should be where composited
    const float comp_val[] = { 0.25f, 0.5f, 0.0f, 0.75f };

    // Test over
    ImageBuf R = ImageBufAlgo::over(FG, BG);
    int nc     = R.nchannels();
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r) {
        if (roi.contains(r.x(), r.y()))
            for (int c = 0; c < nc; ++c)
                OIIO_CHECK_EQUAL(R.getchannel(r.x(), r.y(), 0, c), comp_val[c]);
        else
            for (int c = 0; c < nc; ++c)
                OIIO_CHECK_EQUAL(R.getchannel(r.x(), r.y(), 0, c), BGval[c]);
    }

    // Timing
    Benchmarker bench;
    bench.trials(ntrials);
    bench.iterations(iterations);
    ImageSpec onekfloat(1000, 1000, 4, TypeFloat);
    BG = filled_image(BGval, 1000, 1000);
    FG = filled_image({ 0.0f, 0.0f, 0.0f, 0.0f }, 1000, 1000);
    ImageBufAlgo::fill(FG, cspan<float>(FGval), ROI(250, 750, 100, 900));
    R.reset(onekfloat);
    bench("  IBA::over ", [&]() { ImageBufAlgo::over(R, FG, BG); });
}



// alpha_channel or z_channel that doesn't name a real channel: ImageBuf
// should drop it, and IBA should reject it if set later via specmod().
void
test_invalid_channel_designations()
{
    std::cout << "test invalid alpha_channel/z_channel\n";
    ImageSpec spec(2, 1, 4, TypeUInt8);
    spec.alpha_channel = 4;
    spec.z_channel     = 7;
    ImageBuf A(spec);
    OIIO_CHECK_EQUAL(A.spec().alpha_channel, -1);
    OIIO_CHECK_EQUAL(A.spec().z_channel, -1);
    OIIO_CHECK_EQUAL(A.nativespec().alpha_channel, -1);
    uint8_t pixels[8] = { 128, 128, 128, 255, 64, 64, 64, 255 };
    ImageBuf W(spec, pixels);
    OIIO_CHECK_EQUAL(W.spec().alpha_channel, -1);
    A.reset(spec);
    OIIO_CHECK_EQUAL(A.spec().alpha_channel, -1);

    A.specmod().alpha_channel = 4;
    ImageBuf R;
    OIIO_CHECK_FALSE(ImageBufAlgo::premult(R, A));
    OIIO_CHECK_ASSERT(R.has_error());
    (void)R.geterror();
    OIIO_CHECK_FALSE(ImageBufAlgo::unpremult(R, A));
    (void)R.geterror();
    OIIO_CHECK_FALSE(ImageBufAlgo::repremult(R, A));
    (void)R.geterror();
    OIIO_CHECK_FALSE(ImageBufAlgo::over(R, A, A));
    (void)R.geterror();

    ImageBuf B(ImageSpec(2, 1, 4, TypeUInt8));
    B.specmod().z_channel = 4;
    ImageBuf P = ImageBufAlgo::perpixel_op(B,
                                           [](span<float> d, cspan<float> s) {
                                               return true;
                                           });
    OIIO_CHECK_ASSERT(P.has_error());
    (void)P.geterror();
    // A bad dst is rejected too
    ROI roi;
    OIIO_CHECK_FALSE(ImageBufAlgo::IBAprep(roi, &B));
    (void)B.geterror();
}



// Float RGBA inputs into a dst that is not float RGBA, or into wrapped
// buffers with gaps between pixels, must not use the SIMD fast path.
void
test_over_rgbafloat_layouts()
{
    std::cout << "test over rgba float layouts\n";
    const int w = 8, h = 4;
    const float Aval[] = { 0.25f, 0.25f, 0.25f, 0.5f };
    const float Bval[] = { 0.5f, 0.5f, 0.5f, 1.0f };
    const float Rval[] = { 0.5f, 0.5f, 0.5f, 1.0f };
    ImageBuf A         = filled_image(Aval, w, h);
    ImageBuf B         = filled_image(Bval, w, h);
    const std::byte guard { 0xab };

    auto check_vals = [&](const ImageBuf& R, float tol) {
        float p[4];
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                R.getpixel(x, y, p);
                for (int c = 0; c < 4; ++c)
                    OIIO_CHECK_ASSERT(std::abs(p[c] - Rval[c]) <= tol);
            }
    };

    for (TypeDesc dt : { TypeUInt8, TypeHalf, TypeUInt16 }) {
        ImageSpec spec(w, h, 4, dt);
        size_t nbytes = spec.image_bytes();
        std::vector<std::byte> mem(nbytes * 4, guard);
        ImageBuf R(spec, span<std::byte>(mem.data(), nbytes));
        OIIO_CHECK_ASSERT(ImageBufAlgo::over(R, A, B));
        check_vals(R, 1.0f / 255.0f);
        OIIO_CHECK_ASSERT(std::all_of(mem.begin() + nbytes, mem.end(),
                                      [&](std::byte b) { return b == guard; }));
    }

    // Float images with a pixel stride of 8 floats: 4 channels + 4 unused
    const stride_t xstride = 8 * sizeof(float);
    ImageSpec spec(w, h, 4, TypeFloat);
    std::vector<float> Amem(w * h * 8, -1.0f), Rmem(w * h * 8, -1.0f);
    ImageBuf Astrided(spec, make_span(Amem), nullptr, xstride);
    ImageBufAlgo::copy(Astrided, A);
    ImageBuf R(spec);
    OIIO_CHECK_ASSERT(ImageBufAlgo::over(R, Astrided, B));
    check_vals(R, 0.0f);
    ImageBuf Rstrided(spec, make_span(Rmem), nullptr, xstride);
    OIIO_CHECK_ASSERT(ImageBufAlgo::over(Rstrided, A, B));
    check_vals(Rstrided, 0.0f);
    for (size_t p = 0; p < size_t(w * h); ++p)
        for (int c = 4; c < 8; ++c)
            OIIO_CHECK_EQUAL(Rmem[p * 8 + c], -1.0f);
}



// Test ImageBuf::zover
void
test_zover()
{
    std::cout << "test zover\n";

    ImageSpec spec(4, 4, 5, TypeFloat);
    spec.channelnames.assign({ "R", "G", "B", "A", "Z" });
    spec.z_channel = 4;

    ROI roi(2, 4, 1, 3);  // region with fg

    // Create buffers
    const float Aval[] = { 0.5f, 0.5, 0.5, 1.0f, 10.0f };  // z == 10
    ImageBuf A         = filled_image(Aval, spec);

    ImageBuf B         = filled_image({ 0.0f, 0.0f, 0.0f, 1.0f, 15.0f }, spec);
    const float Bval[] = { 1.0f, 1.0f, 1.0f, 1.0f, 5.0f };
    ImageBufAlgo::fill(B, cspan<float>(Bval), roi);

    // Test zover
    ImageBuf R = ImageBufAlgo::zover(A, B, true);
    int nc     = R.nchannels();
    for (ImageBuf::ConstIterator<float> r(R); !r.done(); ++r) {
        if (roi.contains(r.x(), r.y()))
            for (int c = 0; c < nc; ++c)
                OIIO_CHECK_EQUAL(R.getchannel(r.x(), r.y(), 0, c), Bval[c]);
        else
            for (int c = 0; c < nc; ++c)
                OIIO_CHECK_EQUAL(R.getchannel(r.x(), r.y(), 0, c), Aval[c]);
    }
}



// Test ImageBuf::resample
// resample_hwy() ignores its `interpolate` argument and always bilerps, so
// nearest sampling has to stay off that path. Highway is off by default, so a
// reference image would not exercise this; compare the two settings instead.
void
test_resample_hwy_nearest()
{
    std::cout << "test resample nearest is not routed to Highway\n";

    int prev_hwy = 0;
    OIIO::getattribute("enable_hwy", prev_hwy);

    // Neighbouring pixels must differ, or bilerp and nearest would agree and
    // the test would pass on broken code.
    ImageSpec srcspec(64, 48, 4, TypeFloat);
    ImageBuf src(srcspec);
    for (ImageBuf::Iterator<float> it(src); !it.done(); ++it)
        for (int c = 0; c < 4; ++c)
            it[c] = float(((it.x() + it.y() + c) % 7) * 0.125f);

    ImageSpec dstspec(37, 29, 4, TypeFloat);
    ImageBuf without_hwy(dstspec), with_hwy(dstspec);
    OIIO::attribute("enable_hwy", 0);
    OIIO_CHECK_ASSERT(ImageBufAlgo::resample(without_hwy, src, false));
    OIIO::attribute("enable_hwy", 1);
    OIIO_CHECK_ASSERT(ImageBufAlgo::resample(with_hwy, src, false));
    OIIO::attribute("enable_hwy", prev_hwy);

    OIIO_CHECK_EQUAL(memcmp(with_hwy.localpixels(), without_hwy.localpixels(),
                            dstspec.image_bytes()),
                     0);
}

// Same pixels as `src`, but with a gap between scanlines and, optionally,
// a gap between pixels. `storage` owns the memory and must outlive the result.
// Row padding is legal for a source the tables handle -- contiguous_scanline()
// permits it -- so it has to be read through the real scanline stride. Pixel
// padding is not, and selects the per-pixel fallback instead.
static ImageBuf
padded_copy(const ImageBuf& src, bool pad_pixels,
            std::unique_ptr<char[]>& storage)
{
    const ImageSpec& spec(src.spec());
    stride_t chansize = stride_t(spec.format.size());
    stride_t xstride  = chansize * (spec.nchannels + (pad_pixels ? 1 : 0));
    stride_t ystride  = xstride * (spec.width + 1);
    storage.reset(new char[size_t(ystride) * spec.height]);
    memset(storage.get(), 0, size_t(ystride) * spec.height);
    ImageBuf padded(spec, storage.get(), xstride, ystride);
    ImageBufAlgo::paste(padded, spec.x, spec.y, spec.z, 0, src);
    return padded;
}



// The tables are a pure optimization: they must reproduce the per-pixel path
// exactly, so this compares the two rather than checking against a tolerance,
// which would hide the one-pixel shift a mistake in the mapping arithmetic
// actually causes. Pixel padding is what selects the fallback -- there is no
// runtime switch to flip, the dispatch is by capability. Highway is not
// bit-exact with either path, so turn it off (HWY_TEST may have left it on).
static void
check_against_fallback(const ImageBuf& src, const ImageSpec& dstspec,
                       bool interpolate)
{
    int prev_hwy = 0;
    OIIO::getattribute("enable_hwy", prev_hwy);
    OIIO::attribute("enable_hwy", 0);

    std::unique_ptr<char[]> fast_mem, slow_mem;
    ImageBuf fast_src = padded_copy(src, false, fast_mem);
    ImageBuf slow_src = padded_copy(src, true, slow_mem);
    ImageBuf fast(dstspec), slow(dstspec);
    OIIO_CHECK_ASSERT(ImageBufAlgo::resample(fast, fast_src, interpolate));
    OIIO_CHECK_ASSERT(ImageBufAlgo::resample(slow, slow_src, interpolate));
    OIIO::attribute("enable_hwy", prev_hwy);
    if (memcmp(fast.localpixels(), slow.localpixels(), dstspec.image_bytes())
        == 0)
        return;
    auto cr = ImageBufAlgo::compare(fast, slow, 0.0f, 0.0f);
    Strutil::print("    interp={} {}x{} nch={} type={}: maxerror={:g} "
                   "({} of {} values differ)\n",
                   int(interpolate), dstspec.width, dstspec.height,
                   dstspec.nchannels, dstspec.format, cr.maxerror, cr.nfail,
                   size_t(dstspec.width) * dstspec.height * dstspec.nchannels);
    OIIO_CHECK_ASSERT(false && "resample paths disagree");
}



// resample() with channel ranges that don't fit the source: more dst channels
// than src, a range past the last channel, and a negative chbegin.
void
test_resample_channel_bounds()
{
    std::cout << "test resample channel bounds\n";

    ImageBuf src(ImageSpec(64, 48, 3, TypeFloat));
    ImageBufAlgo::fill(src, { 0.25f, 0.5f, 0.75f });
    const float untouched = 9.0f;

    for (bool interp : { false, true }) {
        // Extra dst channels have no source, so are left alone
        ImageBuf wide(ImageSpec(33, 27, 5, TypeFloat));
        ImageBufAlgo::fill(wide, { untouched, untouched, untouched, untouched,
                                   untouched });
        OIIO_CHECK_ASSERT(ImageBufAlgo::resample(wide, src, interp));
        OIIO_CHECK_EQUAL(wide.getchannel(1, 1, 0, 0), 0.25f);
        OIIO_CHECK_EQUAL(wide.getchannel(1, 1, 0, 1), 0.5f);
        OIIO_CHECK_EQUAL(wide.getchannel(1, 1, 0, 2), 0.75f);
        OIIO_CHECK_EQUAL(wide.getchannel(1, 1, 0, 3), untouched);
        OIIO_CHECK_EQUAL(wide.getchannel(1, 1, 0, 4), untouched);

        // A range past the last channel changes nothing
        ImageBuf none(ImageSpec(33, 27, 3, TypeFloat));
        ImageBufAlgo::fill(none, { untouched, untouched, untouched });
        ROI past     = none.roi();
        past.chbegin = 10;
        past.chend   = 20;
        OIIO_CHECK_ASSERT(ImageBufAlgo::resample(none, src, interp, past));
        OIIO_CHECK_EQUAL(none.getchannel(1, 1, 0, 0), untouched);
        OIIO_CHECK_EQUAL(none.getchannel(1, 1, 0, 2), untouched);

        // A negative chbegin behaves like 0
        ImageBuf below(ImageSpec(33, 27, 3, TypeFloat));
        ImageBufAlgo::fill(below, { untouched, untouched, untouched });
        ROI neg     = below.roi();
        neg.chbegin = -5;
        OIIO_CHECK_ASSERT(ImageBufAlgo::resample(below, src, interp, neg));
        OIIO_CHECK_EQUAL(below.getchannel(1, 1, 0, 0), 0.25f);
        OIIO_CHECK_EQUAL(below.getchannel(1, 1, 0, 2), 0.75f);
    }
}



// Ops writing into a pre-allocated dst with more channels than src must
// leave the channels src lacks alone, not read them from the following src
// pixels (or past the end of src).
void
test_dst_more_channels_than_src()
{
    std::cout << "test dst with more channels than src\n";
    const int nsrc = 2, ndst = 6;
    ImageBuf src(ImageSpec(4, 4, nsrc, TypeFloat));
    {
        float v = 1.0f;
        for (ImageBuf::Iterator<float> s(src); !s.done(); ++s)
            for (int c = 0; c < nsrc; ++c)
                s[c] = v++;
    }
    ImageBuf one(ImageSpec(4, 4, 1, TypeFloat));
    ImageBufAlgo::fill(one, { 2.0f });
    ImageBuf stbuf(ImageSpec(4, 4, 2, TypeFloat));
    ImageBufAlgo::fill(stbuf, { 0.5f, 0.5f });

    using Op = std::function<bool(ImageBuf&, ROI)>;
    const std::pair<const char*, Op> ops[] = {
        { "clamp",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::clamp(d, src,
                                         -std::numeric_limits<float>::max(),
                                         std::numeric_limits<float>::max(),
                                         false, r);
          } },
        { "contrast_remap",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::contrast_remap(d, src, 0.0f, 1.0f, 0.0f,
                                                  1.0f, 1.0f, 0.5f, r);
          } },
        { "invert",
          [&](ImageBuf& d, ROI r) { return ImageBufAlgo::invert(d, src, r); } },
        { "mad iii",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::mad(d, src, src, src, r);
          } },
        { "mad icc",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::mad(d, src, 2.0f, 3.0f, r);
          } },
        { "scale",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::scale(d, src, one, ImageBufAlgo::KWArgs(),
                                         r);
          } },
        { "st_warp",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::st_warp(d, src, stbuf, "", 0.0f, 0, 1, false,
                                           false, r);
          } },
        { "resize",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::resize(d, src, ImageBufAlgo::KWArgs(), r);
          } },
        { "colorconvert",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::colorconvert(d, src, "linear", "sRGB", false,
                                                "", "", nullptr, r);
          } },
        { "flip",
          [&](ImageBuf& d, ROI r) { return ImageBufAlgo::flip(d, src, r); } },
        { "flop",
          [&](ImageBuf& d, ROI r) { return ImageBufAlgo::flop(d, src, r); } },
        { "rotate90", [&](ImageBuf& d,
                          ROI r) { return ImageBufAlgo::rotate90(d, src, r); } },
        { "rotate180",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::rotate180(d, src, r);
          } },
        { "rotate270",
          [&](ImageBuf& d, ROI r) {
              return ImageBufAlgo::rotate270(d, src, r);
          } },
    };
    for (auto& op : ops) {
        // The src channels should match the same op into a fresh dst
        ImageBuf ref;
        OIIO_CHECK_ASSERT(op.second(ref, ROI()));
        // Both with no ROI and with a ROI spanning all of dst's channels
        for (int withroi = 0; withroi < 2; ++withroi) {
            ImageBuf dst(ImageSpec(4, 4, ndst, TypeFloat));
            ImageBufAlgo::fill(dst,
                               { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f });
            bool ok = op.second(dst, withroi ? dst.roi() : ROI());
            OIIO_CHECK_ASSERT(ok);
            int bad = 0, wrong = 0;
            for (ImageBuf::ConstIterator<float> d(dst); !d.done(); ++d) {
                for (int c = 0; c < nsrc; ++c)
                    wrong += (std::abs(d[c]
                                       - ref.getchannel(d.x(), d.y(), d.z(), c))
                              > 1e-6f);
                for (int c = nsrc; c < ndst; ++c)
                    bad += (d[c] != -1.0f);
            }
            if (bad || wrong)
                Strutil::print("  {} (roi={}): {} absent-channel values set, "
                               "{} src-channel values wrong\n",
                               op.first, withroi, bad, wrong);
            OIIO_CHECK_EQUAL(bad, 0);
            OIIO_CHECK_EQUAL(wrong, 0);
        }
    }

    // flatten: deep RGBAZ src into a wider flat dst
    {
        ImageBuf rgba(ImageSpec(4, 4, 4, TypeFloat));
        ImageBufAlgo::fill(rgba, { 0.25f, 0.5f, 0.75f, 0.5f });
        ImageBuf deep = ImageBufAlgo::deepen(rgba);
        int ndeep     = deep.nchannels();
        ImageBuf dst(ImageSpec(4, 4, ndeep + 2, TypeFloat));
        std::vector<float> fillval(ndeep + 2, -1.0f);
        ImageBufAlgo::fill(dst, fillval);
        OIIO_CHECK_ASSERT(ImageBufAlgo::flatten(dst, deep));
        OIIO_CHECK_EQUAL(dst.getchannel(1, 1, 0, ndeep), -1.0f);
        OIIO_CHECK_EQUAL(dst.getchannel(1, 1, 0, ndeep + 1), -1.0f);
    }

    // Mismatched image operands: only mutual channels are computed, the
    // rest of a freshly allocated result is zero.
    {
        ImageBuf r;
        OIIO_CHECK_ASSERT(ImageBufAlgo::mad(r, src, one, src));
        OIIO_CHECK_EQUAL(r.nchannels(), nsrc);
        OIIO_CHECK_EQUAL(r.getchannel(0, 0, 0, 0), 1.0f * 2.0f + 1.0f);
        OIIO_CHECK_EQUAL(r.getchannel(0, 0, 0, 1), 0.0f);

        ImageBuf p = ImageBufAlgo::perpixel_op(
            src, one, [](span<float> d, cspan<float> a, cspan<float> b) {
                for (size_t c = 0; c < d.size(); ++c)
                    d[c] = a[c] + b[c];
                return true;
            });
        OIIO_CHECK_EQUAL(p.nchannels(), nsrc);
        OIIO_CHECK_EQUAL(p.getchannel(0, 0, 0, 0), 1.0f + 2.0f);
        OIIO_CHECK_EQUAL(p.getchannel(0, 0, 0, 1), 0.0f);
    }

    // Same with non-float operands, which go through conversion buffers
    {
        ImageBuf a8(ImageSpec(4, 4, 4, TypeUInt8));
        ImageBufAlgo::fill(a8, { 0.2f, 0.4f, 0.6f, 0.8f });
        ImageBuf b8(ImageSpec(4, 4, 1, TypeUInt8));
        ImageBufAlgo::fill(b8, { 0.4f });
        ImageBuf p = ImageBufAlgo::perpixel_op(
            a8, b8, [](span<float> d, cspan<float> a, cspan<float> b) {
                OIIO_CHECK_EQUAL(d.size(), 1);
                for (size_t c = 0; c < d.size(); ++c)
                    d[c] = a[c] + b[c];
                return true;
            });
        OIIO_CHECK_EQUAL(p.nchannels(), 4);
        OIIO_CHECK_EQUAL_THRESH(p.getchannel(1, 1, 0, 0), 0.6f, 1e-3f);
        for (int c = 1; c < 4; ++c)
            OIIO_CHECK_EQUAL(p.getchannel(1, 1, 0, c), 0.0f);
    }

    // A ROI selecting only channels src lacks leaves dst untouched
    {
        ROI roi(0, 4, 0, 4, 0, 1, 4, ndst);
        const std::pair<const char*, std::function<bool(ImageBuf&)>> ops[] = {
            { "st_warp",
              [&](ImageBuf& d) {
                  return ImageBufAlgo::st_warp(d, src, stbuf, "", 0.0f, 0, 1,
                                               false, false, roi);
              } },
            { "resize",
              [&](ImageBuf& d) {
                  return ImageBufAlgo::resize(d, src, ImageBufAlgo::KWArgs(),
                                              roi);
              } },
        };
        for (auto& op : ops) {
            ImageBuf dst(ImageSpec(4, 4, ndst, TypeFloat));
            ImageBufAlgo::fill(dst,
                               { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f });
            OIIO_CHECK_ASSERT(op.second(dst));
            int bad = 0;
            for (ImageBuf::ConstIterator<float> d(dst); !d.done(); ++d)
                for (int c = 0; c < ndst; ++c)
                    bad += (d[c] != -1.0f);
            if (bad)
                Strutil::print("  {} empty channel range: {} values set\n",
                               op.first, bad);
            OIIO_CHECK_EQUAL(bad, 0);
        }
    }

    // colorconvert transforms the color channels together, so a channel
    // range not starting at 0 or excluding a color channel is an error,
    // and leaves dst untouched.
    {
        ImageBuf csrc(ImageSpec(4, 4, 3, TypeFloat));
        ImageBufAlgo::fill(csrc, { 0.25f, 0.5f, 0.75f });
        const std::pair<const ImageBuf*, ROI> bad_cases[] = {
            { &src, ROI(0, 4, 0, 4, 0, 1, 4, ndst) },
            { &csrc, ROI(0, 4, 0, 4, 0, 1, 1, 3) },
            { &csrc, ROI(0, 4, 0, 4, 0, 1, 0, 2) },
        };
        for (auto& bc : bad_cases) {
            ImageBuf dst(ImageSpec(4, 4, ndst, TypeFloat));
            ImageBufAlgo::fill(dst,
                               { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f });
            OIIO_CHECK_ASSERT(
                !ImageBufAlgo::colorconvert(dst, *bc.first, "linear", "sRGB",
                                            false, "", "", nullptr, bc.second));
            OIIO_CHECK_ASSERT(dst.has_error());
            dst.geterror();
            int bad = 0;
            for (ImageBuf::ConstIterator<float> d(dst); !d.done(); ++d)
                for (int c = 0; c < ndst; ++c)
                    bad += (d[c] != -1.0f);
            OIIO_CHECK_EQUAL(bad, 0);
        }
        // ...and doesn't allocate an uninitialized dst
        ImageBuf fresh;
        OIIO_CHECK_ASSERT(
            !ImageBufAlgo::colorconvert(fresh, csrc, "linear", "sRGB", false,
                                        "", "", nullptr,
                                        ROI(0, 4, 0, 4, 0, 1, 1, 3)));
        OIIO_CHECK_ASSERT(!fresh.initialized());
        fresh.geterror();
        // ...including for an in-place no-op conversion
        OIIO_CHECK_ASSERT(
            !ImageBufAlgo::colorconvert(csrc, csrc, "linear", "linear", false,
                                        "", "", nullptr,
                                        ROI(0, 4, 0, 4, 0, 1, 1, 3)));
        OIIO_CHECK_ASSERT(csrc.has_error());
        csrc.geterror();
    }

    // A ROI excluding alpha converts the color, still unpremultiplying by
    // alpha, and leaves alpha unaltered.
    {
        ImageBuf csrc(ImageSpec(4, 4, 4, TypeFloat));
        ImageBufAlgo::fill(csrc, { 0.1f, 0.2f, 0.3f, 0.5f });
        ImageBuf full = ImageBufAlgo::colorconvert(csrc, "linear", "sRGB",
                                                   true);
        ImageBuf dst(ImageSpec(4, 4, 4, TypeFloat));
        ImageBufAlgo::fill(dst, { -1.0f, -1.0f, -1.0f, -1.0f });
        OIIO_CHECK_ASSERT(
            ImageBufAlgo::colorconvert(dst, csrc, "linear", "sRGB", true, "",
                                       "", nullptr,
                                       ROI(0, 4, 0, 4, 0, 1, 0, 3)));
        for (int c = 0; c < 3; ++c)
            OIIO_CHECK_EQUAL_THRESH(dst.getchannel(1, 1, 0, c),
                                    full.getchannel(1, 1, 0, c), 1e-6f);
        OIIO_CHECK_EQUAL(dst.getchannel(1, 1, 0, 3), -1.0f);
    }

    // resize honors a ROI that starts past channel 0
    {
        ImageBuf dst(ImageSpec(4, 4, ndst, TypeFloat));
        ImageBufAlgo::fill(dst, { -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, -1.0f });
        OIIO_CHECK_ASSERT(ImageBufAlgo::resize(dst, src, ImageBufAlgo::KWArgs(),
                                               ROI(0, 4, 0, 4, 0, 1, 1, 2)));
        OIIO_CHECK_EQUAL(dst.getchannel(1, 1, 0, 0), -1.0f);
        OIIO_CHECK_NE(dst.getchannel(1, 1, 0, 1), -1.0f);
    }

    // A negative chbegin with an uninitialized dst behaves like 0
    {
        ImageBuf dst;
        OIIO_CHECK_ASSERT(ImageBufAlgo::resize(dst, src, ImageBufAlgo::KWArgs(),
                                               ROI(0, 4, 0, 4, 0, 1, -1, 2)));
        OIIO_CHECK_EQUAL(dst.nchannels(), nsrc);
        OIIO_CHECK_EQUAL_THRESH(dst.getchannel(1, 1, 0, 0),
                                src.getchannel(1, 1, 0, 0), 1e-5f);
        OIIO_CHECK_EQUAL_THRESH(dst.getchannel(1, 1, 0, 1),
                                src.getchannel(1, 1, 0, 1), 1e-5f);
    }

    // fixNonFinite repairs only the channels src has
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        ImageBuf dst(ImageSpec(4, 4, ndst, TypeFloat));
        ImageBufAlgo::fill(dst, { -1.0f, -1.0f, nan, nan, nan, nan });
        OIIO_CHECK_ASSERT(
            ImageBufAlgo::fixNonFinite(dst, src, ImageBufAlgo::NONFINITE_BLACK));
        OIIO_CHECK_EQUAL(dst.getchannel(1, 1, 0, 0),
                         src.getchannel(1, 1, 0, 0));
        OIIO_CHECK_ASSERT(std::isnan(dst.getchannel(1, 1, 0, nsrc)));
    }

    // scale with the 1-channel operand first and an explicit ROI into an
    // uninitialized dst computes all of the other operand's channels
    {
        ImageBuf dst;
        OIIO_CHECK_ASSERT(ImageBufAlgo::scale(dst, one, src,
                                              ImageBufAlgo::KWArgs(),
                                              ROI(0, 4, 0, 4, 0, 1, 0, nsrc)));
        OIIO_CHECK_EQUAL(dst.nchannels(), nsrc);
        for (int c = 0; c < nsrc; ++c)
            OIIO_CHECK_EQUAL(dst.getchannel(1, 1, 0, c),
                             2.0f * src.getchannel(1, 1, 0, c));
    }

    // Deep copy into a dst with more channels: a sample count mismatch is
    // an error that leaves dst alone, unless the dst pixel is empty;
    // matching counts copy the shared channels, and an empty channel range
    // does nothing.
    {
        ImageBuf rgba(ImageSpec(4, 4, 4, TypeFloat));
        ImageBufAlgo::fill(rgba, { 0.25f, 0.5f, 0.75f, 0.5f });
        ImageBuf deep = ImageBufAlgo::deepen(rgba);
        int ndeep     = deep.nchannels();
        ImageSpec dspec(4, 4, ndeep + 2, TypeFloat);
        dspec.deep = true;
        ImageBuf empty_dst(dspec);
        OIIO_CHECK_ASSERT(ImageBufAlgo::copy(empty_dst, deep));
        OIIO_CHECK_EQUAL(empty_dst.deep_samples(1, 1, 0), 1);
        OIIO_CHECK_EQUAL(empty_dst.deep_value(1, 1, 0, 0, 0), 0.25f);

        ImageBuf dst(dspec);
        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                dst.set_deep_samples(x, y, 0, 2);
        OIIO_CHECK_ASSERT(!ImageBufAlgo::copy(dst, deep));
        OIIO_CHECK_ASSERT(dst.has_error());
        dst.geterror();
        OIIO_CHECK_EQUAL(dst.deep_samples(1, 1, 0), 2);

        for (int y = 0; y < 4; ++y)
            for (int x = 0; x < 4; ++x)
                dst.set_deep_samples(x, y, 0, 1);
        dst.set_deep_value(1, 1, 0, ndeep, 0, -1.0f);
        ROI empty(0, 4, 0, 4, 0, 1, ndeep, ndeep + 2);
        OIIO_CHECK_ASSERT(ImageBufAlgo::copy(dst, deep, TypeUnknown, empty));
        OIIO_CHECK_EQUAL(dst.deep_value(1, 1, 0, 0, 0), 0.0f);
        OIIO_CHECK_ASSERT(ImageBufAlgo::copy(dst, deep));
        OIIO_CHECK_EQUAL(dst.deep_samples(1, 1, 0), 1);
        OIIO_CHECK_EQUAL(dst.deep_value(1, 1, 0, 0, 0), 0.25f);
        OIIO_CHECK_EQUAL(dst.deep_value(1, 1, 0, ndeep, 0), -1.0f);

        // An uninitialized dst has nothing to lose, so a channel subset
        // starting past 0 is fine
        ImageBuf fresh;
        OIIO_CHECK_ASSERT(ImageBufAlgo::copy(fresh, deep, TypeUnknown,
                                             ROI(0, 4, 0, 4, 0, 1, 1, ndeep)));
        OIIO_CHECK_EQUAL(fresh.deep_value(1, 1, 0, 1, 0), 0.5f);

        // deep_merge copies into the empty dst it allocates, so a channel
        // subset ROI works
        ImageBuf merged;
        OIIO_CHECK_ASSERT(
            ImageBufAlgo::deep_merge(merged, deep, deep, true,
                                     ROI(0, 4, 0, 4, 0, 1, 0, 3)));
        OIIO_CHECK_EQUAL(merged.deep_value(1, 1, 0, 0, 0), 0.25f);

        // ...but when that copy is refused, deep_merge leaves a populated
        // dst alone rather than merging into it anyway
        ImageBuf populated = ImageBufAlgo::deepen(rgba);
        populated.set_deep_samples(1, 1, 0, 2);
        populated.set_deep_value(1, 1, 0, 0, 1, -1.0f);
        OIIO_CHECK_ASSERT(
            !ImageBufAlgo::deep_merge(populated, deep, deep, false,
                                      ROI(0, 4, 0, 4, 0, 1, 0, 3)));
        OIIO_CHECK_ASSERT(populated.has_error());
        populated.geterror();
        OIIO_CHECK_EQUAL(populated.deep_samples(1, 1, 0), 2);
        OIIO_CHECK_EQUAL(populated.deep_value(1, 1, 0, 0, 1), -1.0f);
        // Same for fixNonFinite
        const float nan = std::numeric_limits<float>::quiet_NaN();
        populated.set_deep_value(1, 1, 0, 0, 1, nan);
        OIIO_CHECK_ASSERT(
            !ImageBufAlgo::fixNonFinite(populated, deep,
                                        ImageBufAlgo::NONFINITE_BLACK, nullptr,
                                        ROI(0, 4, 0, 4, 0, 1, 0, 3)));
        OIIO_CHECK_ASSERT(populated.has_error());
        populated.geterror();
        OIIO_CHECK_ASSERT(std::isnan(populated.deep_value(1, 1, 0, 0, 1)));
    }

    // Very many channels: the mutual clamp must still use the source's
    // channel count
    {
        const int nbig = 10000;
        ImageBuf bigsrc(ImageSpec(1, 1, nbig, TypeFloat));
        ImageBuf bigdst(ImageSpec(1, 1, nbig + 1, TypeFloat));
        ImageBufAlgo::fill(bigsrc, std::vector<float>(nbig, 0.5f));
        ImageBufAlgo::fill(bigdst, std::vector<float>(nbig + 1, -1.0f));
        OIIO_CHECK_ASSERT(
            ImageBufAlgo::clamp(bigdst, bigsrc, 0.0f, 1.0f, false,
                                ROI(0, 1, 0, 1, 0, 1, 0, nbig + 1)));
        OIIO_CHECK_EQUAL(bigdst.getchannel(0, 0, 0, nbig - 1), 0.5f);
        OIIO_CHECK_EQUAL(bigdst.getchannel(0, 0, 0, nbig), -1.0f);
    }

    // A channel range wholly past the image's channels is empty, and must
    // not size anything by the requested channel numbers
    {
        ImageBuf rgb(ImageSpec(4, 4, 3, TypeFloat));
        ImageBufAlgo::fill(rgb, { 0.25f, 0.5f, 0.75f });
        OIIO_CHECK_ASSERT(ImageBufAlgo::zero(rgb, ROI(0, 4, 0, 4, 0, 1,
                                                      1000000000, 1000000001)));
        OIIO_CHECK_EQUAL(rgb.getchannel(1, 1, 0, 2), 0.75f);
    }

    // copy into an uninitialized dst: no channels is an error, and a
    // channel subset keeps only the matching channel descriptions
    {
        ImageSpec spec(4, 4, 4, TypeFloat);
        spec.channelformats = { TypeHalf, TypeHalf, TypeHalf, TypeFloat };
        ImageBuf rgba(spec);
        ImageBuf none;
        OIIO_CHECK_ASSERT(!ImageBufAlgo::copy(none, rgba, TypeUnknown,
                                              ROI(0, 4, 0, 4, 0, 1, 0, 0)));
        OIIO_CHECK_ASSERT(none.has_error());
        none.geterror();
        ImageBuf rgb;
        OIIO_CHECK_ASSERT(ImageBufAlgo::copy(rgb, rgba, TypeUnknown,
                                             ROI(0, 4, 0, 4, 0, 1, 0, 3)));
        OIIO_CHECK_EQUAL(rgb.nchannels(), 3);
        OIIO_CHECK_EQUAL(rgb.spec().channelnames.size(), 3);
        OIIO_CHECK_EQUAL(rgb.spec().alpha_channel, -1);
    }

    // transpose honors a channel range not starting at 0, and ignores a
    // negative chbegin
    {
        ImageBuf rgb(ImageSpec(4, 4, 3, TypeFloat));
        ImageBufAlgo::fill(rgb, { 0.25f, 0.5f, 0.75f });
        ImageBuf dst(ImageSpec(4, 4, 3, TypeFloat));
        ImageBufAlgo::fill(dst, { -1.0f, -1.0f, -1.0f });
        OIIO_CHECK_ASSERT(
            ImageBufAlgo::transpose(dst, rgb, ROI(0, 4, 0, 4, 0, 1, 2, 3)));
        OIIO_CHECK_EQUAL(dst.getchannel(1, 2, 0, 1), -1.0f);
        OIIO_CHECK_EQUAL(dst.getchannel(1, 2, 0, 2), 0.75f);
        ImageBuf fresh;
        OIIO_CHECK_ASSERT(
            ImageBufAlgo::transpose(fresh, rgb, ROI(0, 4, 0, 4, 0, 1, -1, 1)));
        OIIO_CHECK_EQUAL(fresh.getchannel(1, 2, 0, 0), 0.25f);
    }

    // A sourceless op into an uninitialized dst with a channel range not
    // starting at 0 fills the requested channels
    {
        ImageBuf fresh;
        OIIO_CHECK_ASSERT(ImageBufAlgo::fill(fresh, { 0.25f, 0.5f, 0.75f },
                                             ROI(0, 4, 0, 4, 0, 1, 2, 3)));
        OIIO_CHECK_EQUAL(fresh.nchannels(), 3);
        OIIO_CHECK_EQUAL(fresh.getchannel(1, 1, 0, 0), 0.0f);
        OIIO_CHECK_EQUAL(fresh.getchannel(1, 1, 0, 2), 0.75f);
    }

    // st_warp rejects negative ST channel indices
    {
        ImageBuf rgb(ImageSpec(4, 4, 3, TypeFloat));
        ImageBuf st(ImageSpec(4, 4, 2, TypeFloat));
        ImageBuf dst;
        OIIO_CHECK_ASSERT(
            !ImageBufAlgo::st_warp(dst, rgb, st, "", 0.0f, -1, 1));
        OIIO_CHECK_ASSERT(dst.has_error());
        dst.geterror();
    }
}



// Nearest resampling must pick the same source pixel as the mapping in the
// OIIO docs, and must be black wherever the destination maps outside the
// source data window. The crop case is what distinguishes a data window from
// a full window, and is not exercised by an ordinary resize.
void
test_resample_correctness()
{
    std::cout << "test resample correctness\n";

    // Source pixel (x,y) holds the value x + 10*y, so a resampled pixel
    // identifies exactly which source pixel it came from.
    const int srcsize = 4;
    ImageBuf src(ImageSpec(srcsize, srcsize, 1, TypeFloat));
    for (ImageBuf::Iterator<float> it(src); !it.done(); ++it)
        it[0] = float(it.x() + 10 * it.y());

    // Both a magnification and a reduction, checked against the mapping
    // evaluated independently here.
    for (int dstsize : { 8, 2 }) {
        ImageBuf dst(ImageSpec(dstsize, dstsize, 1, TypeFloat));
        OIIO_CHECK_ASSERT(ImageBufAlgo::resample(dst, src, false));
        for (ImageBuf::ConstIterator<float> it(dst); !it.done(); ++it) {
            int sx = int((it.x() + 0.5f) / dstsize * srcsize);
            int sy = int((it.y() + 0.5f) / dstsize * srcsize);
            OIIO_CHECK_EQUAL(it[0], float(sx + 10 * sy));
        }
    }

    // A source whose data window is a 2x2 crop of a 4x4 full window. The
    // destination covers the whole full window, so its outer ring must come
    // out black rather than clamped or out of bounds.
    ImageSpec cropspec(2, 2, 1, TypeFloat);
    cropspec.x = cropspec.y = 1;
    cropspec.full_x = cropspec.full_y = 0;
    cropspec.full_width = cropspec.full_height = 4;
    ImageBuf crop(cropspec);
    for (ImageBuf::Iterator<float> it(crop); !it.done(); ++it)
        it[0] = float(it.x() + 10 * it.y());

    ImageBuf dst(ImageSpec(4, 4, 1, TypeFloat));
    OIIO_CHECK_ASSERT(ImageBufAlgo::resample(dst, crop, false));
    for (ImageBuf::ConstIterator<float> it(dst); !it.done(); ++it) {
        bool inside = it.x() >= 1 && it.x() <= 2 && it.y() >= 1 && it.y() <= 2;
        float expected = inside ? float(it.x() + 10 * it.y()) : 0.0f;
        OIIO_CHECK_EQUAL(it[0], expected);
    }

    // Against the per-pixel path, for both sampling modes: uint8 because its
    // rescaling to [0,1] is the conversion most easily got wrong, float
    // because it is the one where a mapping error cannot hide in rounding.
    // One reduction and one magnification is enough -- the mapping is the
    // same arithmetic in both directions.
    for (auto type : { TypeUInt8, TypeFloat }) {
        float top[4]    = { 0.1f, 0.2f, 0.3f, 0.4f };
        float bottom[4] = { 0.9f, 0.8f, 0.7f, 0.6f };
        ImageBuf grad(ImageSpec(97, 61, 4, type));
        ImageBufAlgo::fill(grad, cspan<float>(top), cspan<float>(bottom));
        for (auto wh :
             { std::pair<int, int>(53, 79), std::pair<int, int>(211, 43) })
            for (bool interp : { false, true })
                check_against_fallback(grad,
                                       ImageSpec(wh.first, wh.second, 4, type),
                                       interp);
    }
}



void
test_resample()
{
    std::cout << "test resample\n";

    // Timing
    Benchmarker bench;
    bench.trials(ntrials);
    bench.iterations(iterations);
    bench.units(Benchmarker::Unit::us);

    ImageSpec spec_hd_rgba_f(1920, 1080, 4, TypeFloat);
    ImageSpec spec_hd_rgba_u8(1920, 1080, 4, TypeUInt8);
    ImageBuf buf_hd_rgba_f(spec_hd_rgba_f);
    ImageBuf buf_hd_rgba_u8(spec_hd_rgba_u8);
    float red_rgba[] = { 1.0, 0.0, 0.0, 1.0 };
    ImageBufAlgo::fill(buf_hd_rgba_f, red_rgba);
    ImageBufAlgo::fill(buf_hd_rgba_u8, red_rgba);
    ImageBuf smallf(ImageSpec(1024, 512, 4, TypeFloat));
    ImageBuf smallu8(ImageSpec(1024, 512, 4, TypeUInt8));
    bench("  IBA::resample HD->1024x512 rgba f->f    interp   ",
          [&]() { ImageBufAlgo::resample(smallf, buf_hd_rgba_f, true); });
    bench("  IBA::resample HD->1024x512 rgba f->u8   interp   ",
          [&]() { ImageBufAlgo::resample(smallu8, buf_hd_rgba_f, true); });
    bench("  IBA::resample HD->1024x512 rgba u8->u8  interp   ",
          [&]() { ImageBufAlgo::resample(smallu8, buf_hd_rgba_u8, true); });
    bench("  IBA::resample HD->1024x512 rgba f->f   no interp ",
          [&]() { ImageBufAlgo::resample(smallf, buf_hd_rgba_f, false); });
    bench("  IBA::resample HD->1024x512 rgba f->u8  no interp ",
          [&]() { ImageBufAlgo::resample(smallu8, buf_hd_rgba_f, false); });
    bench("  IBA::resample HD->1024x512 rgba u8->u8 no interp ",
          [&]() { ImageBufAlgo::resample(smallu8, buf_hd_rgba_u8, false); });

    // A nearest magnification: the reductions above cannot show the case
    // where consecutive destination pixels read the same source pixel.
    ImageBuf bigu8(ImageSpec(3840, 2160, 4, TypeUInt8));
    bench("  IBA::resample HD->4K      rgba u8->u8 no interp ",
          [&]() { ImageBufAlgo::resample(bigu8, buf_hd_rgba_u8, false); });
}



// Non-separable resize filters with different x and y tap radii. Each source
// pixel holds its row number, and a sentinel follows the buffer so that any
// read past its end shows up in the result.
static void
test_resize_nonseparable_radii()
{
    print("test resize non-separable filter, unequal x/y radii\n");
    auto run = [](const char* filter, int w, int h, int w2, int h2) {
        std::vector<float> mem(size_t(w) * h + 16, 1000.0f);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                mem[size_t(y) * w + x] = float(y);
        ImageBuf src(ImageSpec(w, h, 1, TypeFloat), mem.data());
        ImageBuf dst(ImageSpec(w2, h2, 1, TypeFloat));
        OIIO_CHECK_ASSERT(
            ImageBufAlgo::resize(dst, src, { { "filtername", filter } }));
        return dst;
    };

    // Shrink only in x: every output row keeps its value.
    ImageBuf disk = run("disk", 64, 16, 16, 16);
    ImageBuf rl3  = run("radial-lanczos3", 64, 16, 16, 16);
    for (int y = 0; y < 16; ++y)
        OIIO_CHECK_EQUAL_THRESH(disk.getchannel(8, y, 0, 0), float(y), 1e-5f);
    for (int y = 2; y < 14; ++y)
        OIIO_CHECK_EQUAL_THRESH(rl3.getchannel(8, y, 0, 0), float(y), 1e-4f);

    // Shrink only in y: output row y averages source rows 4y..4y+3.
    disk = run("disk", 16, 64, 16, 16);
    for (int y = 0; y < 16; ++y)
        OIIO_CHECK_EQUAL_THRESH(disk.getchannel(8, y, 0, 0), 4.0f * y + 1.5f,
                                1e-4f);
}



// Tests ImageBufAlgo::compare
void
test_compare()
{
    std::cout << "test compare\n";
    // Construct two identical 50% grey images
    const int WIDTH = 10, HEIGHT = 10, CHANNELS = 3;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    ImageBuf A(spec);
    ImageBuf B(spec);
    const float grey[CHANNELS] = { 0.5f, 0.5f, 0.5f };
    ImageBufAlgo::fill(A, cspan<float>(grey));
    ImageBufAlgo::fill(B, cspan<float>(grey));

    // Introduce some minor differences
    const int NDIFFS = 10;
    ImageBuf::Iterator<float> a(A);
    for (int i = 0; i < NDIFFS && a.valid(); ++i, ++a) {
        for (int c = 0; c < CHANNELS; ++c)
            a[c] = a[c] + 0.01f * i;
    }
    // We expect the differences to be { 0, 0.01, 0.02, 0.03, 0.04, 0.05,
    // 0.06, 0.07, 0.08, 0.09, 0, 0, ...}.
    const float failthresh = 0.05;
    const float warnthresh = 0.025;
    auto comp = ImageBufAlgo::compare(A, B, failthresh, warnthresh);
    // We expect 5 pixels to exceed the fail threshold, 7 pixels to
    // exceed the warn threshold, the maximum difference to be 0.09,
    // and the maximally different pixel to be (9,0).
    // The total error should be 3 chans * sum{0.01,...,0.09} / (pixels*chans)
    //   = 3 * 0.45 / (100*3) = 0.0045
    std::cout << "Testing comparison: " << comp.nfail << " failed, "
              << comp.nwarn << " warned, max diff = " << comp.maxerror << " @ ("
              << comp.maxx << ',' << comp.maxy << ")\n";
    std::cout << "   mean err " << comp.meanerror << ", RMS err "
              << comp.rms_error << ", PSNR = " << comp.PSNR << "\n";
    OIIO_CHECK_EQUAL(comp.nfail, 5);
    OIIO_CHECK_EQUAL(comp.nwarn, 7);
    OIIO_CHECK_EQUAL_THRESH(comp.maxerror, 0.09f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxx, 9);
    OIIO_CHECK_EQUAL(comp.maxy, 0);
    OIIO_CHECK_EQUAL_THRESH(comp.meanerror, 0.0045f, 1.0e-8f);

    // Relative comparison: warn at 5% of the difference, fail at 10% of the
    // difference. In row 0, we have:
    //    A:  0.50  0.50  0.50  0.50  0.50  0.50  0.50  0.50  0.50  0.50
    //    B:  0.50  0.51  0.52  0.53  0.54  0.55  0.56  0.57  0.58  0.59
    // mean:  0.50  0.505 0.51  0.515 0.52  0.525 0.53  0.535 0.54  0.545
    // diff:  0.0   0.01  0.02  0.03  0.04  0.05  0.06  0.07  0.08  0.09
    // fail?                                       x     x     x     x
    // warn?                     x     x     x     x     x     x     x
    comp = ImageBufAlgo::compare(A, B, 0.0f, 0.0f, 0.1f, 0.05f);
    // We expect 4 pixels to exceed the fail threshold, 7 pixels to
    // exceed the warn threshold, the maximum difference to be 0.09,
    // and the maximally different pixel to be (9,0).
    // The total error should be 3 chans * sum{0.01,...,0.09} / (pixels*chans)
    //   = 3 * 0.45 / (100*3) = 0.0045
    std::cout << "Testing relative comparison: " << comp.nfail << " failed, "
              << comp.nwarn << " warned, max diff = " << comp.maxerror << " @ ("
              << comp.maxx << ',' << comp.maxy << ")\n";
    std::cout << "   mean err " << comp.meanerror << ", RMS err "
              << comp.rms_error << ", PSNR = " << comp.PSNR << "\n";
    OIIO_CHECK_EQUAL(comp.nfail, 4);
    OIIO_CHECK_EQUAL(comp.nwarn, 7);
    OIIO_CHECK_EQUAL_THRESH(comp.maxerror, 0.09f, 1e-6f);
    OIIO_CHECK_EQUAL(comp.maxx, 9);
    OIIO_CHECK_EQUAL(comp.maxy, 0);
    OIIO_CHECK_EQUAL_THRESH(comp.meanerror, 0.0045f, 1.0e-8f);

    // Non-finite values: a single NaN or Inf mismatch must fail, and every
    // mismatched pixel must be counted.
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();
    ImageBufAlgo::fill(A, cspan<float>(grey));
    const float nanpix[CHANNELS] = { 0.5f, nan, 0.5f };
    A.setpixel(3, 4, cspan<float>(nanpix));
    comp = ImageBufAlgo::compare(A, B, failthresh, warnthresh);
    OIIO_CHECK_EQUAL(comp.nfail, 1);
    OIIO_CHECK_EQUAL(comp.nwarn, 1);
    OIIO_CHECK_ASSERT(std::isinf(comp.maxerror));
    OIIO_CHECK_EQUAL(comp.maxx, 3);
    OIIO_CHECK_EQUAL(comp.maxy, 4);
    OIIO_CHECK_EQUAL(comp.maxc, 1);
    comp = ImageBufAlgo::compare(B, A, failthresh, warnthresh);
    OIIO_CHECK_EQUAL(comp.nfail, 1);
    const float infpix[CHANNELS] = { inf, 0.5f, 0.5f };
    A.setpixel(5, 5, cspan<float>(infpix));
    comp = ImageBufAlgo::compare(A, B, failthresh, warnthresh);
    OIIO_CHECK_EQUAL(comp.nfail, 2);
    OIIO_CHECK_EQUAL(comp.nwarn, 2);
    OIIO_CHECK_ASSERT(std::isfinite(comp.meanerror));
    // Matching NaN and same-signed Inf still compare equal
    comp = ImageBufAlgo::compare(A, A, failthresh, warnthresh);
    OIIO_CHECK_EQUAL(comp.nfail, 0);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);
    // But +Inf vs -Inf does not
    ImageBuf C;
    C.copy(A);
    const float ninfpix[CHANNELS] = { -inf, 0.5f, 0.5f };
    C.setpixel(5, 5, cspan<float>(ninfpix));
    comp = ImageBufAlgo::compare(A, C, failthresh, warnthresh);
    OIIO_CHECK_EQUAL(comp.nfail, 1);
}



// Tests ImageBufAlgo::isConstantColor
void
test_isConstantColor()
{
    std::cout << "test isConstantColor\n";
    const int WIDTH = 10, HEIGHT = 10, CHANNELS = 3;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    ImageBuf A(spec);
    const float col[CHANNELS] = { 0.25, 0.5, 0.75 };
    ImageBufAlgo::fill(A, cspan<float>(col));

    float thecolor[CHANNELS] = { 0, 0, 0 };
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantColor(A), true);
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantColor(A, 0.0f, thecolor), true);
    OIIO_CHECK_EQUAL(col[0], thecolor[0]);
    OIIO_CHECK_EQUAL(col[1], thecolor[1]);
    OIIO_CHECK_EQUAL(col[2], thecolor[2]);

    // Now introduce a difference
    A.setpixel(2, 2, 0, { 0.25f, 0.51f, 0.75f });
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantColor(A), false);
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantColor(A, 0.0f,
                                                   span<float>(thecolor)),
                     false);
    // But not with lower threshold
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantColor(A, 0.015f), true);

    // Make sure ROI works
    ROI roi(0, WIDTH, 0, 2, 0, 1, 0, CHANNELS);  // should match for this ROI
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantColor(A, 0.0f, span<float>(), roi),
                     true);
}



// Tests ImageBufAlgo::isConstantChannel
void
test_isConstantChannel()
{
    std::cout << "test isConstantChannel\n";
    const int WIDTH = 10, HEIGHT = 10, CHANNELS = 3;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    ImageBuf A(spec);
    ImageBufAlgo::fill(A, { 0.25f, 0.5f, 0.75f });

    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantChannel(A, 1, 0.5f), true);

    // Now introduce a difference
    A.setpixel(2, 2, 0, { 0.25f, 0.51f, 0.75f });
    // It should still pass if within the threshold
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantChannel(A, 1, 0.5f, 0.015f), true);
    // But not with lower threshold
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantChannel(A, 1, 0.5f, 0.005), false);
    // And certainly not with zero threshold
    OIIO_CHECK_EQUAL(ImageBufAlgo::isConstantChannel(A, 1, 0.5f), false);

    // Make sure ROI works
    ROI roi(0, WIDTH, 0, 2, 0, 1, 0, CHANNELS);  // should match for this ROI
    OIIO_CHECK_ASSERT(
        ImageBufAlgo::isConstantChannel(A, 1, 0.5f, 0.0f, roi = roi));
}



// Tests ImageBufAlgo::isMonochrome
void
test_isMonochrome()
{
    std::cout << "test isMonochrome\n";
    const int WIDTH = 10, HEIGHT = 10, CHANNELS = 3;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    ImageBuf A(spec);
    ImageBufAlgo::fill(A, { 0.25f, 0.25f, 0.25f });

    OIIO_CHECK_EQUAL(ImageBufAlgo::isMonochrome(A), true);

    // Now introduce a tiny difference
    const float another[CHANNELS] = { 0.25f, 0.25f, 0.26f };
    A.setpixel(2, 2, 0, make_span(another));
    // It should still pass if within the threshold
    OIIO_CHECK_EQUAL(ImageBufAlgo::isMonochrome(A, 0.015f), true);
    // But not with lower threshold
    OIIO_CHECK_EQUAL(ImageBufAlgo::isMonochrome(A, 0.005f), false);
    // And certainly not with zero threshold
    OIIO_CHECK_EQUAL(ImageBufAlgo::isMonochrome(A), false);


    // Make sure ROI works
    ROI roi(0, WIDTH, 0, 2, 0, 1, 0, CHANNELS);  // should match for this ROI
    OIIO_CHECK_EQUAL(ImageBufAlgo::isMonochrome(A, 0.0f, roi), true);
}



// Tests ImageBufAlgo::computePixelStats()
void
test_computePixelStats()
{
    std::cout << "test computePixelStats\n";
    ImageBuf img(ImageSpec(2, 2, 3, TypeDesc::FLOAT));
    float black[3] = { 0, 0, 0 }, white[3] = { 1, 1, 1 };
    img.setpixel(0, 0, make_span(black));
    img.setpixel(1, 0, make_span(white));
    img.setpixel(0, 1, make_span(black));
    img.setpixel(1, 1, make_span(white));
    auto stats = ImageBufAlgo::computePixelStats(img);
    for (int c = 0; c < 3; ++c) {
        OIIO_CHECK_EQUAL(stats.min[c], 0.0f);
        OIIO_CHECK_EQUAL(stats.max[c], 1.0f);
        OIIO_CHECK_EQUAL(stats.avg[c], 0.5f);
        OIIO_CHECK_EQUAL(stats.stddev[c], 0.5f);
        OIIO_CHECK_EQUAL(stats.nancount[c], 0);
        OIIO_CHECK_EQUAL(stats.infcount[c], 0);
        OIIO_CHECK_EQUAL(stats.finitecount[c], 4);
    }
}



// Return the correlation matrix of the first 3 channels of an image.
static void
channel_correlation(const ImageBuf& img, float corr[3][3])
{
    double sum[3] = { 0, 0, 0 };
    double sum2[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            sum2[i][j] = 0.0;
    int64_t n = 0;
    for (ImageBuf::ConstIterator<float> p(img); !p.done(); ++p, ++n)
        for (int i = 0; i < 3; ++i) {
            sum[i] += p[i];
            for (int j = 0; j < 3; ++j)
                sum2[i][j] += double(p[i]) * double(p[j]);
        }
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            sum2[i][j] = sum2[i][j] / n - (sum[i] / n) * (sum[j] / n);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            corr[i][j] = float(sum2[i][j] / std::sqrt(sum2[i][i] * sum2[j][j]));
}



// Tests ImageBufAlgo::decorr_stretch()
void
test_decorr_stretch()
{
    std::cout << "test decorr_stretch\n";
    // Three nearly indistinguishable channels: a strong shared signal, plus
    // a tiny bit of independent variation in each one.
    const int n = 64;
    ImageBuf img(ImageSpec(n, n, 3, TypeDesc::FLOAT));
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            float g        = float(x + y) / float(2 * n);
            float pixel[3] = { g + 0.0005f * ((x * 7 + y * 3) % 11),
                               0.9f * g + 0.1f + 0.0005f * ((x * 5 + y) % 7),
                               1.1f * g - 0.05f
                                   + 0.0005f * ((x + y * 13) % 5) };
            img.setpixel(x, y, make_span(pixel));
        }
    float corr[3][3];
    channel_correlation(img, corr);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            OIIO_CHECK_ASSERT(corr[i][j] > 0.999f);  // very correlated indeed

    ImageBuf result = ImageBufAlgo::decorr_stretch(img);
    OIIO_CHECK_ASSERT(!result.has_error());

    // The stretch should leave the mean and the standard deviation of each
    // channel as they were...
    auto before = ImageBufAlgo::computePixelStats(img);
    auto after  = ImageBufAlgo::computePixelStats(result);
    for (int c = 0; c < 3; ++c) {
        OIIO_CHECK_EQUAL_THRESH(after.avg[c], before.avg[c], 1.0e-4f);
        OIIO_CHECK_EQUAL_THRESH(after.stddev[c], before.stddev[c],
                                1.0e-3f * before.stddev[c]);
    }
    // ... but the channels should no longer be correlated with each other.
    channel_correlation(result, corr);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            OIIO_CHECK_EQUAL_THRESH(corr[i][j], i == j ? 1.0f : 0.0f, 1.0e-3f);

    // The scale option multiplies the standard deviation of every channel,
    // and sigma and mean override them outright. Note that a lone option is
    // spelled `{ ParamValue(name, value) }` rather than `{ { name, value } }`:
    // the latter is also a candidate for constructing the `src` ImageBuf of
    // the (dst, src, options) overload, which some compilers take.
    result = ImageBufAlgo::decorr_stretch(img, { ParamValue("scale", 2.0f) });
    after  = ImageBufAlgo::computePixelStats(result);
    for (int c = 0; c < 3; ++c) {
        OIIO_CHECK_EQUAL_THRESH(after.avg[c], before.avg[c], 1.0e-4f);
        OIIO_CHECK_EQUAL_THRESH(after.stddev[c], 2.0f * before.stddev[c],
                                1.0e-3f * before.stddev[c]);
    }
    result = ImageBufAlgo::decorr_stretch(img, { { "sigma", 0.25f },
                                                 { "mean", 0.5f } });
    after  = ImageBufAlgo::computePixelStats(result);
    for (int c = 0; c < 3; ++c) {
        OIIO_CHECK_EQUAL_THRESH(after.avg[c], 0.5f, 1.0e-5f);
        OIIO_CHECK_EQUAL_THRESH(after.stddev[c], 0.25f, 1.0e-4f);
    }

    // The percentile contrast stretch should fill the [0,1] range and clip
    // about the requested fraction of the pixels at each end. It also makes
    // the result independent of scale, sigma, and mean.
    const float pct = 2.0f;
    result = ImageBufAlgo::decorr_stretch(img,
                                          { ParamValue("percentile", pct) });
    OIIO_CHECK_ASSERT(!result.has_error());
    after               = ImageBufAlgo::computePixelStats(result);
    imagesize_t npixels = imagesize_t(n) * n;
    for (int c = 0; c < 3; ++c) {
        OIIO_CHECK_EQUAL(after.min[c], 0.0f);
        OIIO_CHECK_EQUAL(after.max[c], 1.0f);
        // Within a bin's worth of the requested fraction at each end.
        auto hist = ImageBufAlgo::histogram(result, c, 100, 0.0f, 1.0f);
        OIIO_CHECK_ASSERT(hist[0] >= imagesize_t(0.01 * pct * npixels));
        OIIO_CHECK_ASSERT(hist[0] <= imagesize_t(0.02 * pct * npixels));
        OIIO_CHECK_ASSERT(hist[99] >= imagesize_t(0.01 * pct * npixels));
        OIIO_CHECK_ASSERT(hist[99] <= imagesize_t(0.02 * pct * npixels));
    }
    ImageBuf other = ImageBufAlgo::decorr_stretch(img, { { "percentile", pct },
                                                         { "scale", 3.0f },
                                                         { "mean", 0.25f } });
    auto cmp       = ImageBufAlgo::compare(result, other, 1.0e-4f, 1.0e-4f);
    OIIO_CHECK_EQUAL(cmp.nfail, 0);

    // Out of range percentile is an error.
    result = ImageBufAlgo::decorr_stretch(img,
                                          { ParamValue("percentile", 50.0f) });
    OIIO_CHECK_ASSERT(result.has_error());
    result.geterror();

    // Correlation mode decorrelates just as thoroughly and preserves the
    // same per-channel statistics, but mixes the channels differently,
    // because it does not let the highest variance channel dominate.
    result = ImageBufAlgo::decorr_stretch(img, { ParamValue("mode",
                                                            "correlation") });
    OIIO_CHECK_ASSERT(!result.has_error());
    after = ImageBufAlgo::computePixelStats(result);
    for (int c = 0; c < 3; ++c) {
        OIIO_CHECK_EQUAL_THRESH(after.avg[c], before.avg[c], 1.0e-4f);
        OIIO_CHECK_EQUAL_THRESH(after.stddev[c], before.stddev[c],
                                1.0e-3f * before.stddev[c]);
    }
    channel_correlation(result, corr);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            OIIO_CHECK_EQUAL_THRESH(corr[i][j], i == j ? 1.0f : 0.0f, 1.0e-3f);
    other = ImageBufAlgo::decorr_stretch(img,
                                         { ParamValue("mode", "covariance") });
    cmp   = ImageBufAlgo::compare(result, other, 1.0e-4f, 1.0e-4f);
    OIIO_CHECK_ASSERT(cmp.nfail > 0);  // the two modes really do differ

    // An unknown mode is an error.
    result = ImageBufAlgo::decorr_stretch(img, { ParamValue("mode", "bogus") });
    OIIO_CHECK_ASSERT(result.has_error());
    result.geterror();

    // An image with no variation at all has no principal axes to stretch,
    // and should come back unchanged rather than as NaNs.
    ImageBuf flat(ImageSpec(4, 4, 3, TypeDesc::FLOAT));
    float gray[3] = { 0.2f, 0.3f, 0.4f };
    ImageBufAlgo::fill(flat, gray);
    result = ImageBufAlgo::decorr_stretch(flat);
    OIIO_CHECK_ASSERT(!result.has_error());
    after = ImageBufAlgo::computePixelStats(result);
    for (int c = 0; c < 3; ++c) {
        OIIO_CHECK_EQUAL_THRESH(after.avg[c], gray[c], 1.0e-6f);
        OIIO_CHECK_EQUAL(after.nancount[c], 0);
    }

    // Alpha is not part of the correlated set, and must pass through.
    ImageBuf rgba(ImageSpec(n, n, 4, TypeDesc::FLOAT));
    ImageBufAlgo::channel_append(
        rgba, img, ImageBufAlgo::fill({ 0.75f }, ROI(0, n, 0, n, 0, 1, 0, 1)));
    result = ImageBufAlgo::decorr_stretch(rgba);
    OIIO_CHECK_ASSERT(!result.has_error());
    after = ImageBufAlgo::computePixelStats(result);
    OIIO_CHECK_EQUAL_THRESH(after.avg[3], 0.75f, 1.0e-6f);
    OIIO_CHECK_EQUAL_THRESH(after.stddev[3], 0.0f, 1.0e-6f);

    // Asking to stretch the alpha channel is an error.
    result = ImageBufAlgo::decorr_stretch(rgba, { ParamValue("nchannels", 4) });
    OIIO_CHECK_ASSERT(result.has_error());
    std::cout << "  (expected error: " << result.geterror() << ")\n";
}



// Tests histogram computation.
void
histogram_computation_test()
{
    const int INPUT_WIDTH   = 64;
    const int INPUT_HEIGHT  = 64;
    const int INPUT_CHANNEL = 0;

    const int HISTOGRAM_BINS = 256;

    const int SPIKE1 = 51;   // 0.2f in range 0->1 maps to 51 in range 0->255
    const int SPIKE2 = 128;  // 0.5f in range 0->1 maps to 128 in range 0->255
    const int SPIKE3 = 204;  // 0.8f in range 0->1 maps to 204 in range 0->255

    const int SPIKE1_COUNT = INPUT_WIDTH * 8;
    const int SPIKE2_COUNT = INPUT_WIDTH * 16;
    const int SPIKE3_COUNT = INPUT_WIDTH * 40;

    // Create input image with three regions with different pixel values.
    ImageSpec spec(INPUT_WIDTH, INPUT_HEIGHT, 1, TypeDesc::FLOAT);
    ImageBuf A(spec);

    float value[] = { 0.2f };
    ImageBufAlgo::fill(A, cspan<float>(value), ROI(0, INPUT_WIDTH, 0, 8));

    value[0] = 0.5f;
    ImageBufAlgo::fill(A, cspan<float>(value), ROI(0, INPUT_WIDTH, 8, 24));

    value[0] = 0.8f;
    ImageBufAlgo::fill(A, cspan<float>(value), ROI(0, INPUT_WIDTH, 24, 64));

    // Compute A's histogram.
    std::vector<imagesize_t> hist = ImageBufAlgo::histogram(A, INPUT_CHANNEL,
                                                            HISTOGRAM_BINS);

    // Does the histogram size equal the number of bins?
    OIIO_CHECK_EQUAL(hist.size(), (imagesize_t)HISTOGRAM_BINS);

    // Are the histogram values as expected?
    OIIO_CHECK_EQUAL(hist[SPIKE1], (imagesize_t)SPIKE1_COUNT);
    OIIO_CHECK_EQUAL(hist[SPIKE2], (imagesize_t)SPIKE2_COUNT);
    OIIO_CHECK_EQUAL(hist[SPIKE3], (imagesize_t)SPIKE3_COUNT);
    for (int i = 0; i < HISTOGRAM_BINS; i++)
        if (i != SPIKE1 && i != SPIKE2 && i != SPIKE3)
            OIIO_CHECK_EQUAL(hist[i], 0);
}



// Test ability to do a maketx directly from an ImageBuf
void
test_maketx_from_imagebuf()
{
    std::cout << "test make_texture from ImageBuf\n";
    // Make a checkerboard
    const int WIDTH = 16, HEIGHT = 16, CHANNELS = 3;
    ImageSpec spec(WIDTH, HEIGHT, CHANNELS, TypeDesc::FLOAT);
    ImageBuf A(spec);
    float pink[] = { 0.5f, 0.3f, 0.3f }, green[] = { 0.1f, 0.5f, 0.1f };
    ImageBufAlgo::checker(A, 4, 4, 4, cspan<float>(pink), cspan<float>(green));

    // Write it
    const char* pgname = "oiio-pgcheck.tx";
    remove(pgname);  // Remove it first
    ImageSpec configspec;
    ImageBufAlgo::make_texture(ImageBufAlgo::MakeTxTexture, A, pgname,
                               configspec);

    // Read it back and compare it
    ImageBuf B(pgname);
    B.read();
    auto comparison = ImageBufAlgo::compare(A, B, 0, 0);
    OIIO_CHECK_EQUAL(comparison.nwarn, 0);
    OIIO_CHECK_EQUAL(comparison.nfail, 0);
    remove(pgname);  // clean up
}



// Test various IBAprep features
void
test_IBAprep()
{
    std::cout << "test IBAprep\n";
    using namespace ImageBufAlgo;
    ImageBuf rgb(ImageSpec(256, 256, 3));   // Basic RGB uint8 image
    ImageBuf rgba(ImageSpec(256, 256, 4));  // Basic RGBA uint8 image

#define CHECK(...)                               \
    {                                            \
        ImageBuf dst;                            \
        ROI roi;                                 \
        OIIO_CHECK_ASSERT(IBAprep(__VA_ARGS__)); \
    }
#define CHECK0(...)                               \
    {                                             \
        ImageBuf dst;                             \
        ROI roi;                                  \
        OIIO_CHECK_ASSERT(!IBAprep(__VA_ARGS__)); \
    }

    // Test REQUIRE_ALPHA
    CHECK(roi, &dst, &rgba, IBAprep_REQUIRE_ALPHA);
    CHECK0(roi, &dst, &rgb, IBAprep_REQUIRE_ALPHA);

    // Test REQUIRE_Z
    ImageSpec rgbaz_spec(256, 256, 5);
    rgbaz_spec.channelnames[4] = std::string("Z");
    rgbaz_spec.z_channel       = 4;
    ImageBuf rgbaz(rgbaz_spec);
    CHECK(roi, &dst, &rgbaz, IBAprep_REQUIRE_Z);
    CHECK0(roi, &dst, &rgb, IBAprep_REQUIRE_Z);

    // Test REQUIRE_SAME_NCHANNELS
    CHECK(roi, &dst, &rgb, &rgb, NULL, NULL, IBAprep_REQUIRE_SAME_NCHANNELS);
    CHECK0(roi, &dst, &rgb, &rgba, NULL, NULL, IBAprep_REQUIRE_SAME_NCHANNELS);

    // Test NO_SUPPOERT_VOLUME
    ImageSpec volspec(256, 256, 3);
    volspec.depth = 256;
    ImageBuf vol(volspec);
    CHECK(roi, &dst, &rgb, IBAprep_NO_SUPPORT_VOLUME);
    CHECK0(roi, &dst, &vol, IBAprep_NO_SUPPORT_VOLUME);

    // Test SUPPORT_DEEP
    ImageSpec deepspec(256, 256, 3);
    deepspec.deep = true;
    ImageBuf deep(deepspec);
    CHECK(roi, &dst, &deep, IBAprep_SUPPORT_DEEP);
    CHECK0(roi, &dst, &deep);  // deep should be rejected

    // Test DEEP_MIXED
    CHECK(roi, &dst, &deep, &deep, NULL,
          IBAprep_SUPPORT_DEEP | IBAprep_DEEP_MIXED);
    CHECK(roi, &dst, &deep, &rgb, NULL,
          IBAprep_SUPPORT_DEEP | IBAprep_DEEP_MIXED);
    CHECK(roi, &dst, &deep, &deep, NULL, IBAprep_SUPPORT_DEEP);
    CHECK0(roi, &dst, &deep, &rgb, NULL, IBAprep_SUPPORT_DEEP);

    // Test DST_FLOAT_PIXELS
    {
        ROI roi1, roi2;
        ImageBuf dst1, dst2;
        OIIO_CHECK_ASSERT(IBAprep(roi1, &dst1, &rgb));
        OIIO_CHECK_EQUAL(dst1.spec().format, TypeDesc::UINT8);
        OIIO_CHECK_ASSERT(IBAprep(roi2, &dst2, &rgb, IBAprep_DST_FLOAT_PIXELS));
        OIIO_CHECK_EQUAL(dst2.spec().format, TypeDesc::FLOAT);
    }

    // Test MINIMIZE_NCHANNELS
    {
        ROI roi1, roi2;
        ImageBuf dst1, dst2;
        OIIO_CHECK_ASSERT(IBAprep(roi1, &dst1, &rgb, &rgba));
        OIIO_CHECK_EQUAL(dst1.nchannels(), 4);
        OIIO_CHECK_ASSERT(IBAprep(roi2, &dst2, &rgb, &rgba, NULL, NULL,
                                  IBAprep_MINIMIZE_NCHANNELS));
        OIIO_CHECK_EQUAL(dst2.nchannels(), 3);
    }
#undef CHECK
}



// Test extra validation checks done by `st_warp`
void
test_validate_st_warp_checks()
{
    // using namespace ImageBufAlgo;
    std::cout << "test st_warp validation checks" << std::endl;

    const int size = 16;
    ImageSpec srcSpec(size, size, 3, TypeDesc::FLOAT);
    ImageBuf SRC(srcSpec);
    ImageBuf ST;
    ImageBuf DST;

    ImageBufAlgo::zero(SRC);

    // Fail: Uninitialized ST buffer
    OIIO_CHECK_ASSERT(!ImageBufAlgo::st_warp(DST, SRC, ST));

    ROI disjointROI(size, size, size * 2, size * 2, 0, 1, 0, 2);
    ImageSpec stSpec(disjointROI, TypeDesc::HALF);
    ST.reset(stSpec);
    // Fail: Non-intersecting ST and output ROIs
    OIIO_CHECK_ASSERT(!ImageBufAlgo::st_warp(DST, SRC, ST));

    stSpec = ImageSpec(size, size, 2, TypeDesc::HALF);
    ST.reset(stSpec);

    DST.reset();
    // Fail: Out-of-range chan_s
    OIIO_CHECK_ASSERT(!ImageBufAlgo::st_warp(DST, SRC, ST, nullptr, 2));
    // Fail: Out-of-range chan_t
    OIIO_CHECK_ASSERT(!ImageBufAlgo::st_warp(DST, SRC, ST, nullptr, 0, 2));
    // Success
    OIIO_CHECK_ASSERT(ImageBufAlgo::st_warp(DST, SRC, ST, nullptr));
}



// warp where dst has fewer channels than src
static void
test_warp_fewer_dst_channels()
{
    OIIO::print("Testing warp with fewer dst channels than src\n");

    const int nc = 60;
    ImageBuf src(ImageSpec(16, 16, nc, TypeFloat));
    std::vector<float> color(nc);
    for (int c = 0; c < nc; ++c)
        color[c] = float(c + 1);
    ImageBufAlgo::fill(src, color);
    const float M[3][3] = { { 1, 0, 0 }, { 0, 1, 0 }, { 0, 0, 1 } };
    for (int edgeclamp = 0; edgeclamp <= 1; ++edgeclamp) {
        // dst is larger than src, to also cover samples outside src
        ImageBuf dst(ImageSpec(24, 24, 2, TypeFloat));
        ParamValue options[] = { { "edgeclamp", edgeclamp } };
        OIIO_CHECK_ASSERT(ImageBufAlgo::warp(dst, src, M, options));
        OIIO_CHECK_EQUAL_THRESH(dst.getchannel(8, 8, 0, 0), 1.0f, 1e-4f);
        OIIO_CHECK_EQUAL_THRESH(dst.getchannel(8, 8, 0, 1), 2.0f, 1e-4f);
    }
}


void
benchmark_parallel_image(int res, int iters)
{
    using namespace ImageBufAlgo;
    OIIO::print("\nTime old parallel_image for {}x{}\n", res, res);

    OIIO::print("  threads time    rate   (best of {})\n", ntrials);
    OIIO::print("  ------- ------- -------\n");
    ImageSpec spec(res, res, 3, TypeDesc::FLOAT);
    ImageBuf X(spec), Y(spec);
    ImageBufAlgo::zero(Y);
    ImageBufAlgo::fill(X, { 1.0f, 1.0f, 1.0f });
    float a = 0.5f;

    // Lambda that does some exercise (a basic SAXPY)
    auto exercise = [&](ROI roi) {
        ImageBuf::Iterator<float> y(Y, roi);
        ImageBuf::ConstIterator<float> x(X, roi);
        for (; !y.done(); ++y, ++x)
            for (int c = roi.chbegin; c < roi.chend; ++c)
                y[c] = a * x[c] + y[c];
    };

    for (int i = 0; threadcounts[i] <= numthreads; ++i) {
        int nt = wedge ? threadcounts[i] : numthreads;
        ImageBufAlgo::zero(Y);
        auto func = [&]() {
            ImageBufAlgo::parallel_image(Y.roi(), nt, exercise);
        };
        double range;
        double t = time_trial(func, ntrials, iters, &range) / iters;
        OIIO::print("  {:4}   {:7.3f} ms  {:5.1f} Mpels/s\n", nt, t * 1000,
                    double(res * res) / t / 1.0e6);
        if (!wedge)
            break;  // don't loop if we're not wedging
    }

    OIIO::print("\nTime new parallel_image for {}x{}\n", res, res);

    OIIO::print("  threads time    rate   (best of {})\n", ntrials);
    OIIO::print("  ------- ------- -------\n");
    for (int i = 0; threadcounts[i] <= numthreads; ++i) {
        int nt = wedge ? threadcounts[i] : numthreads;
        // default_thread_pool()->resize (nt);
        zero(Y);
        auto func = [&]() { parallel_image(Y.roi(), nt, exercise); };
        double range;
        double t = time_trial(func, ntrials, iters, &range) / iters;
        OIIO::print("  {:4}   {:6.2f} ms  {:5.1f} Mpels/s\n", nt, t * 1000,
                    double(res * res) / t / 1.0e6);
        if (!wedge)
            break;  // don't loop if we're not wedging
    }
}



void
test_opencv()
{
#if USE_OPENCV
    std::cout << "Testing OpenCV round trip\n";
    // Make a gradient RGB image, convert to OpenCV cv::Mat, then convert
    // that back to ImageBuf, make sure the round trip has the same pixels
    // as the original image.
    ImageBuf src = ImageBufAlgo::fill({ 1.0f, 0.0f, 0.0f },
                                      { 0.0f, 1.0f, 0.0f },
                                      { 0.0f, 0.0f, 1.0f },
                                      { 1.0f, 1.0f, 1.0f },
                                      ROI(0, 64, 0, 64, 0, 1, 0, 3));
    cv::Mat mat;
    ImageBufAlgo::to_OpenCV(mat, src);
    OIIO_CHECK_ASSERT(!mat.empty());
    ImageBuf dst = ImageBufAlgo::from_OpenCV(mat);
    OIIO_CHECK_ASSERT(!dst.has_error());
    auto comp = ImageBufAlgo::compare(src, dst, 0.0f, 0.0f);
    OIIO_CHECK_EQUAL(comp.error, false);
    OIIO_CHECK_EQUAL(comp.maxerror, 0.0f);

    // Regression test: reading from ImageBuf-backed image to OpenCV
    std::string filename = "testsuite/common/tahoe-tiny.tif";
    if (!Filesystem::exists(filename))
        filename = "../../testsuite/common/tahoe-tiny.tif";
    auto loaded_image = OIIO::ImageBuf(filename, 0, 0, ImageCache::create());
    OIIO_CHECK_ASSERT(loaded_image.initialized());
    if (!loaded_image.initialized()) {
        std::cout << loaded_image.geterror() << 'n';
        return;
    }
    auto cv_image = cv::Mat {};
    try {
        bool ok = OIIO::ImageBufAlgo::to_OpenCV(cv_image, loaded_image, {}, 1);
        OIIO_CHECK_ASSERT(ok);
        if (!ok) {
            std::cout << "Error when converting: " << OIIO::geterror() << '\n';
            return;
        }
    } catch (const std::exception& e) {
        OIIO_CHECK_ASSERT(0);
        std::cout << "Error when converting: " << e.what() << '\n';
        return;
    }
#endif
}



void
test_color_management()
{
    ColorConfig config;
    auto processor = config.createColorProcessor("lin_rec709_scene",
                                                 "srgb_rec709_scene");
    // These color spaces might not be found if the site running this test
    // has a weirdo OCIO config that doesn't contain those names. If we fail,
    // try again using the built-in config (OCIO 2.2+) and hope for the best.
    if (!processor)
        processor = ColorConfig("ocio://default")
                        .createColorProcessor("lin_rec709_scene",
                                              "srgb_rec709_scene");
    OIIO_CHECK_ASSERT(processor);

    // Test the IBA::colorconvert version that works on a color at a time
    {
        float rgb[3] = { 0.5f, 0.5f, 0.5f };
        bool r       = ImageBufAlgo::colorconvert(rgb, processor.get(), false);
        OIIO_CHECK_ASSERT(r);
        if (!r)
            OIIO::print("colorconvert error: {}\n", OIIO::geterror());
        OIIO_CHECK_EQUAL_THRESH(rgb[1], 0.735356983052449f, 1.0e-5);
    }
    {
        float rgba[4] = { 0.5f, 0.5f, 0.5f, 1.0f };
        bool r        = ImageBufAlgo::colorconvert(rgba, processor.get(), true);
        OIIO_CHECK_ASSERT(r);
        if (!r)
            OIIO::print("colorconvert error: {}\n", OIIO::geterror());
        OIIO_CHECK_EQUAL_THRESH(rgba[1], 0.735356983052449f, 1.0e-5);
    }
}



static void
test_yee()
{
    OIIO::print("Testing Yee comparison\n");
    ImageSpec spec(1, 1, 3, TypeDesc::FLOAT);
    ImageBuf img1(spec);
    ImageBufAlgo::fill(img1, { 0.1f, 0.1f, 0.1f });
    ImageBuf img2(spec);
    ImageBufAlgo::fill(img2, { 0.1f, 0.6f, 0.1f });
    ImageBufAlgo::CompareResults cr;
    int n = ImageBufAlgo::compare_Yee(img1, img2, cr);
    OIIO_CHECK_EQUAL(n, 1);
    OIIO_CHECK_EQUAL(cr.maxx, 0);
    OIIO_CHECK_EQUAL(cr.maxy, 0);
}



void
test_FLIP()
{
    OIIO::print("Testing FLIP_diff comparison\n");

    // FLIP_diff(A, A) should produce an all-zero error map.
    ImageSpec spec(32, 32, 3, TypeDesc::FLOAT);
    ImageBuf img(spec);
    ImageBufAlgo::fill(img, { 0.3f, 0.5f, 0.7f });
    ImageBuf result = ImageBufAlgo::FLIP_diff(img, img);
    OIIO_CHECK_ASSERT(!result.has_error());
    OIIO_CHECK_EQUAL(result.nchannels(), 1);
    OIIO_CHECK_EQUAL_THRESH(result.spec().get_float_attribute("FLIP:maxerror"),
                            0.0f, 1.0e-5f);

    // FLIP_diff(black, white) should produce a nonzero error map in [0,1].
    ImageBuf black(spec), white(spec);
    ImageBufAlgo::fill(black, { 0.0f, 0.0f, 0.0f });
    ImageBufAlgo::fill(white, { 1.0f, 1.0f, 1.0f });
    ImageBuf bw = ImageBufAlgo::FLIP_diff(black, white);
    OIIO_CHECK_ASSERT(!bw.has_error());
    OIIO_CHECK_EQUAL(bw.nchannels(), 1);
    // Max error should be positive and in range [0,1].
    float maxerror  = bw.spec().get_float_attribute("FLIP:maxerror");
    float meanerror = bw.spec().get_float_attribute("FLIP:meanerror");
    OIIO_CHECK_EQUAL(maxerror, ImageBufAlgo::computePixelStats(bw).max[0]);
    OIIO_CHECK_ASSERT(maxerror > 0.0);
    OIIO_CHECK_ASSERT(meanerror > 0.0);
    OIIO_CHECK_ASSERT(maxerror <= 1.0);

    // Test FLIP_ppd helper.
    float ppd = ImageBufAlgo::FLIP_ppd(0.7f, 3840.0f, 0.7f);
    OIIO_CHECK_ASSERT(ppd > 60.0f && ppd < 80.0f);

    // Benchmarking
    Benchmarker bench;
    bench.trials(ntrials);
    bench.iterations(iterations);
#if defined(NDEBUG) || !defined(OIIO_CI)
    const int xres = 4096, yres = 2160;
#else
    // Only for debug builds that are part of OIIO's CI - reduce resolution to
    // make it run faster
    const int xres = 4096 / 2, yres = 2160 / 2;
#endif
    ImageSpec bigspec(xres, yres, 3, TypeFloat);
    ImageBuf ramp  = ImageBufAlgo::fill({ 0.0f, 0.0f, 0.0f },
                                        { 1.0f, 0.0f, 0.0f },
                                        { 0.0f, 1.0f, 0.0f },
                                        { 0.0f, 0.0f, 1.0f }, bigspec.roi());
    ImageBuf noisy = ramp;
    ImageBufAlgo::noise(noisy, "gaussian", 0.0, 0.001f);
    ImageBuf flipresult(ImageSpec(xres, yres, 1, TypeFloat));
    bench(Strutil::format("FLIP_diff() LDR {}", xres), [&]() {
        auto buf OIIO_MAYBE_UNUSED = ImageBufAlgo::FLIP_diff(flipresult, noisy,
                                                             ramp,
                                                             { { "hdr", 0 } });
    });
    bench(Strutil::format("FLIP_diff() HDR {}", xres), [&]() {
        auto buf OIIO_MAYBE_UNUSED = ImageBufAlgo::FLIP_diff(flipresult, noisy,
                                                             ramp,
                                                             { { "hdr", 1 } });
    });
}



// Raw function to reverse channels
bool
chan_reverse(span<float> d, cspan<float> s)
{
    for (size_t c = 0, nc = size_t(d.size()); c < nc; ++c)
        d[c] = s[nc - 1 - c];
    return true;
}

// Functor to reverse channels
class ChannelReverser {
public:
    ChannelReverser() {}
    bool operator()(span<float> d, cspan<float> s)
    {
        for (size_t c = 0, nc = size_t(d.size()); c < nc; ++c)
            d[c] = s[nc - 1 - c];
        return true;
    }
};



template<typename T>
static void
test_simple_perpixel()
{
    TypeDesc td = TypeDescFromC<T>::value();
    OIIO::print("test_simple_perpixel {}\n", td);
    {
        OIIO::print("  unary op\n");
        ImageBuf src = filled_image({ 0.25f, 0.5f, 0.75f, 1.0f }, 4, 4, td);
        ImageBuf result;
        // Test with raw function pointer
        result = ImageBufAlgo::perpixel_op(src, chan_reverse);
        OIIO_CHECK_EQUAL(result.spec().format, td);
        for (ImageBuf::ConstIterator<T> r(result); !r.done(); ++r) {
            OIIO_CHECK_EQUAL(r[0], 1.0f);
            OIIO_CHECK_EQUAL(r[1], 0.75f);
            OIIO_CHECK_EQUAL(r[2], 0.5f);
            OIIO_CHECK_EQUAL(r[3], 0.25f);
        }
        // Test with functor
        result = ImageBufAlgo::perpixel_op(src, ChannelReverser());
        OIIO_CHECK_EQUAL(result.spec().format, td);
        for (ImageBuf::ConstIterator<T> r(result); !r.done(); ++r) {
            OIIO_CHECK_EQUAL(r[0], 1.0f);
            OIIO_CHECK_EQUAL(r[1], 0.75f);
            OIIO_CHECK_EQUAL(r[2], 0.5f);
            OIIO_CHECK_EQUAL(r[3], 0.25f);
        }
        // Test with lambda, including variable capture
        float bias = 0.0;  // Force capture of this variable
        result     = ImageBufAlgo::perpixel_op(src, [&](span<float> d,
                                                        cspan<float> s) {
            for (size_t c = 0, nc = size_t(d.size()); c < nc; ++c)
                d[c] = s[nc - 1 - c] + bias;
            return true;
        });
        OIIO_CHECK_EQUAL(result.spec().format, td);
        for (ImageBuf::ConstIterator<T> r(result); !r.done(); ++r) {
            OIIO_CHECK_EQUAL(r[0], 1.0f);
            OIIO_CHECK_EQUAL(r[1], 0.75f);
            OIIO_CHECK_EQUAL(r[2], 0.5f);
            OIIO_CHECK_EQUAL(r[3], 0.25f);
        }
    }
    {
        OIIO::print("  binary op\n");
        ImageBuf srcA   = filled_image({ 0.25f, 0.5f, 0.75f, 1.0f }, 4, 4, td);
        ImageBuf srcB   = filled_image({ 1.0f, 2.0f, 3.0f, 4.0f }, 4, 4, td);
        ImageBuf result = ImageBufAlgo::perpixel_op(
            srcA, srcB, [&](span<float> d, cspan<float> a, cspan<float> b) {
                for (size_t c = 0, nc = size_t(d.size()); c < nc; ++c)
                    d[c] = a[c] + b[c];
                return true;
            });
        OIIO_CHECK_EQUAL(result.spec().format, td);
        for (ImageBuf::ConstIterator<T> r(result); !r.done(); ++r) {
            OIIO_CHECK_EQUAL(r[0], 1.25f);
            OIIO_CHECK_EQUAL(r[1], 2.5f);
            OIIO_CHECK_EQUAL(r[2], 3.75f);
            OIIO_CHECK_EQUAL(r[3], 5.0f);
        }
    }

    if (td == TypeFloat) {
        // Timing test: how much more expensive is the perpixel_op than the
        // fully optimized per-type version?
        Benchmarker bench;
        bench.trials(ntrials);
        bench.iterations(iterations);
        bench.units(Benchmarker::Unit::ms);
#if defined(NDEBUG) || !defined(OIIO_CI)
        const int rez = 2048;
#else
        // Only for debug builds that are part of OIIO's CI - reduce resolution to
        // make it run faster
        const int rez = 1024;
#endif
        ImageBuf af(ImageSpec(rez, rez, 4, TypeFloat));
        ImageBuf bf(ImageSpec(rez, rez, 4, TypeFloat));
        ImageBuf au8(ImageSpec(rez, rez, 4, TypeUInt8));
        ImageBuf bu8(ImageSpec(rez, rez, 4, TypeUInt8));
        bench("  IBA::add() float",
              [&]() { ImageBuf r = ImageBufAlgo::add(af, bf); });
        bench("  IBA::add() u8",
              [&]() { ImageBuf r = ImageBufAlgo::add(au8, bu8); });
        bench("  IBA::perpixel_op<float> add", [&]() {
            ImageBuf r = ImageBufAlgo::perpixel_op(
                af, bf,  //
                [](span<float> r, cspan<float> a, cspan<float> b) {
                    for (size_t c = 0, nc = size_t(r.size()); c < nc; ++c)
                        r[c] = a[c] + b[c];
                    return true;
                });
        });
        bench("  IBA::perpixel_op<u8> add", [&]() {
            ImageBuf r = ImageBufAlgo::perpixel_op(
                au8, bu8,  //
                [](span<float> r, cspan<float> a, cspan<float> b) {
                    for (size_t c = 0, nc = size_t(r.size()); c < nc; ++c)
                        r[c] = a[c] + b[c];
                    return true;
                });
        });
    }
}


template<class T>
std::string do_mosaic(ImageBuf& dst, const ImageBuf& src, int x_offset,
                      int y_offset, const std::string& pattern,
                      const float (&white_balance)[4], int nthreads);

template<>
std::string
do_mosaic<float>(ImageBuf& dst, const ImageBuf& src, int x_offset, int y_offset,
                 const std::string& pattern, const float (&white_balance)[4],
                 int nthreads)
{
    return ImageBufAlgo::mosaic_float(dst, src, x_offset, y_offset, pattern,
                                      white_balance, nthreads);
}

template<>
std::string
do_mosaic<half>(ImageBuf& dst, const ImageBuf& src, int x_offset, int y_offset,
                const std::string& pattern, const float (&white_balance)[4],
                int nthreads)
{
    return ImageBufAlgo::mosaic_half(dst, src, x_offset, y_offset, pattern,
                                     white_balance, nthreads);
}

template<>
std::string
do_mosaic<uint16_t>(ImageBuf& dst, const ImageBuf& src, int x_offset,
                    int y_offset, const std::string& pattern,
                    const float (&white_balance)[4], int nthreads)
{
    return ImageBufAlgo::mosaic_uint16(dst, src, x_offset, y_offset, pattern,
                                       white_balance, nthreads);
}

template<>
std::string
do_mosaic<uint8_t>(ImageBuf& dst, const ImageBuf& src, int x_offset,
                   int y_offset, const std::string& pattern,
                   const float (&white_balance)[4], int nthreads)
{
    return ImageBufAlgo::mosaic_uint8(dst, src, x_offset, y_offset, pattern,
                                      white_balance, nthreads);
}

struct DemosaicTestAlgo {
    const char* name;
    const int inset;
    float thresholds[4];
};

struct DemosaicTestConfig {
    const char* pattern;
    size_t size_x;
    size_t size_y;
    size_t default_algo;
    std::vector<DemosaicTestAlgo> algos;
};

template<typename T, size_t threshold_index, bool write_images>
static void
test_demosaic_algo(const ImageBuf& src_image, const ImageBuf& mosaiced_image,
                   const DemosaicTestAlgo& algo,
                   const ImageBufAlgo::KWArgs& args,
                   const std::string file_name, const std::string test_name)
{
    ImageBuf demosaiced_image = OIIO::ImageBufAlgo::demosaic(mosaiced_image,
                                                             args);

    int inset       = algo.inset;
    float threshold = algo.thresholds[threshold_index];

    ROI roi = src_image.roi();
    roi.xbegin += inset;
    roi.ybegin += inset;
    roi.xend -= inset;
    roi.yend -= inset;

    ImageBufAlgo::CompareResults cr = ImageBufAlgo::compare(src_image,
                                                            demosaiced_image,
                                                            threshold,
                                                            threshold, roi);
    OIIO_CHECK_FALSE(cr.error);

    if (write_images) {
        auto type        = TypeDescFromC<T>().value();
        std::string ext  = type.is_floating_point() ? "exr" : "png";
        std::string path = file_name + "_" + test_name + "." + ext;
        auto imageOutput = ImageOutput::create(ext);
        bool ok          = imageOutput->open(path, demosaiced_image.spec());
        OIIO_ASSERT(ok);
        demosaiced_image.write(imageOutput.get());
    }
}

template<typename T, size_t threshold_index, bool write_images>
static void
test_demosaic(const DemosaicTestConfig& config, const ImageBuf& src_image,
              const float (&wb)[4])
{
    for (size_t y = 0; y < config.size_y; y++) {
        for (size_t x = 0; x < config.size_x; x++) {
            auto type = TypeDescFromC<T>().value();

            ImageSpec src_spec = src_image.spec();
            ImageSpec dst_spec(src_spec.width, src_spec.height, 1, type);
            ImageBuf mosaiced_image(dst_spec);

            std::string layout = do_mosaic<T>(mosaiced_image, src_image, x, y,
                                              config.pattern, wb, 0);

            mosaiced_image.specmod().attribute("raw:FilterPattern", layout);
            mosaiced_image.specmod().attribute("raw:WhiteBalance",
                                               TypeDesc(TypeDesc::FLOAT, 4),
                                               wb);

            std::string pattern(config.pattern);
            std::string ext = type.is_floating_point() ? "exr" : "png";

            std::string file_name = pattern + "_" + std::string(type.c_str())
                                    + "_" + std::to_string(y) + "_"
                                    + std::to_string(x);

            if (write_images) {
                std::string path = file_name + "_src." + ext;

                auto imageOutput = ImageOutput::create(ext);
                bool ok = imageOutput->open(path, mosaiced_image.spec());
                OIIO_ASSERT(ok);
                mosaiced_image.write(imageOutput.get());
            }

            for (const auto& algo : config.algos) {
                std::string name = algo.name;
                ParamValueList list;
                list.push_back(ParamValue("pattern", pattern));
                list.push_back(ParamValue("algorithm", name));
                list.push_back(ParamValue("layout", layout));
                list.push_back(ParamValue("white_balance_mode", "manual"));
                list.push_back(
                    ParamValue("white_balance", TypeDesc::FLOAT, 4, wb));
                test_demosaic_algo<T, threshold_index, write_images>(
                    src_image, mosaiced_image, algo, list, file_name, name);
            }

            // test auto options
            {
                std::string name = "auto";
                const auto& algo = config.algos[config.default_algo];
                ParamValueList list;
                list.push_back(ParamValue("pattern", "auto"));
                list.push_back(ParamValue("algorithm", "auto"));
                list.push_back(ParamValue("layout", "auto"));
                list.push_back(ParamValue("white_balance_mode", "auto"));
                test_demosaic_algo<T, threshold_index, write_images>(
                    src_image, mosaiced_image, algo, list, file_name, name);
            }
        }
    }
}


static void
test_demosaic()
{
    OIIO::print("Testing Demosaicing\n");

    ImageSpec src_spec(256, 256, 3, TypeDesc::FLOAT);
    ImageBuf src_image(src_spec);
    ImageBufAlgo::fill(src_image, { 0.0f, 0.0f, 0.9f }, { 0.0f, 0.9f, 0.0f },
                       { 0.9f, 0.0f, 0.9f }, { 0.9f, 0.9f, 0.0f });

    float wb[4] = { 2.0, 1.1, 1.5, 0.9 };

    const DemosaicTestConfig bayerConfig
        = { "bayer",       // pattern
            2,             // size_x
            2,             // size_y
            1,             // default_algo
            { { "linear",  // name
                1,         // inset
                {
                    1.8e-07,  // float threshold
                    0.00049,  // half  threshold
                    3.1e-05,  // int16 threshold
                    0.0079    // int8  threshold
                } },
              { "MHC",  // name
                2,      // inset
                {
                    2.4e-07,  // float threshold
                    0.00049,  // half  threshold
                    4.6e-05,  // int16 threshold
                    0.012     // int8  threshold
                } } } };

    // There are 6x6=36 possible permutations of the XTrans pattern,
    // of which only 18 are unique. It is sufficient to only test all variants
    // of the top 3 vertical offsets, the bottom half consists of the same
    // layouts but in different order.
    const DemosaicTestConfig xtransConfig
        = { "xtrans",      // pattern
            6,             // size_x
            3,             // size_y
            0,             // default_algo
            { { "linear",  // name
                2,         // inset
                {
                    0.00099,  // float threshold
                    0.0015,   // half  threshold
                    0.0011,   // int16 threshold
                    0.0079    // int8  threshold
                } } } };

    constexpr bool write_files = false;
    ImageBuf true_image;

    if (write_files) {
        auto imageOutput = OIIO::ImageOutput::create("exr");
        bool ok          = imageOutput->open("source.exr", src_image.spec());
        OIIO_ASSERT(ok);
        src_image.write(imageOutput.get());
    }

    true_image.copy(src_image, TypeDesc::FLOAT);
    test_demosaic<float, 0, write_files>(bayerConfig, true_image, wb);
    test_demosaic<float, 0, write_files>(xtransConfig, true_image, wb);

    true_image.copy(src_image, TypeDesc::HALF);
    test_demosaic<half, 1, write_files>(bayerConfig, true_image, wb);
    test_demosaic<half, 1, write_files>(xtransConfig, true_image, wb);

    true_image.copy(src_image, TypeDesc::UINT16);
    test_demosaic<uint16_t, 2, write_files>(bayerConfig, true_image, wb);
    test_demosaic<uint16_t, 2, write_files>(xtransConfig, true_image, wb);

    true_image.copy(src_image, TypeDesc::UINT8);
    test_demosaic<uint8_t, 3, write_files>(bayerConfig, true_image, wb);
    test_demosaic<uint8_t, 3, write_files>(xtransConfig, true_image, wb);
}



// roi.chbegin selects the src channel; the result always goes to dst channels
// 0-2, which must exist.
static void
test_demosaic_channels()
{
    OIIO::print("Testing demosaic channels\n");

    ImageBuf src(ImageSpec(16, 16, 1, TypeFloat));
    ImageBufAlgo::fill(src, { 0.5f });
    ImageBuf src4(ImageSpec(16, 16, 4, TypeFloat));
    ImageBufAlgo::fill(src4, { 0.1f, 0.2f, 0.3f, 0.4f });

    const std::pair<const char*, const char*> methods[]
        = { { "bayer", "linear" }, { "bayer", "MHC" }, { "xtrans", "linear" } };
    for (auto& [pattern, algorithm] : methods) {
        ParamValue options[] = { { "pattern", pattern },
                                 { "algorithm", algorithm } };

        // dst with too few channels
        for (int nc = 1; nc <= 2; ++nc) {
            ImageBuf dst(ImageSpec(16, 16, nc, TypeFloat));
            OIIO_CHECK_ASSERT(!ImageBufAlgo::demosaic(dst, src, options));
            OIIO_CHECK_ASSERT(dst.has_error());
            dst.geterror();
        }

        // Each src channel, to a new dst and to one with extra channels
        for (int chan = 0; chan < 4; ++chan) {
            float expected = 0.1f * (chan + 1);
            ROI roi(0, 16, 0, 16, 0, 1, chan, chan + 1);
            ImageBuf fresh = ImageBufAlgo::demosaic(src4, options, roi);
            OIIO_CHECK_ASSERT(!fresh.has_error());
            OIIO_CHECK_EQUAL(fresh.nchannels(), 3);
            ImageBuf dst(ImageSpec(16, 16, 5, TypeFloat));
            ImageBufAlgo::fill(dst, { 9.0f, 9.0f, 9.0f, 9.0f, 9.0f });
            OIIO_CHECK_ASSERT(ImageBufAlgo::demosaic(dst, src4, options, roi));
            for (int c = 0; c < 3; ++c) {
                OIIO_CHECK_EQUAL_THRESH(fresh.getchannel(7, 7, 0, c), expected,
                                        1e-5f);
                OIIO_CHECK_EQUAL_THRESH(dst.getchannel(7, 7, 0, c), expected,
                                        1e-5f);
            }
            OIIO_CHECK_EQUAL(dst.getchannel(7, 7, 0, 3), 9.0f);
            OIIO_CHECK_EQUAL(dst.getchannel(7, 7, 0, 4), 9.0f);
        }

        // src channel out of range
        for (int chan : { -1, 1, 3 }) {
            ROI roi(0, 16, 0, 16, 0, 1, chan, chan + 3);
            ImageBuf fresh = ImageBufAlgo::demosaic(src, options, roi);
            OIIO_CHECK_ASSERT(fresh.has_error());
            fresh.geterror();
            ImageBuf dst(ImageSpec(16, 16, 5, TypeFloat));
            OIIO_CHECK_ASSERT(!ImageBufAlgo::demosaic(dst, src, options, roi));
            OIIO_CHECK_ASSERT(dst.has_error());
            dst.geterror();
        }

        // Uninitialized src
        {
            ImageBuf dst;
            OIIO_CHECK_ASSERT(
                !ImageBufAlgo::demosaic(dst, ImageBuf(), options));
            OIIO_CHECK_ASSERT(dst.has_error());
            dst.geterror();
        }
    }
}



// ROI that extends beyond src, or doesn't overlap it at all. The result must
// match demosaicing a src that was explicitly padded by repeating the nearest
// rows and columns having the same color filter layout.
static void
test_demosaic_roi_outside_src()
{
    OIIO::print("Testing demosaic ROI outside src\n");

    ImageBuf src(ImageSpec(16, 16, 1, TypeFloat));
    for (ImageBuf::Iterator<float> p(src); !p.done(); ++p)
        p[0] = float((p.x() * 7 + p.y() * 13) % 17) / 17.0f;

    const std::pair<const char*, const char*> methods[]
        = { { "bayer", "linear" }, { "bayer", "MHC" }, { "xtrans", "linear" } };
    for (auto& [pattern, algorithm] : methods) {
        ParamValue options[] = { { "pattern", pattern },
                                 { "algorithm", algorithm } };

        const int period = string_view(pattern) == "xtrans" ? 6 : 2;
        auto nearest     = [=](int v) {
            while (v < 0)
                v += period;
            while (v >= 16)
                v -= period;
            return v;
        };
        ImageSpec padspec(160, 160, 1, TypeFloat);
        padspec.x = padspec.y = -72;
        ImageBuf padded(padspec);
        for (ImageBuf::Iterator<float> p(padded); !p.done(); ++p)
            p[0] = src.getchannel(nearest(p.x()), nearest(p.y()), 0, 0);
        ImageBuf expected = ImageBufAlgo::demosaic(padded, options);
        OIIO_CHECK_ASSERT(!expected.has_error());

        std::vector<ROI> rois = { ROI(-40, -20, 0, 16), ROI(40, 60, 0, 16),
                                  ROI(0, 16, 40, 60), src.roi() };
        for (int xbegin = -20; xbegin <= 0; ++xbegin)
            rois.emplace_back(xbegin, 30, -10, 30);
        for (ROI roi : rois) {
            ImageBuf dst = ImageBufAlgo::demosaic(src, options, roi);
            OIIO_CHECK_ASSERT(!dst.has_error());
            auto comp = ImageBufAlgo::compare(dst, expected, 0.0f, 0.0f,
                                              dst.roi());
            OIIO_CHECK_EQUAL(comp.maxerror, 0.0);
        }

        // Disjoint from an existing dst, which must be left alone
        ImageBuf dst(ImageSpec(16, 16, 3, TypeFloat));
        ImageBufAlgo::fill(dst, { 9.0f, 9.0f, 9.0f });
        for (ROI roi : { ROI(40, 60, 0, 16), ROI(-60, -40, 0, 16),
                         ROI(0, 16, 40, 60), ROI(0, 16, 0, 16, 1, 2) }) {
            OIIO_CHECK_ASSERT(ImageBufAlgo::demosaic(dst, src, options, roi));
            OIIO_CHECK_ASSERT(ImageBufAlgo::isConstantColor(dst));
        }
    }
}



// clang-format off
// Neat trick macro to prefix in front of the calls where we want to
// run it in both hwy and non-hwy modes. It will loop over both settings.
#define HWY_TEST                                    \
    for (hwy_on = 0; hwy_on <= hwy_build; ++hwy_on) \
        OIIO::attribute("enable_hwy", hwy_on), /* next command */
// clang-format on



int
main(int argc, char** argv)
{
#if !defined(NDEBUG) || defined(OIIO_CI) || defined(OIIO_CODE_COVERAGE)
    // For the sake of test time, reduce the default iterations for DEBUG,
    // CI, and code coverage builds. Explicit use of --iters or --trials
    // will override this, since it comes before the getargs() call.
    iterations /= 10;
    ntrials = 1;
#endif
#if !defined(NDEBUG)
    // For debug+CI combination runs, reduce to truly one iteration.
    if (Strutil::stoi(Sysutil::getenv("OpenImageIO_CI")) != 0)
        iterations = 1;
#endif

    getargs(argc, argv);

    test_type_merge();
    test_zero_fill();
    test_copy();
    test_crop();
    test_paste();
    test_paste_deep();
    test_make_kernel();
    test_channel_append();
    HWY_TEST test_add();
    HWY_TEST test_sub();
    HWY_TEST test_mul();
    HWY_TEST test_mad();
    test_hwy_strided_roi_fallback();
    test_min();
    test_max();
    test_over(TypeFloat);
    test_over(TypeHalf);
    test_over_rgbafloat_layouts();
    test_zover();
    test_invalid_channel_designations();
    test_resample_hwy_nearest();
    test_resample_correctness();
    test_resample_channel_bounds();
    test_dst_more_channels_than_src();
    test_resample();
    test_resize_nonseparable_radii();
    test_compare();
    test_isConstantColor();
    test_isConstantChannel();
    test_isMonochrome();
    test_computePixelStats();
    test_decorr_stretch();
    histogram_computation_test();
    test_maketx_from_imagebuf();
    test_IBAprep();
    test_validate_st_warp_checks();
    test_warp_fewer_dst_channels();
    test_opencv();
    test_color_management();
    test_yee();
    test_FLIP();
    test_demosaic();
    test_demosaic_channels();
    test_demosaic_roi_outside_src();
    test_simple_perpixel<float>();
    test_simple_perpixel<half>();

    benchmark_parallel_image(64, iterations * 64);
    benchmark_parallel_image(512, iterations * 16);
    benchmark_parallel_image(1024, iterations * 4);
#if defined(NDEBUG) || !defined(OIIO_CI)
    benchmark_parallel_image(2048, iterations);
#endif

    return unit_test_failures;
}
