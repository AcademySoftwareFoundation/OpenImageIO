// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

/////////////////////////////////////////////////////////////////////////
// Tests related to ImageInput and ImageOutput
/////////////////////////////////////////////////////////////////////////

#include <iostream>

#if defined(__linux__)
#    include <fenv.h>  // For feenableexcept()
#endif

#include <OpenImageIO/argparse.h>
#include <OpenImageIO/benchmark.h>
#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imagebufalgo.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/unittest.h>

using namespace OIIO;


static std::string onlyformat = Sysutil::getenv("IMAGEINOUTTEST_ONLY_FORMAT");
static std::string skipformat = Sysutil::getenv("IMAGEINOUTTEST_SKIP_FORMAT");
static bool nodelete          = false;  // Don't delete the test files
static bool enable_fpe        = false;  // Throw exceptions on FP errors.

static int ntrials    = 5;
static int iterations = 1;



static void
getargs(int argc, char* argv[])
{
    // clang-format off
    ArgParse ap;
    ap.intro("imageinout_test -- unit test and benchmarks for image formats\n"
             OIIO_INTRO_STRING)
      .usage("imageinout_test [options]");

    ap.arg("--no-delete", &nodelete)
      .help("Don't delete temporary test files");
    ap.arg("--enable-fpe", &enable_fpe)
      .help("Enable floating point exceptions.");
    ap.arg("--onlyformat %s:FORMAT", &onlyformat)
      .help("Test only one format");
    ap.arg("--skipformat %s:FORMAT", &skipformat)
      .help("Skip test of one format");
    ap.arg("--iterations %d", &iterations)
      .help(Strutil::format("Number of benchmark iterations per trial (default: {})", iterations));
    ap.arg("--trials %d", &ntrials).help("Number of benchmark trials");

    ap.parse_args(argc, (const char**)argv);
    // clang-format on
}



// Generate a small test image appropriate to the given format
static ImageBuf
make_test_image(string_view formatname)
{
    ImageBuf buf;
    auto out = ImageOutput::create(formatname);
    OIIO_DASSERT(out);
    ImageSpec spec(64, 64, 4, TypeFloat);
    float pval = 1.0f;
    // Fill with 0 for lossy HEIF
    if (formatname == "heif")
        pval = 0.0f;

    // Accommodate limited numbers of channels
    if (formatname == "zfile" || formatname == "fits")
        spec.nchannels = 1;  // these formats are single channel
    else if (!out->supports("alpha"))
        spec.nchannels = std::min(spec.nchannels, 3);

    // Webp library seems to automatically truncate alpha when it's 1.0,
    // botching our comparisons. Just ease the headache of tests by sticking
    // to RGB.
    if (formatname == "webp")
        spec.nchannels = 3;

    // Force a fixed datetime metadata so it can't differ between writes
    // and make different file patterns for these tests.
    spec.attribute("DateTime", "01/01/2000 00:00:00");

    buf.reset(spec);
    ImageBufAlgo::fill(buf, { pval, pval, pval, 1.0f });
    return buf;
}



