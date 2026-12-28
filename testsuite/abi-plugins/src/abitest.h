// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

// A trivial image format that can be implemented with the ImageInput and
// ImageOutput of any ABI version, and checks that exercise it through the API
// of any ABI version.

#pragma once

#include <atomic>
#include <chrono>
#include <cstring>
#include <thread>
#include <vector>

#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imagecache.h>
#include <OpenImageIO/imageio.h>
#ifndef ABITEST_NAME /* not for plugins: it prints upon unloading */
#    include <OpenImageIO/unittest.h>
#endif

namespace abitest {

using namespace OIIO;

struct Old {
    using Input                       = v3_1::ImageInput;
    using Output                      = v3_1::ImageOutput;
    static constexpr const char* name = "abiold";
};

struct New {
    using Input                       = v3_3::ImageInput;
    using Output                      = v3_3::ImageOutput;
    static constexpr const char* name = "abinew";
};

struct Header {
    char magic[4];
    int32_t fastcopy, width, height, nchannels;
};


template<class ABI> class TestInput final : public ABI::Input {
public:
    using Base = typename ABI::Input;

    ~TestInput() override { (void)close(); }
    const char* format_name() const override { return ABI::name; }
    int supports(string_view feature) const override
    {
        return feature == "ioproxy";
    }
    bool valid_file(Filesystem::IOProxy* io) const override
    {
        char magic[4] = {};
        return io && io->pread(magic, 4, 0) == 4 && !memcmp(magic, "ABIT", 4);
    }
    bool open(const std::string& name, ImageSpec& newspec,
              const ImageSpec& config) override
    {
        this->ioproxy_retrieve_from_config(config);
        return open(name, newspec);
    }
    bool open(const std::string& name, ImageSpec& newspec) override
    {
        Header h;
        if (!this->ioproxy_use_or_open(name))
            return false;
        if (!this->ioseek(0) || !this->ioread(&h, sizeof(h))
            || memcmp(h.magic, "ABIT", 4)) {
            this->errorfmt("not an abitest file");
            (void)close();
            return false;
        }
        this->m_spec = ImageSpec(h.width, h.height, h.nchannels,
                                 TypeDesc::FLOAT);
        this->m_spec.attribute("abitest:fastcopy", h.fastcopy);
        this->m_spec.attribute("abitest:threads", this->threads());
        if (!this->check_open(this->m_spec))
            return false;
        newspec = this->m_spec;
        return true;
    }
    bool close() override
    {
        this->ioproxy_clear();
        return true;
    }
    bool read_native_scanline(int subimage, int miplevel, int y, int /*z*/,
                              void* data) override
    {
        typename Base::lock_guard lock(*this);
        if (!this->seek_subimage(subimage, miplevel))
            return false;
        size_t n = this->m_spec.scanline_bytes();
        return this->ioseek(sizeof(Header) + n * y) && this->ioread(data, n);
    }
    static Base* create() { return new TestInput; }
};


template<class ABI> class TestOutput final : public ABI::Output {
public:
    using Base = typename ABI::Output;

    ~TestOutput() override { (void)close(); }
    const char* format_name() const override { return ABI::name; }
    int supports(string_view feature) const override
    {
        return feature == "ioproxy";
    }
    bool open(const std::string& name, const ImageSpec& spec,
              typename Base::OpenMode mode) override
    {
        if (!this->check_open(mode, spec))
            return false;
        this->m_spec.set_format(TypeDesc::FLOAT);
        this->ioproxy_retrieve_from_config(spec);
        return this->ioproxy_use_or_open(name) && write_header(0);
    }
    bool close() override
    {
        this->ioproxy_clear();
        return true;
    }
    bool write_scanline(int y, int z, TypeDesc format, const void* data,
                        stride_t xstride) override
    {
        if (y < 0 || y >= this->m_spec.height) {
            this->errorfmt("abitest: bad scanline {}", y);
            return false;
        }
        data = this->to_native_scanline(format, data, xstride, m_scratch, 0, y,
                                        z);
        size_t n = this->m_spec.scanline_bytes();
        return this->ioseek(sizeof(Header) + n * y) && this->iowrite(data, n);
    }
    bool copy_image(typename Base::ImageInput* in) override
    {
        // The "fast path" is just the generic one, but leaves evidence
        bool ok = Base::copy_image(in);
        if (ok && dynamic_cast<TestInput<ABI>*>(in))
            ok = write_header(1);
        return ok;
    }
    static Base* create() { return new TestOutput; }

private:
    bool write_header(int fastcopy)
    {
        const ImageSpec& s(this->m_spec);
        Header h {
            { 'A', 'B', 'I', 'T' }, fastcopy, s.width, s.height, s.nchannels
        };
        return this->ioseek(0) && this->iowrite(&h, sizeof(h));
    }
    std::vector<unsigned char> m_scratch;
};


#ifndef ABITEST_NAME

constexpr int W = 7, H = 5, NC = 3;

inline std::vector<float>
test_pixels()
{
    std::vector<float> p(W * H * NC);
    for (size_t i = 0; i < p.size(); ++i)
        p[i] = float(i) / 128.0f;
    return p;
}


template<class API>
void
check_pixels(typename API::Input& in)
{
    std::vector<float> p(W * H * NC);
    OIIO_CHECK_ASSERT(in.read_image(0, 0, 0, NC, make_span(p)));
    OIIO_CHECK_ASSERT(p == test_pixels());
    OIIO_CHECK_ASSERT(!in.has_error());
}


template<class API>
void
check_write(const std::string& format, const std::string& filename)
{
    auto pixels = test_pixels();
    auto out    = API::Output::create(format);
    OIIO_CHECK_ASSERT(out);
    if (!out)
        return;
    OIIO_CHECK_EQUAL(std::string(out->format_name()), format);
    OIIO_CHECK_ASSERT(out->open(filename, ImageSpec(W, H, NC, TypeFloat)));
    OIIO_CHECK_EQUAL(out->spec().width, W);
    OIIO_CHECK_ASSERT(out->write_image(make_span(pixels)));
    OIIO_CHECK_ASSERT(!out->has_error());
    OIIO_CHECK_ASSERT(out->close());
}


// Use formats `format` and `other` via the API of the given ABI version. Files
// are written with names that start with `prefix`.
template<class API>
void
check_format(const std::string& format, const std::string& other,
             const std::string& prefix)
{
    using Input           = typename API::Input;
    using Output          = typename API::Output;
    std::string file      = prefix + "a." + format;
    std::string otherfile = prefix + "b." + other;
    std::string copyfile  = prefix + "c." + format;
    std::string badfile   = prefix + "bad." + format;
    auto pixels           = test_pixels();
    ImageSpec spec;

    // Basic write and read
    check_write<API>(format, file);
    check_write<API>(other, otherfile);
    auto in = Input::open(file);
    OIIO_CHECK_ASSERT(in);
    if (!in)
        return;
    OIIO_CHECK_EQUAL(std::string(in->format_name()), format);
    OIIO_CHECK_EQUAL(in->spec().width, W);
    OIIO_CHECK_EQUAL(in->spec(0, 0).height, H);
    OIIO_CHECK_EQUAL(in->spec_dimensions(0, 0).nchannels, NC);
    check_pixels<API>(*in);

    // Concurrent reads from one ImageInput
    std::vector<std::thread> workers;
    for (int t = 0; t < 4; ++t)
        workers.emplace_back([&] {
            for (int i = 0; i < 20; ++i)
                check_pixels<API>(*in);
        });
    for (auto& w : workers)
        w.join();

    // Holding the lock must exclude other threads from the plugin's methods
    {
        std::atomic<bool> tried { false }, done { false };
        in->lock();
        std::thread reader([&] {
            bool locked = in->try_lock();
            OIIO_CHECK_ASSERT(!locked);
            if (locked)
                in->unlock();
            tried = true;
            std::vector<float> scanline(W * NC);
            OIIO_CHECK_ASSERT(
                in->read_native_scanline(0, 0, 0, 0, scanline.data()));
            done = true;
        });
        while (!tried)
            std::this_thread::yield();
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        OIIO_CHECK_ASSERT(!done);
        in->unlock();
        reader.join();
        OIIO_CHECK_ASSERT(done);
    }

    // threads(n) must reach the plugin
    in = Input::create(format);
    in->threads(3);
    OIIO_CHECK_ASSERT(in->open(file, spec));
    OIIO_CHECK_EQUAL(spec.get_int_attribute("abitest:threads"), 3);

    // Errors set by the plugin
    Filesystem::write_text_file(badfile, "this is something else entirely");
    in = Input::create(format);
    OIIO_CHECK_ASSERT(!in->open(badfile, spec));
    OIIO_CHECK_ASSERT(in->has_error());
    OIIO_CHECK_EQUAL(in->geterror(), "not an abitest file");
    OIIO_CHECK_ASSERT(!in->has_error());
    OIIO_CHECK_ASSERT(!Input::open(badfile));
    OIIO_CHECK_ASSERT(OIIO::geterror().size());
    auto out = Output::create(format);
    OIIO_CHECK_ASSERT(out->open(copyfile, ImageSpec(W, H, NC, TypeFloat)));
    OIIO_CHECK_ASSERT(!out->write_scanline(H + 1, 0, TypeFloat, pixels.data()));
    OIIO_CHECK_EQUAL(out->geterror(), "abitest: bad scanline 6");
    OIIO_CHECK_ASSERT(out->close());
    ImageSpec outspec(W, H, NC, TypeFloat);
    out = Output::create(format);
    OIIO_CHECK_ASSERT(out->open(copyfile, 1, &outspec));
    OIIO_CHECK_EQUAL(out->spec().width, W);
    OIIO_CHECK_ASSERT(out->close());

    // IOProxy
    std::vector<unsigned char> buffer;
    Filesystem::IOVecOutput vecout(buffer);
    out = Output::create(format, &vecout);
    OIIO_CHECK_ASSERT(out && out->open("mem", ImageSpec(W, H, NC, TypeFloat))
                      && out->write_image(TypeFloat, pixels.data())
                      && out->close());
    Filesystem::IOMemReader memreader(buffer.data(), buffer.size());
    in = Input::open("mem." + format, nullptr, &memreader);
    OIIO_CHECK_ASSERT(in);
    if (in)
        check_pixels<API>(*in);

    // copy_image. Only when the input has the same format can the plugin
    // recognize it as its own class.
    for (bool same : { true, false }) {
        in  = Input::open(same ? file : otherfile);
        out = Output::create(format);
        OIIO_CHECK_ASSERT(out->open(copyfile, in->spec()));
        OIIO_CHECK_ASSERT(out->copy_image(in.get()));
        OIIO_CHECK_ASSERT(out->close());
        in = Input::open(copyfile);
        OIIO_CHECK_EQUAL(in->spec().get_int_attribute("abitest:fastcopy", -1),
                         int(same));
        check_pixels<API>(*in);
    }
    OIIO_CHECK_ASSERT(!out->copy_image(nullptr));
    OIIO_CHECK_ASSERT(out->geterror().size());

    // ImageBuf writing to an open ImageOutput
    ImageBuf buf(ImageSpec(W, H, NC, TypeFloat), make_cspan(pixels));
    out = Output::create(format);
    OIIO_CHECK_ASSERT(out->open(copyfile, buf.spec()));
    OIIO_CHECK_ASSERT(buf.write(out.get()));
    OIIO_CHECK_ASSERT(out->close());
    in = Input::open(copyfile);
    check_pixels<API>(*in);

    // ImageBuf reading, both directly and with an ImageCache
    for (bool cached : { false, true }) {
        ImageBuf r(copyfile, 0, 0,
                   cached ? ImageCache::create(false)
                          : std::shared_ptr<ImageCache>());
        OIIO_CHECK_ASSERT(r.read(0, 0, !cached, TypeFloat));
        OIIO_CHECK_EQUAL(r.getchannel(W - 1, H - 1, 0, NC - 1), pixels.back());
    }

    in.reset();
    out.reset();
    for (auto& f : { file, otherfile, copyfile, badfile })
        Filesystem::remove(f);
}

#endif /* ABITEST_NAME */

}  // namespace abitest
