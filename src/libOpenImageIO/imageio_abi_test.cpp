// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

// Test that each ABI version of ImageInput and ImageOutput can use formats
// implemented with any other ABI version.

#include <stdexcept>

#include "abitest.h"

using namespace abitest;


template<class ABI>
static void
declare()
{
    declare_imageio_format(ABI::name, TestInput<ABI>::create, nullptr,
                           TestOutput<ABI>::create, nullptr, nullptr);
}



// Objects should be wrapped only if they have a different ABI than the API
template<class API, class ABI>
static void
check_wrapping()
{
    constexpr bool native = std::is_same_v<API, ABI>;
    auto in               = API::Input::create(ABI::name);
    auto out              = API::Output::create(ABI::name);
    OIIO_CHECK_EQUAL(dynamic_cast<TestInput<ABI>*>(in.get()) != nullptr,
                     native);
    OIIO_CHECK_EQUAL(dynamic_cast<TestOutput<ABI>*>(out.get()) != nullptr,
                     native);
    OIIO_CHECK_ASSERT(in->footprint() > 0 && out->footprint() > 0);
}



template<class ABI>
static void
check_imagecache_creator(const std::string& prefix)
{
    std::string file = prefix + "ic." + ABI::name;
    check_write<ABI>(ABI::name, file);
    // This name has no known extension, so only the creator can work
    ustring name(prefix + "ic_custom");
    Filesystem::rename(file, name.string());
    auto ic = ImageCache::create(false);
    OIIO_CHECK_ASSERT(ic->add_file(name, TestInput<ABI>::create));
    std::vector<float> p(W * H * NC);
    OIIO_CHECK_ASSERT(
        ic->get_pixels(name, 0, 0, 0, W, 0, H, 0, 1, TypeFloat, p.data()));
    OIIO_CHECK_ASSERT(p == test_pixels());
    ic.reset();
    Filesystem::remove(name.string());
}



static v3_1::ImageInput*
throwing_creator()
{
    throw std::runtime_error("deliberate");
}



// Calls that were valid before there were overloads for more than one ABI must
// still compile and mean the same thing.
static void
check_source_compatibility(const std::string& prefix)
{
    std::string file = prefix + "compat.abinew";
    check_write<New>("abinew", file);
    auto ic = ImageCache::create(false);
    ustring name(file);
    ImageSpec config;
    OIIO_CHECK_ASSERT(ic->add_file(name));
    OIIO_CHECK_ASSERT(ic->add_file(name, nullptr, &config, true));
    OIIO_CHECK_ASSERT(ic->add_file(name, NULL, &config, true));
    OIIO_CHECK_ASSERT(ic->add_file(name, 0, &config, true));
    ic.reset();
    Filesystem::remove(file);

    ImageBuf buf(ImageSpec(W, H, NC, TypeFloat));
    OIIO_CHECK_ASSERT(!buf.write(nullptr));
    OIIO_CHECK_ASSERT(Strutil::contains(buf.geterror(), "Empty ImageOutput"));
    OIIO_CHECK_ASSERT(!buf.write(NULL));
    OIIO_CHECK_ASSERT(Strutil::contains(buf.geterror(), "Empty ImageOutput"));

    OIIO::declare_imageio_format("abinull", nullptr, nullptr, nullptr, nullptr,
                                 nullptr);
    OIIO::declare_imageio_format("abinull", NULL, NULL, NULL, NULL, NULL);
}



int
main()
{
    std::string prefix = Filesystem::unique_path(
        Filesystem::temp_directory_path() + "/oiioabi-%%%%%%%%-");

    declare<Old>();
    declare<New>();
    check_wrapping<Old, Old>();
    check_wrapping<Old, New>();
    check_wrapping<New, Old>();
    check_wrapping<New, New>();
    check_format<Old>("abiold", "abinew", prefix);
    check_format<Old>("abinew", "abiold", prefix);
    check_format<New>("abiold", "abinew", prefix);
    check_format<New>("abinew", "abiold", prefix);
    check_imagecache_creator<Old>(prefix);
    check_imagecache_creator<New>(prefix);

    check_source_compatibility(prefix);

    // A creator that throws must give a null pointer and an error
    static const char* throw_extensions[] = { "abithrow", nullptr };
    declare_imageio_format("abithrow", throwing_creator, throw_extensions,
                           v3_1::ImageOutput::Creator(nullptr), nullptr,
                           nullptr);
    OIIO_CHECK_ASSERT(!v3_3::ImageInput::create("abithrow"));
    OIIO_CHECK_ASSERT(Strutil::contains(OIIO::geterror(), "deliberate"));
    OIIO_CHECK_ASSERT(!v3_1::ImageInput::create("abithrow"));
    OIIO_CHECK_ASSERT(Strutil::contains(OIIO::geterror(), "deliberate"));

    // ...but no error if another reader turns out to be able to open the file.
    // An unknown extension catalogs all formats, including the throwing one.
    std::string good = prefix + "good.abinew";
    check_write<New>("abinew", good);
    for (auto ext : { "abithrow", "abiunknown" }) {
        std::string misnamed = prefix + "misnamed." + ext;
        Filesystem::copy(good, misnamed);
        OIIO_CHECK_ASSERT(v3_3::ImageInput::open(misnamed));
        OIIO_CHECK_EQUAL(OIIO::geterror(), "");
        Filesystem::remove(misnamed);
    }
    Filesystem::remove(good);

    // If no reader can open it, report why the obvious choice failed
    std::string bad = prefix + "bad.abithrow";
    Filesystem::write_text_file(bad, "no reader can open this");
    OIIO_CHECK_ASSERT(!v3_3::ImageInput::open(bad));
    OIIO_CHECK_ASSERT(Strutil::contains(OIIO::geterror(), "deliberate"));
    Filesystem::remove(bad);

    return unit_test_failures != 0;
}