#define CHECKED(obj, call)                                    \
    if (!obj->call) {                                         \
        if (do_asserts)                                       \
            OIIO_CHECK_ASSERT(false && #call);                \
        if (errmsg)                                           \
            *errmsg = obj->geterror();                        \
        else                                                  \
            std::cout << "      " << obj->geterror() << "\n"; \
        return false;                                         \
    }


static bool
checked_write(ImageOutput* out, string_view filename, const ImageSpec& spec,
              TypeDesc type, image_span<const std::byte> data,
              bool do_asserts = true, std::string* errmsg = nullptr,
              Filesystem::IOProxy* ioproxy = nullptr)
{
    if (errmsg)
        *errmsg = "";
    std::unique_ptr<ImageOutput> out_local;
    if (!out) {
        out_local = ImageOutput::create(filename, ioproxy);
        out       = out_local.get();
    }
    OIIO_CHECK_ASSERT(out && "Failed to create output");
    if (!out) {
        if (errmsg)
            *errmsg = OIIO::geterror();
        else
            print("      {}\n", OIIO::geterror());
        return false;
    }

    CHECKED(out, open(filename, spec));
    CHECKED(out, write_image(type, data));
    CHECKED(out, close());
    return true;
}



static bool
checked_read(ImageInput* in, string_view filename,
             std::vector<unsigned char>& data, TypeDesc datatype = TypeFloat,
             bool already_opened = false, bool do_asserts = true,
             std::string* errmsg = nullptr)
{
    if (errmsg)
        *errmsg = "";
    std::unique_ptr<ImageInput> in_local;
    if (!in) {
        in_local       = ImageInput::create(filename);
        in             = in_local.get();
        already_opened = false;
    }
    OIIO_CHECK_ASSERT(in && "Failed to create input");
    if (!already_opened) {
        ImageSpec spec;
        CHECKED(in, open(filename, spec));
    }
    data.resize(in->spec().image_pixels() * in->spec().nchannels
                * datatype.size());
    CHECKED(in,
            read_image(0, 0, 0, in->spec().nchannels, datatype, data.data()));
    CHECKED(in, close());
    return true;
}



// Helper for test_all_formats: write the pixels in buf to an in-memory
// IOProxy, make sure it matches byte for byte the file named by disk_filename.
static bool
test_write_proxy(string_view formatname, string_view extension,
                 const std::string& disk_filename, ImageBuf& buf)
{
    std::cout << "    Writing Proxy " << formatname << " ... ";
    std::cout.flush();
    bool ok = true;
    Sysutil::Term term(stdout);

    // Use ImageOutput.write_image interface to write to outproxy
    Filesystem::IOVecOutput outproxy;
    ok = checked_write(nullptr, disk_filename, buf.spec(), buf.spec().format,
                       buf.localpixels_as_writable_byte_image_span(), true,
                       nullptr, &outproxy);

    // Use ImageBuf.write interface to write to outproxybuf
    Filesystem::IOVecOutput outproxybuf;
    buf.set_write_ioproxy(&outproxybuf);
    buf.write(disk_filename);

    if (nodelete) {
        // Debugging -- dump the proxies to disk
        Filesystem::write_binary_file(Strutil::fmt::format("outproxy.{}",
                                                           extension),
                                      outproxy.buffer());
        Filesystem::write_binary_file(Strutil::fmt::format("outproxybuf.{}",
                                                           extension),
                                      outproxybuf.buffer());
    }
    // Now read back in the actual disk file we wrote earlier.
    uint64_t bytes_written = Filesystem::file_size(disk_filename);
    std::vector<unsigned char> readbuf(bytes_written);
    size_t bread = Filesystem::read_bytes(disk_filename, readbuf.data(),
                                          bytes_written);

    // OK, now we have three vectors:
    //   - readbuf contains the bytes we actually wrote to disk
    //   - outproxy.buffer() contains the bytes we wrote to the proxy using
    //     ImageOutput.write_image().
    //   - outproxybuf.buffer() contains the bytes we wrote to the proxy using
    //     ImageBuf.write().
    // These should all match, byte-for-byte.
    ok = (bread == bytes_written && outproxy.buffer() == readbuf
          && outproxybuf.buffer() == readbuf);
    OIIO_CHECK_ASSERT(bread == bytes_written
                      && "Bytes read didn't match bytes written");
    OIIO_CHECK_ASSERT(outproxy.buffer() == readbuf
                      && "Write proxy via ImageOutput didn't match write file");
    if (outproxy.buffer() != readbuf) {
        Strutil::print("Write proxy via ImageBuf didn't match write file\n");
        Strutil::print("Sizes outproxy {} vs readbuf {}\n",
                       outproxy.buffer().size(), readbuf.size());
#if 0
        for (size_t i = 0, e = std::min(outproxy.buffer().size(), readbuf.size());
             i < e; ++i) {
            Strutil::print(" {0:2d}: {1:02x} '{1:c}' vs {2:02x} '{2:c}'\n",
                           i, outproxy.buffer()[i], readbuf[i]);
            if (outproxy.buffer()[i] != readbuf[i]) {
                Strutil::print("  Mismatch at byte {} outproxy {} vs readbuf {}\n",
                               i, outproxy.buffer()[i], readbuf[i]);
                break;
            }
        }
#endif
    }
    OIIO_CHECK_ASSERT(outproxybuf.buffer() == readbuf
                      && "Write proxy via ImageBuf didn't match write file");
    if (ok)
        std::cout << term.ansi("green", "OK\n");
    return ok;
}



bool
test_pixel_match(cspan<float> a, cspan<float> b, float eps = 1.0e-6f)
{
    if (a.size() != b.size())
        return false;
    int printed   = 0;
    bool ok       = true;
    float maxdiff = 0.0f;
    for (size_t i = 0, e = a.size(); i < e; ++i) {
        float diff = fabsf(a[i] - b[i]);
        if (diff > eps) {
            maxdiff = std::max(maxdiff, diff);
            ok      = false;
            if (printed++ < 16)
                print("\t[{}] {} {}, diff = {}\n", i, a[i], b[i], diff);
        }
    }
    if (!ok)
        print("\tmax diff = {}\n", maxdiff);
    return ok;
}



// Helper for test_all_formats: read the pixels of the given disk file into
// a buffer, then use an IOProxy to read the "file" from the buffer, and
// the pixels ought to match those of ImageBuf buf.
static bool
test_read_proxy(string_view formatname, string_view extension,
                const std::string& disk_filename, const ImageBuf& buf)
{
    bool ok = true;
    Sysutil::Term term(stdout);
    std::cout << "    Reading Proxy " << formatname << " ... ";
    std::cout.flush();

    auto nvalues = span_size_t(buf.spec().image_pixels()
                               * buf.spec().nchannels);
    float eps    = 0.0f;
    // Allow lossy formats to have a little more error
    if (formatname == "heif" || formatname == "jpegxl")
        eps = 0.001f;

    // Read the disk file into readbuf as a blob -- just a byte-for-byte
    // copy of the file, but in memory.
    uint64_t bytes_written = Filesystem::file_size(disk_filename);
    std::vector<unsigned char> readbuf(bytes_written);
    Filesystem::read_bytes(disk_filename, readbuf.data(), bytes_written);

    // Read the in-memory file using an ioproxy, with ImageInput
    Filesystem::IOMemReader inproxy(readbuf);
    std::string memname = Strutil::concat("mem.", extension);
    auto in             = ImageInput::open(memname, nullptr, &inproxy);
    OIIO_CHECK_ASSERT(in && "Failed to open input with proxy");
    if (in) {
        std::vector<unsigned char> readpixels;
        ok &= checked_read(in.get(), memname, readpixels, TypeFloat, true);
        OIIO_ASSERT(readpixels.size() == nvalues * sizeof(float));
        ok &= test_pixel_match({ (const float*)readpixels.data(), nvalues },
                               { (const float*)buf.localpixels(), nvalues },
                               eps);
        OIIO_CHECK_ASSERT(
            ok && "Read proxy with ImageInput didn't match original");
    } else {
        ok = false;
        std::cout << "Error was: " << OIIO::geterror() << "\n";
    }

    // Read the in-memory file using an ioproxy again, but with ImageInput
    Filesystem::IOMemReader inproxybuf(readbuf);
    ImageBuf inbuf(memname, 0, 0, nullptr, nullptr, &inproxybuf);
    bool ok2 = inbuf.read(0, 0, /*force*/ true, TypeFloat);
    if (!ok2) {
        std::cout << "Read failed: " << inbuf.geterror() << "\n";
        OIIO_CHECK_ASSERT(ok2);
        return false;
    }
    OIIO_ASSERT(inbuf.localpixels());
    OIIO_ASSERT(buf.localpixels());
    OIIO_CHECK_EQUAL(buf.spec().format, inbuf.spec().format);
    OIIO_CHECK_EQUAL(buf.spec().image_bytes(), inbuf.spec().image_bytes());
    ok2 &= test_pixel_match({ (const float*)inbuf.localpixels(), nvalues },
                            { (const float*)buf.localpixels(), nvalues }, eps);
    OIIO_CHECK_ASSERT(ok2 && "Read proxy with ImageBuf didn't match original");
    ok &= ok2;

    if (ok)
        std::cout << term.ansi("green", "OK\n");
    return ok;
}



// Test writer's ability to detect and recover from errors when asked to
// write an unwritable file (such as in a nonexistent directory).
static bool
test_write_unwritable(string_view extension, const ImageBuf& buf)
{
    bool ok = true;
    Sysutil::Term term(stdout);
    std::string bad_filename = Strutil::concat("bad/bad.", extension);
    std::cout << "    Writing bad to " << bad_filename << " ... ";
    auto badout = ImageOutput::create(bad_filename);
    if (badout) {
        std::string errmsg;
        ok = checked_write(badout.get(), bad_filename, buf.spec(),
                           buf.spec().format,
                           buf.localpixels_as_byte_image_span(),
                           /*do_asserts=*/false, &errmsg);
        if (!ok)
            std::cout << term.ansi("green", "OK") << " ("
                      << errmsg.substr(0, 60) << ")\n";
        else
            OIIO_CHECK_ASSERT(0 && "Bad write should not have 'succeeded'");
    } else {
        OIIO_CHECK_ASSERT(badout);
        ok = false;
    }
    return ok;
}



// Writers must tolerate alpha_channel and z_channel values that don't
// refer to an actual channel, and not use them as pixel indices.
static void
test_write_bad_channel_indices(string_view formatname, string_view extension,
                               const ImageBuf& buf)
{
    std::string filename = Strutil::format("imageinout_test-badchan-{}.{}",
                                           formatname, extension);
    for (int bad : { -2, buf.spec().nchannels, buf.spec().nchannels + 100 }) {
        std::cout << "    Writing with alpha/z channel " << bad << " ... ";
        ImageSpec spec     = buf.spec();
        spec.alpha_channel = bad;
        spec.z_channel     = bad;
        bool ok = checked_write(nullptr, filename, spec, spec.format,
                                buf.localpixels_as_byte_image_span());
        if (ok)
            std::cout << Sysutil::Term(stdout).ansi("green", "OK\n");
    }
    if (!nodelete)
        Filesystem::remove(filename);
}



static void
test_all_formats()
{
    Sysutil::Term term(stdout);
    std::cout << "Testing formats:\n";
    auto all_fmts
        = Strutil::splitsv(OIIO::get_string_attribute("extension_list"), ";");
    for (auto& e : all_fmts) {
        auto fmtexts           = Strutil::splitsv(e, ":");
        string_view formatname = fmtexts[0];
        // Skip "formats" that aren't amenable to this kind of testing
        if (formatname == "null" || formatname == "term")
            continue;
        float eps = 0.0f;
        // Allow lossy formats to have a little more error
        if (formatname == "heif" || formatname == "jpegxl")
            eps = 0.001f;

        if (onlyformat.size() && formatname != onlyformat)
            continue;
        if (formatname == skipformat)
            continue;

        auto extensions = Strutil::splitsv(fmtexts[1], ",");
        bool ok         = true;

        //
        // Try writing the file
        //
        std::string filename = Strutil::fmt::format("imageinout_test-{}.{}",
                                                    formatname, extensions[0]);
        auto out             = ImageOutput::create(filename);
        if (!out) {
            std::cout << "  [skipping " << formatname << " -- no writer]\n";
            (void)OIIO::geterror();  // discard error
            continue;
        }
        bool ioproxy_write_supported = out->supports("ioproxy");
        std::cout << "  " << formatname << " ("
                  << Strutil::join(extensions, ", ") << "):\n";

        ImageBuf buf             = make_test_image(formatname);
        const float* orig_pixels = (const float*)buf.localpixels();

        std::cout << "    Writing " << filename << " ... ";
        ok = checked_write(out.get(), filename, buf.spec(), buf.spec().format,
                           buf.localpixels_as_writable_byte_image_span());
        if (ok)
            std::cout << term.ansi("green", "OK\n");

        //
        // Try reading the file, and make sure it matches what we wrote
        //
        std::vector<unsigned char> pixels;
        auto in = ImageInput::create(filename);
        OIIO_CHECK_ASSERT(in && "Could not create reader");
        bool ioproxy_read_supported = in && in->supports("ioproxy");
        if (in) {
            std::cout << "    Reading " << filename << " ... ";
            ok = checked_read(in.get(), filename, pixels);
            if (!ok)
                continue;
            auto nvalues = span_size_t(buf.spec().image_pixels()
                                       * buf.spec().nchannels);
            ok = test_pixel_match({ orig_pixels, nvalues },
                                  { (const float*)pixels.data(), nvalues },
                                  eps);
            if (ok)
                std::cout << term.ansi("green", "OK\n");
            OIIO_CHECK_ASSERT(ok && "Failed read/write comparison");
        } else {
            (void)OIIO::geterror();  // discard error
        }
        if (!ok)
            continue;

        //
        // If this format supports proxies, round trip through memory
        //
        if (ioproxy_write_supported)
            test_write_proxy(formatname, extensions[0], filename, buf);
        if (ioproxy_read_supported)
            test_read_proxy(formatname, extensions[0], filename, buf);

        //
        // Test what happens when we write to an unwritable or nonexistent
        // directory. It should not crash! But appropriately return some
        // error.
        //
        test_write_unwritable(extensions[0], buf);

        test_write_bad_channel_indices(formatname, extensions[0], buf);

        if (!nodelete)
            Filesystem::remove(filename);
    }
    std::cout << "\n";
}



// A format that can't embed a thumbnail must not write the thumbnail_*
// attributes, where they'd describe a thumbnail that isn't in the file.
void
test_thumbnail_attribs()
{
    std::cout << "Testing that thumbnail attributes don't leak:\n";
    for (auto& e :
         Strutil::splitsv(OIIO::get_string_attribute("extension_list"), ";")) {
        auto fmtexts           = Strutil::splitsv(e, ":");
        string_view formatname = fmtexts[0];
        if (formatname == "term")
            continue;  // writes to the terminal, not a file
        if (onlyformat.size() && formatname != onlyformat)
            continue;
        std::string filename
            = Strutil::fmt::format("imageinout_test_thumb-{}.{}", formatname,
                                   Strutil::splitsv(fmtexts[1], ",")[0]);
        auto out = ImageOutput::create(filename);
        if (!out) {
            (void)OIIO::geterror();
            continue;
        }
        if (out->supports("thumbnail"))
            continue;

        // Write an image whose spec claims a thumbnail it doesn't have - the lie.
        ImageBuf buf   = make_test_image(formatname);
        ImageSpec spec = buf.spec();
        spec.attribute("thumbnail_width", 16);
        spec.attribute("thumbnail_height", 12);
        spec.attribute("thumbnail_nchannels", 3);
        std::string errmsg;
        if (!checked_write(out.get(), filename, spec, spec.format,
                           buf.localpixels_as_writable_byte_image_span(),
                           false /*do_asserts*/, &errmsg))
            continue;  // can't write this image at all - not our problem

        auto in = ImageInput::open(filename);
        OIIO_CHECK_ASSERT(in && "could not reopen the file we just wrote");
        if (in) {
            std::cout << "    " << formatname << "\n";
            const ImageSpec& s(in->spec());
            OIIO_CHECK_EQUAL(s.get_int_attribute("thumbnail_width"), 0);
            OIIO_CHECK_EQUAL(s.get_int_attribute("thumbnail_height"), 0);
            OIIO_CHECK_EQUAL(s.get_int_attribute("thumbnail_nchannels"), 0);
        } else {
            (void)OIIO::geterror();
        }
        if (!nodelete)
            Filesystem::remove(filename);
    }
    std::cout << "\n";
}



// JPEG XL encodes and writes the whole file in close(), so close() must
// report a failed write or encode.
void
test_jxl_close_write_error()
{
    if (!is_imageio_format_name("jpegxl")
        || (onlyformat.size() && onlyformat != "jpegxl"))
        return;
    print("Testing that jpegxl close() reports write and encode errors\n");
    // An output proxy that can't write anything, like a full disk.
    struct IOFailWrite final : public Filesystem::IOVecOutput {
        size_t write(const void*, size_t) override { return 0; }
    } proxy;
    ImageBuf buf = make_test_image("jpegxl");
    std::string errmsg;
    bool ok = checked_write(nullptr, "fail.jxl", buf.spec(), buf.spec().format,
                            buf.localpixels_as_byte_image_span(),
                            /*do_asserts=*/false, &errmsg, &proxy);
    print("    {}\n", errmsg);
    OIIO_CHECK_ASSERT(!ok && errmsg.size());

    // libjxl can't parse this ICC profile, which leaves the encoder with an
    // invalid color encoding, so JxlEncoderProcessOutput fails.
    ImageSpec spec                = buf.spec();
    const unsigned char junk[128] = {};
    spec.attribute("ICCProfile", TypeDesc(TypeDesc::UINT8, 128), junk);
    Filesystem::IOVecOutput memproxy;
    ok = checked_write(nullptr, "fail.jxl", spec, spec.format,
                       buf.localpixels_as_byte_image_span(),
                       /*do_asserts=*/false, &errmsg, &memproxy);
    print("    {}\n", errmsg);
    OIIO_CHECK_ASSERT(!ok
                      && Strutil::contains(errmsg, "JxlEncoderProcessOutput"));

    // close() must report, not encode, when fewer pixels were written than
    // the spec declares: it hands libjxl the whole image either way, so an
    // empty buffer aborts libjxl 0.10.1 and a partial one is read past its
    // end. ~JxlOutput() calls close(), so abandoning the writer must also be
    // survivable.
    const ImageSpec& spec2 = buf.spec();
    auto open_short        = [&](Filesystem::IOProxy* p) {
        auto out = ImageOutput::create("short.jxl", p);
        OIIO_CHECK_ASSERT(out && out->open("short.jxl", spec2));
        return out;
    };
    Filesystem::IOVecOutput emptyproxy;
    if (auto out = open_short(&emptyproxy)) {
        OIIO_CHECK_ASSERT(!out->close());
        errmsg = out->geterror();
        print("    {}\n", errmsg);
        OIIO_CHECK_ASSERT(errmsg.size());
    }
    Filesystem::IOVecOutput abandonproxy;
    open_short(&abandonproxy);  // destroyed without close(): must not crash
    Filesystem::IOVecOutput partialproxy;
    if (auto out = open_short(&partialproxy)) {
        int yhalf = spec2.height / 2;
        auto half = image_span<const float>((const float*)buf.localpixels(),
                                            spec2.nchannels, spec2.width,
                                            yhalf);
        OIIO_CHECK_ASSERT(out->write_scanlines(0, yhalf, spec2.format,
                                               as_image_span_bytes(half)));
        OIIO_CHECK_ASSERT(!out->close());
        errmsg = out->geterror();
        print("    {}\n", errmsg);
        OIIO_CHECK_ASSERT(errmsg.size());
    }

    // The same goes for a reused ImageOutput: after one whole file, a next
    // file left unwritten or half written must fail too, and must not come
    // out holding the previous file's image.
    if (auto out = ImageOutput::create("reuse.jxl")) {
        for (int rows : { 0, spec2.height / 2 }) {
            Filesystem::IOVecOutput wholeproxy, nextproxy;
            out->set_ioproxy(&wholeproxy);
            OIIO_CHECK_ASSERT(
                checked_write(out.get(), "reuse.jxl", spec2, spec2.format,
                              buf.localpixels_as_byte_image_span()));
            out->set_ioproxy(&nextproxy);
            OIIO_CHECK_ASSERT(out->open("reuse.jxl", spec2));
            if (rows) {
                auto part
                    = image_span<const float>((const float*)buf.localpixels(),
                                              spec2.nchannels, spec2.width,
                                              rows);
                OIIO_CHECK_ASSERT(
                    out->write_scanlines(0, rows, spec2.format,
                                         as_image_span_bytes(part)));
            }
            OIIO_CHECK_ASSERT(!out->close());
            errmsg = out->geterror();
            print("    {}\n", errmsg);
            OIIO_CHECK_ASSERT(errmsg.size() && nextproxy.buffer().empty());
        }
    }
}



// A non-file IOProxy makes the JPEG writer compress to memory and copy the
// result to the proxy in close().
void
test_jpeg_proxy_write_errors()
{
    if (!is_imageio_format_name("jpeg")
        || (onlyformat.size() && onlyformat != "jpeg"))
        return;
    print("Testing jpeg IOProxy write errors\n");
    ImageBuf buf = make_test_image("jpeg");
    std::string errmsg;

    struct IOFailWrite final : public Filesystem::IOVecOutput {
        size_t write(const void*, size_t) override { return 0; }
    } failproxy;
    bool ok = checked_write(nullptr, "fail.jpg", buf.spec(), buf.spec().format,
                            buf.localpixels_as_byte_image_span(),
                            /*do_asserts=*/false, &errmsg, &failproxy);
    print("    {}\n", errmsg);
    OIIO_CHECK_ASSERT(!ok && errmsg.size());

    // A large valid comment grows libjpeg's memory buffer before the
    // oversized marker fails open(); cleanup must free the grown buffer, and
    // the writer must still be usable afterwards.
    ImageSpec spec = buf.spec();
    spec.attribute("ImageDescription", std::string(60000, 'x'));
    spec.attribute("jpeg:com_attributes", 1);
    spec.attribute("Foo", std::string(70000, 'y'));
    if (auto out = ImageOutput::create("big.jpg")) {
        Filesystem::IOVecOutput bigproxy, goodproxy;
        out->set_ioproxy(&bigproxy);
        OIIO_CHECK_ASSERT(!out->open("big.jpg", spec));
        errmsg = out->geterror();
        print("    {}\n", errmsg);
        OIIO_CHECK_ASSERT(Strutil::contains(errmsg, "exceeds 65533 bytes"));
        out->set_ioproxy(&goodproxy);
        OIIO_CHECK_ASSERT(checked_write(out.get(), "good.jpg", buf.spec(),
                                        buf.spec().format,
                                        buf.localpixels_as_byte_image_span()));
        OIIO_CHECK_ASSERT(goodproxy.buffer().size());
    }
}



// This tests a particular troublesome case where we got the logic wrong.
// Read 1-channel float exr into 4-channel uint8 buffer with 4-byte xstride.
// The correct behavior is to translate the one channel from float to uint8
// and put it in channel 0, leaving channels 1-3 untouched. The bug was that
// because the buffer stride and native stride were both 4 bytes, it was
// incorrectly doing a straight data copy.
void
test_read_tricky_sizes()
{
    // Make 4x4 1-channel float source image, value 0.5, write it.
    char srcfilename[] = "tmp_f1.exr";
    ImageSpec fsize1(4, 4, 1, TypeFloat);
    ImageBuf src(fsize1);
    ImageBufAlgo::fill(src, 0.5f);
    src.write(srcfilename);

    // Make a 4x4 4-channel uint8 buffer, initialize with 0
    unsigned char buf[4][4][4];
    memset(buf, 0, 4 * 4 * 4);

    // Read in, make sure it's right, several different ways
    {
        auto imgin = ImageInput::open(srcfilename);
        OIIO_ASSERT(imgin);
        bool ok = imgin->read_image(0, 0, 0, 4, TypeUInt8, buf,
                                    4 /* xstride */);
        OIIO_ASSERT(ok);
        OIIO_CHECK_EQUAL(int(buf[0][0][0]), 128);
        OIIO_CHECK_EQUAL(int(buf[0][0][1]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][2]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][3]), 0);
    }
    {
        memset(buf, 0, 4 * 4 * 4);
        auto imgin = ImageInput::open(srcfilename);
        bool ok    = imgin->read_scanlines(0, 0, 0, 4, 0, 0, 4, TypeUInt8, buf,
                                           /*xstride=*/4);
        OIIO_ASSERT(ok);
        OIIO_CHECK_EQUAL(int(buf[0][0][0]), 128);
        OIIO_CHECK_EQUAL(int(buf[0][0][1]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][2]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][3]), 0);
    }
    {
        memset(buf, 0, 4 * 4 * 4);
        auto imgin = ImageInput::open(srcfilename);
        OIIO_ASSERT(imgin);
        bool ok = true;
        for (int y = 0; y < 4; ++y)
            ok &= imgin->read_scanline(y, 0, TypeUInt8, buf, /*xstride=*/4);
        OIIO_ASSERT(ok);
        OIIO_CHECK_EQUAL(int(buf[0][0][0]), 128);
        OIIO_CHECK_EQUAL(int(buf[0][0][1]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][2]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][3]), 0);
    }
    // And repeat for tiled
    src.set_write_tiles(2, 2);
    src.write(srcfilename);
    {
        memset(buf, 0, 4 * 4 * 4);
        auto imgin = ImageInput::open(srcfilename);
        OIIO_ASSERT(imgin);
        bool ok = imgin->read_image(0, 0, 0, 4, TypeUInt8, buf,
                                    4 /* xstride */);
        OIIO_ASSERT(ok);
        OIIO_CHECK_EQUAL(int(buf[0][0][0]), 128);
        OIIO_CHECK_EQUAL(int(buf[0][0][1]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][2]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][3]), 0);
    }
    {
        memset(buf, 0, 4 * 4 * 4);
        auto imgin = ImageInput::open(srcfilename);
        OIIO_ASSERT(imgin);
        bool ok = imgin->read_tiles(0, 0, 0, 4, 0, 4, 0, 1, 0, 4, TypeUInt8,
                                    buf,
                                    /*xstride=*/4);
        OIIO_ASSERT(ok);
        OIIO_CHECK_EQUAL(int(buf[0][0][0]), 128);
        OIIO_CHECK_EQUAL(int(buf[0][0][1]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][2]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][3]), 0);
    }
    {
        memset(buf, 0, 4 * 4 * 4);
        auto imgin = ImageInput::open(srcfilename);
        OIIO_ASSERT(imgin);
        bool ok = imgin->read_tile(0, 0, 0, TypeUInt8, buf, /*xstride=*/4);
        OIIO_CHECK_EQUAL(int(buf[0][0][0]), 128);
        OIIO_ASSERT(ok);
        OIIO_CHECK_EQUAL(int(buf[0][0][1]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][2]), 0);
        OIIO_CHECK_EQUAL(int(buf[0][0][3]), 0);
    }

    // Clean up
    Filesystem::remove(srcfilename);
}



