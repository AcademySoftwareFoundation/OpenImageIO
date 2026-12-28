// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

// Make sure that a program can use OIIO_DEFAULT_ABI to get exactly the API of
// an older release. This is compiled once for each such release.

#ifndef OIIO_DEFAULT_ABI
#    define OIIO_DEFAULT_ABI 301
#endif

#include <algorithm>
#include <iostream>
#include <type_traits>
#include <vector>

#include <OpenImageIO/color.h>
#include <OpenImageIO/deepdata.h>
#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/fmath.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imagebufalgo.h>
#include <OpenImageIO/imagebufalgo_util.h>
#include <OpenImageIO/imagecache.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/simd.h>
#include <OpenImageIO/texture.h>
#include <OpenImageIO/unittest.h>

// Also checks that unqualified names aren't ambiguous
using namespace OIIO;

static_assert(std::is_same_v<ImageInput, OIIO::v3_1::ImageInput>);
static_assert(std::is_same_v<ImageOutput, OIIO::v3_1::ImageOutput>);
static_assert(std::is_same_v<OIIO::ImageInput, OIIO::v3_1::ImageInput>);
static_assert(!std::is_same_v<OIIO::ImageInput, OIIO::v3_3::ImageInput>);
static_assert(OIIO_PLUGIN_VERSION == 27);

const int W = 16, H = 8, NC = 3;



OIIO_PLUGIN_NAMESPACE_BEGIN

class CustomInput final : public ImageInput {
public:
    const char* format_name() const override { return "customdef"; }
    bool valid_file(const std::string&) const override { return true; }
    bool open(const std::string&, ImageSpec& spec) override
    {
        m_spec = spec = ImageSpec(W, H, NC, TypeFloat);
        return true;
    }
    bool close() override { return true; }
    bool read_native_scanline(int, int, int y, int, void* data) override
    {
        std::fill_n((float*)data, W * NC, float(y));
        return true;
    }
    static ImageInput* create() { return new CustomInput; }
};

OIIO_PLUGIN_NAMESPACE_END



template<class Input>
static void
check_custom(const std::string& name)
{
    std::vector<float> p(W * H * NC);
    auto in = Input::open(name);
    OIIO_CHECK_ASSERT(in);
    OIIO_CHECK_ASSERT(in && in->read_image(0, 0, 0, NC, make_span(p)));
    OIIO_CHECK_EQUAL(p.back(), H - 1);
}



int
main()
{
    // Functions that have an overload for each ABI have only one here, so even
    // these unusual uses work.
    bool (ImageCache::*add_file)(ustring, ImageInput::Creator, const ImageSpec*,
                                 bool) = &ImageCache::add_file;
    auto also_add_file                 = &ImageCache::add_file;
    OIIO_CHECK_ASSERT(add_file == also_add_file);
    auto declare = &OIIO::declare_imageio_format;

    static const char* extensions[] = { "customdef", nullptr };
    declare("customdef", CustomInput::create, extensions, nullptr, nullptr,
            nullptr);
    declare_imageio_format("nulldef", {}, {}, {}, {}, {});

    // Newer classes are still available by name
    check_custom<ImageInput>("x.customdef");
    check_custom<OIIO::v3_3::ImageInput>("x.customdef");

    ImageBuf buf(ImageSpec(W, H, NC, TypeUInt8));
    ImageBufAlgo::fill(buf, { 1.0f, 0.5f, 0.25f });
    std::unique_ptr<ImageOutput> out = ImageOutput::create("default-abi.tif");
    OIIO_CHECK_ASSERT(out && out->open("default-abi.tif", buf.spec()));
    OIIO_CHECK_ASSERT(buf.write(out.get()));
    OIIO_CHECK_ASSERT(out->close());
    OIIO_CHECK_ASSERT(!buf.write({}));
    OIIO_CHECK_ASSERT(Strutil::contains(buf.geterror(), "Empty ImageOutput"));
    std::unique_ptr<ImageInput> in = ImageInput::open("default-abi.tif");
    OIIO_CHECK_ASSERT(in && in->spec().width == W);

    auto ic = ImageCache::create(false);
    OIIO_CHECK_ASSERT(
        ic->add_file(ustring("some.custom"), CustomInput::create));
    OIIO_CHECK_ASSERT(ic->add_file(ustring("default-abi.tif")));
    OIIO_CHECK_ASSERT(ic->add_file(ustring("default-abi.tif"), {}));
    std::vector<float> p(W * H * NC);
    OIIO_CHECK_ASSERT(ic->get_pixels(ustring("some.custom"), 0, 0, 0, W, 0, H,
                                     0, 1, TypeFloat, p.data()));
    OIIO_CHECK_EQUAL(p.back(), H - 1);

    std::cout << "OIIO_DEFAULT_ABI " << OIIO_DEFAULT_ABI << ", "
              << unit_test_failures << " failures" << std::endl;
    return unit_test_failures != 0;
}
