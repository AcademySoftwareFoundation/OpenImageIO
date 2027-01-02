// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

// Make sure that the v3_1 versions of ImageInput and ImageOutput keep working,
// even though they are no longer the default. This must always name them
// explicitly.

#include <algorithm>
#include <iostream>
#include <vector>

#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imagecache.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/unittest.h>

using OIIO::ImageSpec;
using OIIO::TypeDesc;
using Input  = OIIO::v3_1::ImageInput;
using Output = OIIO::v3_1::ImageOutput;

static_assert(!std::is_same_v<OIIO::ImageInput, Input>);
static_assert(!std::is_same_v<OIIO::ImageOutput, Output>);

const int W = 64, H = 48, NC = 3;


static std::vector<unsigned char>
read_pixels(Input& in)
{
    std::vector<unsigned char> p(W * H * NC);
    OIIO_CHECK_ASSERT(in.read_image(0, 0, 0, NC, OIIO::make_span(p)));
    OIIO_CHECK_ASSERT(!in.has_error());
    return p;
}



static void
test_format(const std::string& ext, TypeDesc type, bool lossless)
{
    std::cout << "Testing " << ext << std::endl;
    std::vector<unsigned char> pixels(W * H * NC);
    for (size_t i = 0; i < pixels.size(); ++i)
        pixels[i] = (unsigned char)(i / NC % W * 3);
    std::string name = "test." + ext, copyname = "copy." + ext;

    std::unique_ptr<Output> out = Output::create(name);
    OIIO_CHECK_ASSERT(out);
    OIIO_CHECK_ASSERT(out->open(name, ImageSpec(W, H, NC, type)));
    OIIO_CHECK_EQUAL(out->spec().width, W);
    for (int y = 0; y < H; ++y)
        OIIO_CHECK_ASSERT(
            out->write_scanline(y, 0, OIIO::TypeUInt8, &pixels[y * W * NC]));
    OIIO_CHECK_ASSERT(out->close());

    std::unique_ptr<Input> in = Input::open(name);
    OIIO_CHECK_ASSERT(in);
    OIIO_CHECK_EQUAL(in->spec().width, W);
    OIIO_CHECK_EQUAL(in->spec(0, 0).height, H);
    auto orig = read_pixels(*in);
    if (lossless)
        OIIO_CHECK_ASSERT(orig == pixels);

    // copy_image
    if (lossless) {
        out = Output::create(copyname);
        OIIO_CHECK_ASSERT(out->open(copyname, in->spec()));
        OIIO_CHECK_ASSERT(out->copy_image(in.get()));
        out.reset();
        in = Input::open(copyname);
        OIIO_CHECK_ASSERT(in);
        OIIO_CHECK_ASSERT(read_pixels(*in) == orig);
    }
    OIIO_CHECK_ASSERT(in->close());

    // IOProxy
    std::vector<unsigned char> buffer;
    OIIO::Filesystem::IOVecOutput vecout(buffer);
    out = Output::create(name, &vecout);
    OIIO_CHECK_ASSERT(out && out->open(name, ImageSpec(W, H, NC, type))
                      && out->write_image(OIIO::TypeUInt8, pixels.data())
                      && out->close());
    OIIO::Filesystem::IOMemReader memreader(buffer.data(), buffer.size());
    in = Input::open(name, nullptr, &memreader);
    OIIO_CHECK_ASSERT(in);
    OIIO_CHECK_ASSERT(read_pixels(*in) == orig);

    // Errors
    in = Input::create(ext);
    ImageSpec spec;
    OIIO_CHECK_ASSERT(!in->open("nonexistent." + ext, spec));
    OIIO_CHECK_ASSERT(in->geterror().size());

    // ImageBuf
    OIIO::ImageBuf buf(name);
    out = Output::create(copyname);
    OIIO_CHECK_ASSERT(out->open(copyname, buf.spec()));
    OIIO_CHECK_ASSERT(buf.write(out.get()));
}



// A user's own reader that derives from v3_1::ImageInput
class CustomInput final : public Input {
public:
    const char* format_name() const override { return "custom31"; }
    bool valid_file(const std::string&) const override { return true; }
    bool open(const std::string&, ImageSpec& spec) override
    {
        m_spec = spec = ImageSpec(W, H, NC, OIIO::TypeFloat);
        return true;
    }
    bool close() override { return true; }
    bool read_native_scanline(int, int, int y, int, void* data) override
    {
        std::fill_n((float*)data, W * NC, float(y));
        return true;
    }
    static Input* create() { return new CustomInput; }
};



static void
test_custom()
{
    std::cout << "Testing custom reader" << std::endl;
    std::vector<float> p(W * H * NC);

    // Used by an ImageCache
    auto ic = OIIO::ImageCache::create();
    OIIO::ustring name("some.custom");
    OIIO_CHECK_ASSERT(ic->add_file(name, CustomInput::create));
    OIIO_CHECK_ASSERT(ic->get_pixels(name, 0, 0, 0, W, 0, H, 0, 1,
                                     OIIO::TypeFloat, p.data()));
    OIIO_CHECK_EQUAL(p.back(), H - 1);

    // Registered as a format, then used by both the old and the new API
    static const char* extensions[] = { "custom31", nullptr };
    Output::Creator no_output       = nullptr;
    OIIO::v3_1::declare_imageio_format("custom31", CustomInput::create,
                                       extensions, no_output, nullptr, nullptr);
    std::unique_ptr<Input> in = Input::open("x.custom31");
    OIIO_CHECK_ASSERT(in);
    OIIO_CHECK_ASSERT(dynamic_cast<CustomInput*>(in.get()));
    OIIO_CHECK_ASSERT(in->read_image(0, 0, 0, NC, OIIO::make_span(p)));
    OIIO_CHECK_EQUAL(p.back(), H - 1);
    std::fill(p.begin(), p.end(), 0.0f);
    auto newin = OIIO::ImageInput::open("x.custom31");
    OIIO_CHECK_ASSERT(newin);
    OIIO_CHECK_ASSERT(newin->read_image(0, 0, 0, NC, OIIO::make_span(p)));
    OIIO_CHECK_EQUAL(p.back(), H - 1);
}



int
main()
{
    test_format("tif", OIIO::TypeUInt8, true);
    test_format("exr", OIIO::TypeHalf, true);
    test_format("jpg", OIIO::TypeUInt8, false);
    test_custom();
    std::cout << "Done, " << unit_test_failures << " failures" << std::endl;
    return unit_test_failures != 0;
}