// In-memory 2-channel uint8 reader whose data window ends exactly at
// INT_MAX, to exercise the generic read_scanlines/read_tiles loops near the
// int limit. Requests outside the data window are counted as bad.
class LimitInput final : public ImageInput {
public:
    LimitInput(bool tiled) : m_tiled(tiled) {}
    const char* format_name() const override { return "limit"; }
    int supports(string_view feature) const override
    {
        return feature == "origin";
    }
    bool open(const std::string& /*name*/, ImageSpec& newspec) override
    {
        m_spec = ImageSpec(3, 3, 2, TypeUInt8);
        if (m_tiled)
            m_spec.tile_width = m_spec.tile_height = 2;
        m_spec.x = std::numeric_limits<int>::max() - m_spec.width;
        m_spec.y = std::numeric_limits<int>::max() - m_spec.height;
        newspec  = m_spec;
        return check_open(m_spec);
    }
    bool close() override { return true; }
    bool read_native_scanline(int /*subimage*/, int /*miplevel*/, int y,
                              int /*z*/, void* data) override
    {
        if (y < m_spec.y || y - m_spec.y >= m_spec.height) {
            ++nbad;
            return false;
        }
        auto p = (unsigned char*)data;
        for (int x = 0; x < m_spec.width; ++x)
            for (int c = 0; c < 2; ++c)
                *p++ = value(x, y - m_spec.y, c);
        return true;
    }
    bool read_native_tile(int /*subimage*/, int /*miplevel*/, int x, int y,
                          int /*z*/, void* data) override
    {
        if (x < m_spec.x || x - m_spec.x >= m_spec.width || y < m_spec.y
            || y - m_spec.y >= m_spec.height) {
            ++nbad;
            return false;
        }
        auto p = (unsigned char*)data;
        for (int j = 0; j < m_spec.tile_height; ++j)
            for (int i = 0; i < m_spec.tile_width; ++i)
                for (int c = 0; c < 2; ++c)
                    *p++ = value(x - m_spec.x + i, y - m_spec.y + j, c);
        return true;
    }
    static unsigned char value(int xo, int yo, int c)
    {
        return (unsigned char)(1 + xo + 4 * yo + 16 * c);
    }
    int nbad = 0;

private:
    bool m_tiled;
};



void
test_read_near_int_limit()
{
    print("Testing reads of a data window ending at INT_MAX\n");
    for (bool tiled : { false, true }) {
        LimitInput in(tiled);
        ImageSpec spec;
        OIIO_ASSERT(in.open("limit", spec));
        const int w = spec.width, h = spec.height;
        // Native, converted, and channel subset reads
        std::vector<unsigned char> u8(w * h * 2), sub(w * h);
        std::vector<float> f(w * h * 2);
        OIIO_CHECK_ASSERT(in.read_image(0, 0, 0, 2, TypeUInt8, u8.data()));
        OIIO_CHECK_ASSERT(in.read_image(0, 0, 0, 2, TypeFloat, f.data()));
        OIIO_CHECK_ASSERT(in.read_image(0, 0, 1, 2, TypeUInt8, sub.data()));
        // A scanline range starting before the data window must fail
        // cleanly rather than overflow computing its length.
        // Same for the image_span overloads, and for tile ranges.
        const int imin = std::numeric_limits<int>::min();
        image_span<std::byte> fspan(reinterpret_cast<std::byte*>(f.data()), 2,
                                    w, h, 1, sizeof(float));
        OIIO_CHECK_ASSERT(!in.read_scanlines(0, 0, imin, spec.y + h, 0, 0, 2,
                                             TypeFloat, f.data()));
        OIIO_CHECK_ASSERT(
            !in.read_scanlines(0, 0, imin, spec.y + h, 0, 2, TypeFloat, fspan));
        OIIO_CHECK_ASSERT(!in.read_tiles(0, 0, imin, spec.x + w, spec.y,
                                         spec.y + h, 0, 1, 0, 2, TypeFloat,
                                         fspan));
        OIIO_CHECK_ASSERT(!in.read_tiles(0, 0, imin, spec.x + w, spec.y,
                                         spec.y + h, 0, 1, 0, 2, TypeFloat,
                                         f.data()));
        (void)in.geterror();
        if (tiled) {
            // Base class read_native_tiles with a partial edge tile
            std::vector<unsigned char> nt(w * h * 2, 0), ntsub(w * h, 0);
            OIIO_CHECK_ASSERT(in.read_native_tiles(0, 0, spec.x, spec.x + w,
                                                   spec.y, spec.y + h, 0, 1,
                                                   nt.data()));
            OIIO_CHECK_ASSERT(in.read_native_tiles(0, 0, spec.x, spec.x + w,
                                                   spec.y, spec.y + h, 0, 1, 1,
                                                   2, ntsub.data()));
            OIIO_CHECK_ASSERT(nt == u8);
            OIIO_CHECK_ASSERT(ntsub == sub);
        }
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                for (int c = 0; c < 2; ++c) {
                    int i = (y * w + x) * 2 + c;
                    OIIO_CHECK_EQUAL(u8[i], LimitInput::value(x, y, c));
                    OIIO_CHECK_EQUAL_THRESH(f[i],
                                            LimitInput::value(x, y, c) / 255.0f,
                                            1.0e-6f);
                }
        for (int i = 0; i < w * h; ++i)
            OIIO_CHECK_EQUAL(sub[i], u8[i * 2 + 1]);
        OIIO_CHECK_EQUAL(in.nbad, 0);
    }
}



void
benchmark_tile_sizes(string_view extension, TypeDesc datatype,
                     int tilestart = 4)
{
    const int test_res = 4096;
    std::vector<int> tile_sizes;
    for (int ts = tilestart; ts <= test_res / 2; ts *= 2)
        tile_sizes.push_back(ts);
    ImageSpec test_image_spec(4096, 2048, 4, datatype);
    ImageBuf buf(test_image_spec);
    static float colors[4][4] = { { 0.1f, 0.1f, 0.1f, 1.0f },
                                  { 1.0f, 0.0f, 0.0f, 1.0f },
                                  { 0.0f, 1.0f, 0.0f, 1.0f },
                                  { 0.0f, 0.0f, 1.0f, 1.0f } };
    // ImageBufAlgo::fill(buf, make_cspan(colors[1], 4));
    ImageBufAlgo::fill(buf, colors[0], colors[1], colors[2], colors[3]);
    buf.write(Strutil::format("test.{}", extension));

    Benchmarker bench;
    bench.units(Benchmarker::Unit::ms);
    bench.trials(ntrials);
    bench.iterations(iterations);
    print("\nBenchmarking write/read for {} under different tile sizes\n",
          extension);

    // Write a scanline file
    auto scanline_filename = Strutil::format("test_scanline.{}", extension);
    bench(Strutil::format("  write {} scanline ", extension), [&]() {
        checked_write(nullptr, scanline_filename, test_image_spec, datatype,
                      buf.localpixels_as_byte_image_span());
    });

    // Write tiled files of different sizes
    for (auto ts : tile_sizes) {
        test_image_spec.tile_width  = ts;
        test_image_spec.tile_height = ts;
        test_image_spec.tile_depth  = ts ? 1 : 0;
        auto filename = Strutil::format("test_tile_{:04}.{}", ts, extension);
        bench(Strutil::format("  write {} tile {}", extension, ts), [&]() {
            checked_write(nullptr, filename, test_image_spec, datatype,
                          buf.localpixels_as_byte_image_span());
        });
    }

    // read the scanline file (and delete it when we're done)
    std::vector<unsigned char> readbuffer(test_image_spec.image_bytes());
    bench(Strutil::format("  read {} scanline ", extension), [&]() {
        checked_read(nullptr, scanline_filename, readbuffer, datatype);
    });
    Filesystem::remove(scanline_filename);

    // read the tiled files of different sizes (and delete when done)
    for (auto ts : tile_sizes) {
        auto filename = Strutil::format("test_tile_{:04}.{}", ts, extension);
        bench(Strutil::format("  read {} tile {}", extension, ts),
              [&]() { checked_read(nullptr, filename, readbuffer, datatype); });
        Filesystem::remove(filename);
    }
}



// Exercise the image_span ImageInput/ImageOutput methods on images whose
// data window origin is not (0,0), for both scanline and tiled files.
static void
test_span_nonzero_origin()
{
    print("\ntesting image_span I/O with nonzero data window origin\n");
    const int W = 40, H = 24, NC = 3, X0 = 7, Y0 = 11;
    for (int tiled = 0; tiled < 2; ++tiled) {
        ImageSpec spec(W, H, NC, TypeFloat);
        spec.x           = X0;
        spec.y           = Y0;
        spec.full_x      = 0;
        spec.full_y      = 0;
        spec.full_width  = W + 2 * X0;
        spec.full_height = H + 2 * Y0;
        if (tiled) {
            spec.tile_width  = 16;
            spec.tile_height = 8;
            spec.tile_depth  = 1;
        }
        std::vector<float> pixels(size_t(W) * H * NC);
        for (size_t i = 0; i < pixels.size(); ++i)
            pixels[i] = float(i);
        std::string filename = tiled ? "span_origin_tiled.exr"
                                     : "span_origin_scan.exr";
        {
            auto out = ImageOutput::create(filename);
            OIIO_CHECK_ASSERT(out);
            OIIO_CHECK_ASSERT(out->open(filename, spec));
            image_span<const std::byte> ispan(
                reinterpret_cast<const std::byte*>(pixels.data()), NC, W, H, 1,
                sizeof(float));
            if (!tiled) {
                // Write two ranges to exercise write_scanlines bounds check
                OIIO_CHECK_ASSERT(
                    out->write_scanlines(Y0, Y0 + 10, TypeFloat,
                                         ispan.subspan(0, W, 0, 10)));
                OIIO_CHECK_ASSERT(
                    out->write_scanlines(Y0 + 10, Y0 + H, TypeFloat,
                                         ispan.subspan(0, W, 10, H)));
            } else {
                OIIO_CHECK_ASSERT(out->write_image(TypeFloat, ispan));
            }
            OIIO_CHECK_ASSERT(out->close());
        }
        auto in = ImageInput::open(filename);
        OIIO_CHECK_ASSERT(in);
        if (!in)
            continue;
        OIIO_CHECK_EQUAL(in->spec().x, X0);
        OIIO_CHECK_EQUAL(in->spec().y, Y0);

        // Whole-image span read
        std::vector<float> rb(pixels.size(), -1.0f);
        image_span<std::byte> rspan(reinterpret_cast<std::byte*>(rb.data()), NC,
                                    W, H, 1, sizeof(float));
        OIIO_CHECK_ASSERT(in->read_image(0, 0, 0, NC, TypeFloat, rspan));
        OIIO_CHECK_ASSERT(rb == pixels);

        if (!tiled) {
            // Partial scanline range span read
            std::vector<float> sb(size_t(W) * 5 * NC, -1.0f);
            image_span<std::byte> sspan(reinterpret_cast<std::byte*>(sb.data()),
                                        NC, W, 5, 1, sizeof(float));
            OIIO_CHECK_ASSERT(in->read_scanlines(0, 0, Y0 + 3, Y0 + 8, 0, NC,
                                                 TypeFloat, sspan));
            OIIO_CHECK_ASSERT(std::equal(sb.begin(), sb.end(),
                                         pixels.begin() + size_t(3) * W * NC));
        } else {
            // Non-square tile range span read (x range != y range)
            std::vector<float> tb(size_t(16) * 8 * NC, -1.0f);
            image_span<std::byte> tspan(reinterpret_cast<std::byte*>(tb.data()),
                                        NC, 16, 8, 1, sizeof(float));
            OIIO_CHECK_ASSERT(in->read_tiles(0, 0, X0 + 16, X0 + 32, Y0 + 8,
                                             Y0 + 16, 0, 1, 0, NC, TypeFloat,
                                             tspan));
            bool match = true;
            for (int y = 0; y < 8; ++y)
                for (int x = 0; x < 16; ++x)
                    for (int c = 0; c < NC; ++c)
                        match &= tb[(y * 16 + x) * NC + c]
                                 == pixels[((8 + y) * W + 16 + x) * NC + c];
            OIIO_CHECK_ASSERT(match);
        }
        in->close();
        if (!nodelete)
            Filesystem::remove(filename);
    }
}



// Reads of a TIFF with unassociated alpha must premultiply each value
// exactly once: for channel subsets that include alpha, and for tiled
// images whose size is not a multiple of the tile size.
static void
test_tiff_unassoc_reads()
{
    std::cout << "Testing TIFF unassociated alpha reads\n";
    const int W = 16, NC = 4;
    const float pixel[NC] = { 0.5f, 0.25f, 0.75f, 0.5f };
    for (bool tiled : { false, true }) {
        for (int H : { 16, 4 }) {
            std::string filename = Strutil::format("unassoc_{}_{}.tif",
                                                   tiled ? "tiled" : "scan", H);
            ImageSpec spec(W, H, NC, TypeFloat);
            spec.attribute("oiio:UnassociatedAlpha", 1);
            if (tiled) {
                spec.tile_width  = 16;
                spec.tile_height = 16;
            }
            std::vector<float> pixels(size_t(W) * H * NC);
            for (size_t i = 0; i < pixels.size(); ++i)
                pixels[i] = pixel[i % NC];
            {
                auto out = ImageOutput::create(filename);
                OIIO_CHECK_ASSERT(out && out->open(filename, spec));
                OIIO_CHECK_ASSERT(out->write_image(TypeFloat, pixels.data()));
                OIIO_CHECK_ASSERT(out->close());
            }
            auto in = ImageInput::open(filename);
            OIIO_CHECK_ASSERT(in);
            if (!in)
                continue;
            // Read all channels, and just B and A
            for (int chbegin : { 0, 2 }) {
                int nch = NC - chbegin;
                std::vector<float> buf(size_t(W) * H * nch, -1.0f);
                bool ok = tiled
                              ? in->read_tiles(0, 0, 0, W, 0, H, 0, 1, chbegin,
                                               NC, TypeFloat, buf.data())
                              : in->read_scanlines(0, 0, 0, H, 0, chbegin, NC,
                                                   TypeFloat, buf.data());
                OIIO_CHECK_ASSERT(ok);
                bool match = true;
                for (size_t i = 0; i < buf.size(); ++i) {
                    int c = chbegin + int(i % nch);
                    match &= buf[i]
                             == (c == 3 ? pixel[3] : pixel[c] * pixel[3]);
                }
                OIIO_CHECK_ASSERT(match);
            }
            in->close();
            if (!nodelete)
                Filesystem::remove(filename);
        }
    }
}



// A read of very many tiles at once, where the tiles are also much taller
// than the image, so that they hold far more pixels than the range being
// read. The in-memory TIFF is W x 3 with 1 x 4096 deflate tiles whose
// entries all point at one of a few stored (uncompressed) deflate streams.
static void
test_tiff_many_tiles()
{
    if (onlyformat.size() && onlyformat != "tiff")
        return;
    std::cout << "Testing TIFF read of many tiles at once\n";
    using Bytes      = std::vector<unsigned char>;
    const uint32_t W = 1 << 20, H = 3, TH = 4096, nblobs = 7;
    auto put = [](Bytes& b, uint32_t x, int nbytes) {
        for (int i = 0; i < nbytes; ++i)
            b.push_back((unsigned char)(x >> (8 * i)));
    };
    Bytes file = { 'I', 'I', 42, 0, 0, 0, 0, 0 };
    std::vector<uint32_t> blob_offset, blob_size;
    for (uint32_t k = 0; k < nblobs; ++k) {
        Bytes tile(TH, 0);
        for (uint32_t y = 0; y < H; ++y)
            tile[y] = (unsigned char)(1 + k * H + y);
        blob_offset.push_back(uint32_t(file.size()));
        put(file, 0x0178, 2);  // zlib header
        uint32_t a = 1, b = 0;
        for (uint32_t pos = 0; pos < TH;) {
            uint32_t n = std::min(TH - pos, 65535u);
            put(file, pos + n == TH, 1);  // final block?
            put(file, n, 2);
            put(file, ~n, 2);
            file.insert(file.end(), &tile[pos], &tile[pos] + n);
            pos += n;
        }
        for (unsigned char c : tile) {
            a = (a + c) % 65521;
            b = (b + a) % 65521;
        }
        for (uint32_t v : { b >> 8, b, a >> 8, a })  // big endian adler32
            put(file, v & 0xff, 1);
        blob_size.push_back(uint32_t(file.size()) - blob_offset.back());
    }
    file.resize((file.size() + 1) & ~size_t(1));
    uint32_t offsets = uint32_t(file.size());
    for (uint32_t i = 0; i < W; ++i)
        put(file, blob_offset[i % nblobs], 4);
    uint32_t sizes = uint32_t(file.size());
    for (uint32_t i = 0; i < W; ++i)
        put(file, blob_size[i % nblobs], 4);
    uint32_t ifd = uint32_t(file.size());
    for (int i = 0; i < 4; ++i)
        file[4 + i] = (unsigned char)(ifd >> (8 * i));
    const uint32_t SHORT = 3, LONG = 4;
    const uint32_t tags[][4] = {
        { 256, LONG, 1, W },        // ImageWidth
        { 257, LONG, 1, H },        // ImageLength
        { 258, SHORT, 1, 8 },       // BitsPerSample
        { 259, SHORT, 1, 8 },       // Compression: deflate
        { 262, SHORT, 1, 1 },       // Photometric: MinIsBlack
        { 277, SHORT, 1, 1 },       // SamplesPerPixel
        { 284, SHORT, 1, 1 },       // PlanarConfig: contig
        { 317, SHORT, 1, 2 },       // Predictor: horizontal
        { 322, LONG, 1, 1 },        // TileWidth
        { 323, LONG, 1, TH },       // TileLength
        { 324, LONG, W, offsets },  // TileOffsets
        { 325, LONG, W, sizes },    // TileByteCounts
    };
    put(file, uint32_t(std::size(tags)), 2);
    for (auto& t : tags) {
        put(file, t[0], 2);
        put(file, t[1], 2);
        put(file, t[2], 4);
        put(file, t[3], 4);
    }
    put(file, 0, 4);

    Filesystem::IOMemReader inproxy(file);
    auto in = ImageInput::open("mem.tif", nullptr, &inproxy);
    OIIO_CHECK_ASSERT(in);
    if (!in)
        return;
    const ImageSpec& spec = in->spec();
    OIIO_CHECK_EQUAL(spec.width, int(W));
    OIIO_CHECK_EQUAL(spec.height, int(H));
    OIIO_CHECK_EQUAL(spec.tile_height, int(TH));
    Bytes buf(size_t(W) * H, 0);
    // The reader only decodes tiles in parallel if it may use threads and
    // there is a thread pool.
    in->threads(0);
    int threads = OIIO::get_int_attribute("threads");
    OIIO::attribute("threads", 4);
    OIIO_CHECK_ASSERT(
        in->read_native_tiles(0, 0, 0, W, 0, H, 0, 1, buf.data()));
    OIIO::attribute("threads", threads);
    bool match = true;
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < W; ++x)
            match &= buf[size_t(y) * W + x] == 1 + (x % nblobs) * H + y;
    OIIO_CHECK_ASSERT(match);
}



// While a multi-tile or multi-strip read waits for the thread pool, the
// calling thread may run other queued tasks, including a read of another
// subimage of the same file. That must not disturb either read. The
// subimages differ in size, tile size and pixel values, and the first has
// more tiles than are decoded at once.
static void
test_tiff_read_during_read(bool tiled)
{
    if (onlyformat.size() && onlyformat != "tiff")
        return;
    print("Testing TIFF read of a file from within a read of it ({})\n",
          tiled ? "tiles" : "strips");
    const int res[2] = { 1040, 520 }, tilesize[2] = { 16, 64 };
    std::vector<unsigned char> pixels[2], file;
    {
        Filesystem::IOVecOutput outproxy(file);
        ImageSpec specs[2];
        for (int s = 0; s < 2; ++s) {
            specs[s] = ImageSpec(res[s], res[s], 1, TypeUInt8);
            if (tiled)
                specs[s].tile_width = specs[s].tile_height = tilesize[s];
            specs[s].attribute("compression", "zip");
            pixels[s].resize(specs[s].image_bytes());
            for (size_t i = 0; i < pixels[s].size(); ++i)
                pixels[s][i] = (unsigned char)(s * 100 + i % 97);
        }
        auto out = ImageOutput::create("tiff", &outproxy);
        OIIO_CHECK_ASSERT(out && out->open("mem.tif", 2, specs));
        for (int s = 0; out && s < 2; ++s) {
            if (s)
                OIIO_CHECK_ASSERT(out->open("mem.tif", specs[s],
                                            ImageOutput::AppendSubimage));
            OIIO_CHECK_ASSERT(out->write_image(TypeUInt8, pixels[s].data()));
        }
        OIIO_CHECK_ASSERT(out && out->close());
    }

    int threads = OIIO::get_int_attribute("threads");
    OIIO::attribute("threads", 4);
    thread_pool* pool = default_thread_pool();
    Filesystem::IOMemReader inproxy(file);
    auto in = ImageInput::open("mem.tif", nullptr, &inproxy);
    OIIO_CHECK_ASSERT(in);
    if (in) {
        std::vector<unsigned char> buf[2];
        bool ok[2] = { false, false };
        auto read  = [&](int s) {
            buf[s].resize(pixels[s].size());
            ok[s] = tiled ? in->read_native_tiles(s, 0, 0, res[s], 0, res[s], 0,
                                                  1, buf[s].data())
                          : in->read_native_scanlines(s, 0, 0, res[s], 0,
                                                      buf[s].data());
        };
        // Keep every pool thread busy, so that the read of subimage 1 stays
        // queued until this thread runs it while reading subimage 0.
        std::atomic<int> nblocked(0);
        std::atomic<bool> release(false);
        task_set tasks(pool);
        const int nworkers = pool->size();
        for (int i = 0; i < nworkers; ++i)
            tasks.push(pool->push([&](int) {
                ++nblocked;
                while (!release)
                    Sysutil::usleep(1000);
            }));
        while (nblocked < nworkers)
            Sysutil::usleep(1000);
        tasks.push(pool->push([&](int) { read(1); }));
        read(0);
        release = true;
        tasks.wait();
        for (int s = 0; s < 2; ++s) {
            OIIO_CHECK_ASSERT(ok[s]);
            OIIO_CHECK_ASSERT(buf[s] == pixels[s]);
        }
    }
    OIIO::attribute("threads", threads);
}



// Explicit-subimage reads must use the requested MIP level's dimensions even
// if the ImageInput is currently positioned on a different one. DDS uses the
// base class read_native_scanlines loop.
static void
test_read_other_miplevel()
{
    if (!is_imageio_format_name("dds")
        || (onlyformat.size() && onlyformat != "dds"))
        return;
    std::cout << "Testing scanline reads of a non-current MIP level\n";
    // 64x64 8-bit luminance DDS with a full MIP chain
    const uint32_t W = 64, nmips = 7;
    std::vector<unsigned char> file = { 'D', 'D', 'S', ' ' };
    file.reserve(128);  // avoids a gcc 16 stringop-overflow false positive
    auto put32 = [&](uint32_t x) {
        for (int i = 0; i < 4; ++i)
            file.push_back((unsigned char)(x >> (8 * i)));
    };
    put32(124);                                              // header size
    put32(0x1 | 0x2 | 0x4 | 0x8 | 0x1000 | 0x20000);         // flags
    put32(W);                                                // height
    put32(W);                                                // width
    put32(W);                                                // pitch
    put32(0);                                                // depth
    put32(nmips);                                            // mipmaps
    file.resize(file.size() + 44, 0);                        // unused
    for (uint32_t v : { 32, 0x20000, 0, 8, 0xff, 0, 0, 0 })  // pixformat
        put32(v);
    for (uint32_t v : { 0x1000 | 0x8 | 0x400000, 0, 0, 0, 0 })  // caps
        put32(v);
    for (uint32_t m = 0, w = W; m < nmips; ++m, w = std::max(w / 2, 1u))
        file.resize(file.size() + w * w, (unsigned char)(m + 1));

    Filesystem::IOMemReader inproxy(file);
    auto in = ImageInput::open("mem.dds", nullptr, &inproxy);
    OIIO_CHECK_ASSERT(in);
    if (!in)
        return;
    const int mip  = 4;
    ImageSpec spec = in->spec_dimensions(0, mip);
    OIIO_CHECK_EQUAL(spec.width, int(W >> mip));
    std::vector<unsigned char> buf(spec.image_bytes(true));
    OIIO_CHECK_ASSERT(in->seek_subimage(0, 0));
    OIIO_CHECK_ASSERT(
        in->read_native_scanlines(0, mip, 0, spec.height, 0, buf.data()));
    bool match = std::all_of(buf.begin(), buf.end(),
                             [=](unsigned char v) { return v == mip + 1; });
    OIIO_CHECK_ASSERT(match);
}



// Build an in-memory RGB PSD with a constant-color composite and one RLE layer
// of a different width. Each RLE row starts with a PackBits no-op (0x80). The
// layer's sample values are x + 1, plus 1000 per channel.
static std::vector<unsigned char>
make_psd_rle_layer(uint32_t canvas_width, uint32_t layer_width, uint32_t depth)
{
    using Bytes = std::vector<unsigned char>;
    auto put    = [](Bytes& b, uint32_t x, int nbytes) {
        for (int i = nbytes - 1; i >= 0; --i)
            b.push_back((unsigned char)(x >> (8 * i)));
    };
    auto puts = [](Bytes& b, string_view s) {
        b.insert(b.end(), s.begin(), s.end());
    };
    auto append = [](Bytes& b, const Bytes& x) {
        b.insert(b.end(), x.begin(), x.end());
    };
    auto put_sample = [&](Bytes& b, uint32_t v) {
        if (depth == 32)
            put(b, bitcast<uint32_t, float>(float(v)), 4);
        else
            put(b, v, 2);
    };

    Bytes record, chandata;
    for (uint32_t v : { 0u, 0u, 1u, layer_width })  // top, left, bottom, right
        put(record, v, 4);
    put(record, 3, 2);
    for (uint32_t c = 0; c < 3; ++c) {
        Bytes row = { 0x80 };
        for (uint32_t x = 0; x < layer_width; ++x) {
            row.push_back((unsigned char)(depth / 8 - 1));  // literal run
            put_sample(row, 1000 * c + x + 1);
        }
        put(chandata, 1, 2);  // RLE
        put(chandata, uint32_t(row.size()), 2);
        append(chandata, row);
        put(record, c, 2);
        put(record, uint32_t(row.size()) + 4, 4);
    }
    puts(record, "8BIMnorm");
    put(record, 0xff000000, 4);  // opacity, clipping, flags, filler
    put(record, 12, 4);          // extra data length
    put(record, 0, 4);           // no mask
    put(record, 0, 4);           // no blending ranges
    put(record, 0, 4);           // empty name, padded

    Bytes layerinfo;
    put(layerinfo, 1, 2);  // layer count
    append(layerinfo, record);
    append(layerinfo, chandata);
    if (layerinfo.size() & 1)
        layerinfo.push_back(0);

    Bytes file;
    puts(file, "8BPS");
    put(file, 1, 2);
    put(file, 0, 4);  // reserved
    put(file, 0, 2);
    put(file, 3, 2);  // channels
    put(file, 1, 4);  // height
    put(file, canvas_width, 4);
    put(file, depth, 2);
    put(file, 3, 2);  // RGB
    put(file, 0, 4);  // no color mode data
    put(file, 0, 4);  // no image resources
    put(file, uint32_t(layerinfo.size()) + 8, 4);
    put(file, uint32_t(layerinfo.size()), 4);
    append(file, layerinfo);
    put(file, 0, 4);  // no global mask
    put(file, 0, 2);  // raw composite
    for (uint32_t i = 0; i < 3 * canvas_width; ++i)
        put_sample(file, 1);
    return file;
}



// read_native_scanline of a PSD layer must use that layer's width, even if
// the ImageInput is positioned on a subimage with a different width.
static void
test_psd_read_other_subimage()
{
    if (!is_imageio_format_name("psd")
        || (onlyformat.size() && onlyformat != "psd"))
        return;
    std::cout << "Testing PSD scanline reads of a non-current subimage\n";
    const std::pair<uint32_t, uint32_t> widths[] = { { 1000, 10 },
                                                     { 10, 1000 } };
    for (uint32_t depth : { 16, 32 }) {
        for (auto [canvas_width, layer_width] : widths) {
            auto file = make_psd_rle_layer(canvas_width, layer_width, depth);
            Filesystem::IOMemReader inproxy(file);
            auto in = ImageInput::open("mem.psd", nullptr, &inproxy);
            OIIO_CHECK_ASSERT(in);
            if (!in) {
                std::cout << "Error was: " << OIIO::geterror() << "\n";
                continue;
            }
            ImageSpec spec = in->spec(1, 0);
            OIIO_CHECK_EQUAL(spec.width, int(layer_width));
            OIIO_CHECK_EQUAL(spec.nchannels, 3);
            std::vector<unsigned char> buf(spec.scanline_bytes(true));
            OIIO_CHECK_ASSERT(in->seek_subimage(0, 0));
            bool ok = in->read_native_scanline(1, 0, 0, 0, buf.data());
            OIIO_CHECK_ASSERT(ok);
            if (!ok) {
                std::cout << "Error was: " << in->geterror() << "\n";
                continue;
            }
            bool match = true;
            for (uint32_t i = 0; i < layer_width * 3; ++i) {
                uint32_t expected = 1000 * (i % 3) + i / 3 + 1;
                if (depth == 32)
                    match &= ((const float*)buf.data())[i] == float(expected);
                else
                    match &= ((const uint16_t*)buf.data())[i] == expected;
            }
            OIIO_CHECK_ASSERT(match);
        }
    }
}



// The raw reader has no writer counterpart, so test_all_formats can't
// round-trip it through memory. Build a minimal uncompressed CFA DNG (the
// same layout as testsuite/raw/src/make_malformed_dng.py writes) and check
// that reading it through IOProxies matches reading it from disk. Reading
// pixels makes the reader reopen the image to unpack it, so this also
// checks that the reopen goes back through the caller's IOProxy.
static void
test_raw_ioproxy()
{
    if (!is_imageio_format_name("raw")
        || (onlyformat.size() && onlyformat != "raw"))
        return;
    std::cout << "Testing raw reads through an IOProxy\n";
    const uint32_t W = 32, H = 32;
    std::vector<unsigned char> file = { 'I', 'I', 42, 0, 8, 0, 0, 0 };
    auto put16                      = [&](uint32_t x) {
        file.push_back((unsigned char)(x & 0xff));
        file.push_back((unsigned char)(x >> 8));
    };
    auto put32 = [&](uint32_t x) {
        put16(x & 0xffff);
        put16(x >> 16);
    };
    const uint32_t nentries = 15;
    const uint32_t heap     = 8 + 2 + 12 * nentries + 4;
    const uint32_t make_off = heap, model_off = heap + 6;  // "OIIO\0" padded
    const uint32_t pixel_off = model_off + 8;              // "Testcam\0"
    // IFD entries: tag, type (1=BYTE 2=ASCII 3=SHORT 4=LONG), count, value
    const uint32_t entries[nentries][4] = {
        { 0x00fe, 4, 1, 0 },              // NewSubfileType
        { 0x0100, 4, 1, W },              // ImageWidth
        { 0x0101, 4, 1, H },              // ImageLength
        { 0x0102, 3, 1, 16 },             // BitsPerSample
        { 0x0103, 3, 1, 1 },              // Compression: none
        { 0x0106, 3, 1, 32803 },          // Photometric: CFA
        { 0x010f, 2, 5, make_off },       // Make
        { 0x0110, 2, 8, model_off },      // Model
        { 0x0111, 4, 1, pixel_off },      // StripOffsets
        { 0x0115, 3, 1, 1 },              // SamplesPerPixel
        { 0x0116, 4, 1, H },              // RowsPerStrip
        { 0x0117, 4, 1, W * H * 2 },      // StripByteCounts
        { 0x828d, 3, 2, 2 | (2 << 16) },  // CFARepeatPatternDim
        { 0x828e, 1, 4, 0x02010100 },     // CFAPattern: RGGB
        { 0xc612, 1, 4, 0x00000401 },     // DNGVersion 1.4
    };
    put16(nentries);
    for (auto& e : entries) {
        put16(e[0]);
        put16(e[1]);
        put32(e[2]);
        put32(e[3]);
    }
    put32(0);  // no next IFD
    // Make and Model, NUL-terminated and padded to an even length
    const char make[] = "OIIO\0", model[] = "Testcam";
    file.insert(file.end(), make, make + sizeof(make));
    file.insert(file.end(), model, model + sizeof(model));
    OIIO_ASSERT(file.size() == pixel_off);
    for (uint32_t y = 0; y < H; ++y)
        for (uint32_t x = 0; x < W; ++x)
            put16(((x * 4 + y * 7) % 256) << 6);

    // Demosaic none: compare the sensor data itself, not LibRaw's
    // processing of it.
    ImageSpec config;
    config["raw:Demosaic"] = "none";
    auto read_all = [&](ImageInput* in, std::vector<uint16_t>& pixels) {
        if (!in)
            return false;
        const ImageSpec& spec = in->spec();
        pixels.resize(spec.image_pixels() * spec.nchannels);
        return in->read_image(0, 0, 0, spec.nchannels, TypeUInt16,
                              pixels.data());
    };

    const std::string filename = "imageinout_test-raw.dng";
    Filesystem::write_binary_file(filename, file);
    std::vector<uint16_t> disk_pixels;
    auto disk_in = ImageInput::open(filename, &config);
    OIIO_CHECK_ASSERT(disk_in && read_all(disk_in.get(), disk_pixels));

    // valid_file by name has its own implementation
    auto raw_in = ImageInput::create("raw");
    OIIO_CHECK_ASSERT(raw_in && raw_in->valid_file(filename));
    OIIO_CHECK_FALSE(raw_in->valid_file("nonexistent.dng"));
    const std::string notraw = "imageinout_test-notraw.dng";
    Filesystem::write_text_file(notraw, "not a raw file");
    OIIO_CHECK_FALSE(raw_in->valid_file(notraw));
    Filesystem::remove(notraw);

    // Read through an in-memory proxy (handed to LibRaw as is), and through
    // a file proxy (whose contents the reader loads into memory). Use the
    // "oiio:ioproxy" attribute, since the config has other settings.
    Filesystem::IOMemReader memproxy(file);
    Filesystem::IOFile fileproxy(filename, Filesystem::IOProxy::Read);
    for (Filesystem::IOProxy* proxy : { (Filesystem::IOProxy*)&memproxy,
                                        (Filesystem::IOProxy*)&fileproxy }) {
        std::cout << "  " << proxy->proxytype() << " proxy\n";
        ImageSpec proxyconfig = config;
        proxyconfig.attribute("oiio:ioproxy", TypeDesc::PTR, &proxy);
        std::vector<uint16_t> proxy_pixels;
        auto in = ImageInput::open("proxy.dng", &proxyconfig);
        OIIO_CHECK_ASSERT(in && read_all(in.get(), proxy_pixels));
        if (!in || !disk_in) {
            std::cout << "Error was: " << OIIO::geterror() << "\n";
            continue;
        }
        // A DNG is also a TIFF: make sure the raw reader is the one that
        // read it, not a fallback to the TIFF reader.
        OIIO_CHECK_EQUAL(string_view(in->format_name()), "raw");
        OIIO_CHECK_EQUAL(in->spec().width, int(W));
        OIIO_CHECK_EQUAL(in->spec().height, int(H));
        OIIO_CHECK_ASSERT(proxy_pixels.size() && proxy_pixels == disk_pixels);
    }
    fileproxy.close();
    if (!nodelete)
        Filesystem::remove(filename);
}



// Test ImageInput::open() and ImageInput::create() when given both a non-null
// ImageSpec config and an IOProxy argument (issue #5762).
static void
test_open_config_ioproxy()
{
    OIIO::print("\nTesting ImageInput::open/create with config and IOProxy\n");
    constexpr int W = 8, H = 8;
    ImageSpec srcspec(W, H, 4, TypeUInt8);
    srcspec["oiio:UnassociatedAlpha"] = 1;
    std::vector<uint8_t> srcpixels(W * H * 4);
    for (size_t i = 0; i < W * H; ++i) {
        srcpixels[4 * i + 0] = 200;
        srcpixels[4 * i + 1] = 100;
        srcpixels[4 * i + 2] = 50;
        srcpixels[4 * i + 3] = 128;
    }

    ImageSpec config;
    config["oiio:UnassociatedAlpha"] = 1;

    auto verify_pixels = [&](ImageInput* in, string_view label) {
        OIIO_CHECK_ASSERT(in != nullptr);
        if (!in) {
            OIIO::print("  {} failed: {}\n", label, OIIO::geterror());
            return;
        }
        OIIO_CHECK_EQUAL(in->spec().width, W);
        OIIO_CHECK_EQUAL(in->spec().height, H);
        OIIO_CHECK_EQUAL(in->spec().nchannels, 4);
        OIIO_CHECK_EQUAL(in->spec().get_int_attribute("oiio:UnassociatedAlpha"),
                         1);
        std::vector<uint8_t> got(W * H * 4);
        OIIO_CHECK_ASSERT(in->read_image(0, 0, 0, 4, TypeUInt8, got.data()));
        OIIO_CHECK_ASSERT(got == srcpixels);
    };

    for (auto [fmt, ext] :
         { std::pair<string_view, string_view> { "png", "png" },
           std::pair<string_view, string_view> { "tiff", "tif" } }) {
        if (!is_imageio_format_name(fmt))
            continue;
        std::string memname = Strutil::concat("mem.", ext);

        std::vector<unsigned char> encoded;
        {
            Filesystem::IOVecOutput outproxy(encoded);
            auto out = ImageOutput::create(memname, &outproxy);
            OIIO_CHECK_ASSERT(out && out->open(memname, srcspec)
                              && out->write_image(TypeUInt8, srcpixels.data())
                              && out->close());
        }
        OIIO_CHECK_ASSERT(!encoded.empty());

        // 1. ImageInput::open() with matching extension, config, and ioproxy.
        {
            Filesystem::IOMemReader proxy(encoded);
            auto in = ImageInput::open(memname, &config, &proxy);
            verify_pixels(in.get(), Strutil::format("open({})", memname));
        }

        // 2. ImageInput::open() with mismatched extension (fallback loop).
        {
            Filesystem::IOMemReader proxy(encoded);
            auto in = ImageInput::open("mem.unknownext", &config, &proxy);
            verify_pixels(in.get(),
                          Strutil::format("open(mem.unknownext/{})", ext));
        }

        // 3. ImageInput::create(do_open=false) + open() with matching ext,
        //    mismatched ext, and bare format name.
        for (const std::string& name :
             { memname, std::string("mem.unknownext"), std::string(ext) }) {
            Filesystem::IOMemReader proxy(encoded);
            auto in = ImageInput::create(name, false, &config, &proxy);
            OIIO_CHECK_ASSERT(in != nullptr);
            if (in) {
                ImageSpec spec;
                bool ok = in->open(name, spec, config);
                OIIO_CHECK_ASSERT(ok);
                if (ok)
                    verify_pixels(in.get(),
                                  Strutil::format("create({})", name));
                else
                    OIIO::print("  create({})->open failed: {}\n", name,
                                in->geterror());
            }
        }

        // 4. Backward compatibility: ioproxy supplied via config attribute.
        {
            Filesystem::IOMemReader proxy(encoded);
            Filesystem::IOProxy* pptr = &proxy;
            ImageSpec proxyconfig     = config;
            proxyconfig.attribute("oiio:ioproxy", TypeDesc::PTR, &pptr);
            auto in = ImageInput::open(memname, &proxyconfig, nullptr);
            verify_pixels(in.get(),
                          Strutil::format("open-config-attr({})", memname));
        }
    }
}



int
main(int argc, char* argv[])
{
#if !defined(NDEBUG) || defined(OIIO_CI) || defined(OIIO_CODE_COVERAGE)
    // For the sake of test time, reduce the default number of benchmark
    // trials for DEBUG, CI, and code coverage builds. Explicit use of
    // --trials or --iterations will override this, since it comes before the
    // getargs() call.
    ntrials = 1;
#endif
#if !defined(NDEBUG)
    // For debug+CI combination runs, reduce to truly one iteration.
    if (Strutil::stoi(Sysutil::getenv("OpenImageIO_CI")) != 0)
        iterations = 1;
#endif

    getargs(argc, argv);

    if (enable_fpe) {
#if defined(__GLIBC__)
        fprintf(stderr, "Enable floating point exceptions.\n");
        feenableexcept(FE_DIVBYZERO | FE_INVALID | FE_OVERFLOW);
#else
        fprintf(
            stderr,
            "Warning - floating point exceptions not yet implemented for this platorm.\n");
#endif
    }

    test_all_formats();
    test_thumbnail_attribs();
    test_jxl_close_write_error();
    test_jpeg_proxy_write_errors();
    test_read_tricky_sizes();
    test_span_nonzero_origin();
    test_tiff_unassoc_reads();
    test_tiff_many_tiles();
    test_tiff_read_during_read(true);
    test_tiff_read_during_read(false);
    test_read_other_miplevel();
    test_psd_read_other_subimage();
    test_raw_ioproxy();
    test_open_config_ioproxy();
    test_read_near_int_limit();
    benchmark_tile_sizes("exr", TypeHalf, 4);
    benchmark_tile_sizes("tif", TypeUInt16, 16);

    return unit_test_failures;
}
