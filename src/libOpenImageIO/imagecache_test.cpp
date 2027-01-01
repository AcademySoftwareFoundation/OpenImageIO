// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO


#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imagebufalgo.h>
#include <OpenImageIO/imagecache.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/texture.h>
#include <OpenImageIO/unittest.h>

#include <iostream>

using namespace OIIO;


static ustring udimpattern;
static ustring checkertex;
static ustring onestriptex;
static ustring bigstriptex;
static std::vector<ustring> files_to_delete;



static void
create_temp_textures()
{
    // Make a texture
    {
        std::string temp_dir = Filesystem::temp_directory_path();
        OIIO_ASSERT(temp_dir.size());
        udimpattern = ustring::fmtformat("{}/checkertex.<UDIM>.exr", temp_dir);
        checkertex  = ustring::fmtformat("{}/checkertex.1001.exr", temp_dir);
        ImageBuf check = ImageBuf(ImageSpec(256, 256, 3, TypeUInt8));
        ImageBufAlgo::checker(check, 16, 16, 1, { 0.0f, 0.0f, 0.0f },
                              { 1.0f, 1.0f, 1.0f }, 0, 0, 0);
        ImageSpec config;
        config.format = TypeHalf;
        ImageBufAlgo::make_texture(ImageBufAlgo::MakeTxTexture, check,
                                   checkertex, config);
        check.write(checkertex);
        files_to_delete.push_back(checkertex);
    }

    // Two untiled TIFFs that are each a single strip, to exercise the
    // ImageCache's autotiling of files that read in whole groups of
    // scanlines. Setting "tiff:RowsPerStrip" to the height is what asks the
    // TIFF writer for one strip holding the whole image.
    {
        std::string temp_dir = Filesystem::temp_directory_path();

        // Small enough (1 MB) that a strip-aligned tile is fine.
        onestriptex = ustring::fmtformat("{}/onestrip.tif", temp_dir);
        ImageSpec onestripspec(512, 512, 4, TypeUInt8);
        onestripspec.attribute("tiff:RowsPerStrip", onestripspec.height);
        ImageBuf onestrip(onestripspec);
        ImageBufAlgo::zero(onestrip);
        onestrip.write(onestriptex);
        files_to_delete.push_back(onestriptex);

        // Big enough (32 MB) that a strip-aligned tile would be unreasonable.
        bigstriptex = ustring::fmtformat("{}/bigstrip.tif", temp_dir);
        ImageSpec bigstripspec(1024, 8192, 4, TypeUInt8);
        bigstripspec.attribute("tiff:RowsPerStrip", bigstripspec.height);
        ImageBuf bigstrip(bigstripspec);
        ImageBufAlgo::zero(bigstrip);
        bigstrip.write(bigstriptex);
        files_to_delete.push_back(bigstriptex);
    }

    ustring badfile("badfile.exr");
    Filesystem::write_text_file(badfile, "blahblah");
    files_to_delete.push_back(badfile);
}



// Test various get_pixels error handling
static void
test_get_pixels_errors()
{
    Strutil::print("\nTesting get_pixels error handling\n");
    std::shared_ptr<ImageCache> ic = ImageCache::create();
    float fpixels[4 * 4 * 3];
    const int fpixelsize = 3 * sizeof(float);

    OIIO_CHECK_FALSE(ic->get_pixels(ustring("noexist.exr"), 0, 0, 0, 2, 0, 2, 0,
                                    1, TypeFloat, fpixels));
    OIIO_CHECK_ASSERT(ic->has_error());
    Strutil::print("get_pixels of non-existant file:\n  {}\n", ic->geterror());

    OIIO_CHECK_FALSE(ic->get_pixels(ustring("badfile.exr"), 0, 0, 0, 2, 0, 2, 0,
                                    1, TypeFloat, fpixels));
    OIIO_CHECK_ASSERT(ic->has_error());
    Strutil::print("get_pixels of badfile:\n  {}\n", ic->geterror());

    OIIO_CHECK_FALSE(
        ic->get_pixels(checkertex, 8, 0, 0, 2, 0, 2, 0, 1, TypeFloat, fpixels));
    Strutil::print("get_pixels of out-of-range subimage:\n  {}\n",
                   ic->geterror());

    OIIO_CHECK_FALSE(ic->get_pixels(checkertex, 0, 20, 0, 2, 0, 2, 0, 1,
                                    TypeFloat, fpixels));
    Strutil::print("get_pixels of out-of-range miplevel:\n  {}\n",
                   ic->geterror());

    OIIO_CHECK_FALSE(ic->get_pixels(udimpattern, 0, 0, 0, 2, 0, 2, 0, 1,
                                    TypeFloat, fpixels));
    Strutil::print("get_pixels of udim pattern:\n  {}\n", ic->geterror());

    // Check asking for out of range z
    memset(fpixels, 255, sizeof(fpixels));
    OIIO_CHECK_ASSERT(
        ic->get_pixels(checkertex, 0, 0, 0, 2, 0, 2, 1, 2, TypeFloat, fpixels));
    OIIO_CHECK_EQUAL(fpixels[0], 0.0f);
    // and again for non-contiguous strides
    memset(fpixels, 255, sizeof(fpixels));
    OIIO_CHECK_ASSERT(ic->get_pixels(checkertex, 0, 0, 0, 2, 0, 2, 1, 2, 0, 3,
                                     TypeFloat, fpixels, 2 * fpixelsize));
    OIIO_CHECK_EQUAL(fpixels[0], 0.0f);

    // Check asking for out of range y
    memset(fpixels, 255, sizeof(fpixels));
    OIIO_CHECK_ASSERT(ic->get_pixels(checkertex, 0, 0, 0, 2, 10000, 10001, 0, 1,
                                     TypeFloat, fpixels));
    OIIO_CHECK_EQUAL(fpixels[0], 0.0f);
    // and again for non-contiguous strides
    memset(fpixels, 255, sizeof(fpixels));
    OIIO_CHECK_ASSERT(ic->get_pixels(checkertex, 0, 0, 0, 2, 10000, 10001, 0, 1,
                                     0, 3, TypeFloat, fpixels, 2 * fpixelsize));
    OIIO_CHECK_EQUAL(fpixels[0], 0.0f);

    // Check asking for out of range x
    memset(fpixels, 255, sizeof(fpixels));
    OIIO_CHECK_ASSERT(ic->get_pixels(checkertex, 0, 0, 10000, 10001, 0, 2, 0, 1,
                                     TypeFloat, fpixels));
    OIIO_CHECK_EQUAL(fpixels[0], 0.0f);
}



// Tests various ways for the subset of channels to be cached in a
// many-channel image.
void
test_get_pixels_cachechannels(int chbegin = 0, int chend = 4,
                              int cache_chbegin = 0, int cache_chend = -1)
{
    std::cout << "\nTesting IC get_pixels of chans [" << chbegin << "," << chend
              << ") with cache range [" << cache_chbegin << "," << cache_chend
              << "):\n";
    auto imagecache = ImageCache::create(false);

    // Create a 10 channel file
    ustring filename("tenchannels.tif");
    const int nchans = 10;
    ImageBuf A(ImageSpec(64, 64, nchans, TypeDesc::FLOAT));
    const float pixelvalue[nchans] = { 0.0f, 0.1f, 0.2f, 0.3f, 0.4f,
                                       0.5f, 0.6f, 0.7f, 0.8f, 0.9f };
    ImageBufAlgo::fill(A, cspan<float>(pixelvalue));
    A.write(filename);
    files_to_delete.push_back(filename);

    // Retrieve 2 pixels of [chbegin,chend), make sure we got the right values
    float p[2 * nchans] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
                            -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
    OIIO_CHECK_ASSERT(imagecache->get_pixels(filename, 0, 0, 0, 2, 0, 1, 0,
                                             1,  // pixel range
                                             chbegin, chend, TypeDesc::FLOAT, p,
                                             AutoStride, AutoStride, AutoStride,
                                             cache_chbegin, cache_chend));
    int nc = chend - chbegin;
    for (int x = 0; x < 2; ++x) {
        for (int c = 0; c < nc; ++c) {
            std::cout << ' ' << p[x * nc + c];
            OIIO_CHECK_EQUAL(p[x * nc + c], pixelvalue[c + chbegin]);
        }
        std::cout << "\n";
    }
    for (int c = 2 * nc; c < 2 * nchans; ++c)
        OIIO_CHECK_EQUAL(p[c], -1.0f);
}



// Wimple wrapper to return a raw "null" ImageInput*.
static ImageInput*
NullInputCreator()
{
    // Note: we can't create it directly, but we can ask for a managed
    // pointer and then release the raw pointer from it.
    return ImageInput::create("0.null").release();
}


// Test the ability to add an application buffer to make it appear as if
// it's an image in the cache.
void
test_app_buffer()
{
    auto imagecache = ImageCache::create(false /*not shared*/);

    // Add a file entry with a "null" ImageInput proxy configured to look
    // like a 2x2 RGB float image.
    ustring fooname("foo");
    const int xres = 2, yres = 2, chans = 3;
    TypeDesc imgtype = TypeDesc::FLOAT;
    ImageSpec config(xres, yres, chans, imgtype);
    config.tile_width  = xres;
    config.tile_height = yres;
    config.attribute("null:force", 1);  // necessary because no .null extension
    bool fadded = imagecache->add_file(fooname, NullInputCreator, &config);
    OIIO_CHECK_ASSERT(fadded);

    // Make sure it got added correctly
    ImageSpec retrieved_spec;
    imagecache->get_imagespec(fooname, retrieved_spec);
    OIIO_CHECK_EQUAL(retrieved_spec.width, xres);
    OIIO_CHECK_EQUAL(retrieved_spec.height, yres);
    OIIO_CHECK_EQUAL(retrieved_spec.format, imgtype);

    // Here's our image of data, in our own buffer.
    static float pixels[yres][xres][chans] = { { { 0, 0, 0 }, { 0, 1, 0 } },
                                               { { 1, 0, 0 }, { 1, 1, 0 } } };
    // Add a proxy tile that points to -- but does not copy -- the image.
    bool ok = imagecache->add_tile(fooname, 0 /* subimage */, 0 /* miplevel */,
                                   0, 0, 0,         /* origin */
                                   0, chans,        /* channel range */
                                   imgtype, pixels, /* the buffer */
                                   AutoStride, AutoStride,
                                   AutoStride, /* strides */
                                   false /* DO NOT COPY THE PIXELS! */);
    OIIO_CHECK_ASSERT(ok);

    // Check that we can retrieve the tile.
    ImageCache::Tile* tile = imagecache->get_tile(fooname, 0, 0, 0, 0, 0);
    OIIO_CHECK_ASSERT(tile != nullptr);
    imagecache->release_tile(tile);  // de-refcount what we got from get_tile

    // Check that the tile's pixels appear to actually be our own buffer
    TypeDesc format;
    const void* pels = imagecache->tile_pixels(tile, format);
    OIIO_CHECK_EQUAL(pels, pixels);
    OIIO_CHECK_EQUAL(format, TypeDesc::FLOAT);

    // Check that retrieving the pixel (as would be done by the texture
    // system) returns the right color. This would work for texture calls
    // and whatnot as well.
    float testpixel[3] = { -1, -1, -1 };
    imagecache->get_pixels(fooname, 0, 0, 1, 2, 1, 2, 0, 1, 0, 3,
                           TypeDesc::FLOAT, testpixel);
    OIIO_CHECK_EQUAL(testpixel[0], pixels[1][1][0]);
    OIIO_CHECK_EQUAL(testpixel[1], pixels[1][1][1]);
    OIIO_CHECK_EQUAL(testpixel[2], pixels[1][1][2]);
}



void
test_custom_threadinfo()
{
    Strutil::print("\nTesting creating/destroying custom IC and thread info\n");
    auto imagecache = ImageCache::create(true);
    auto threadinfo = imagecache->create_thread_info();
    OIIO_CHECK_ASSERT(threadinfo != nullptr);
    imagecache->destroy_thread_info(threadinfo);
    imagecache->close_all();
}



void
test_tileptr()
{
    Strutil::print("\nTesting tile ptr things\n");
    auto imagecache        = ImageCache::create();
    auto hand              = imagecache->get_image_handle(checkertex);
    ImageCache::Tile* tile = imagecache->get_tile(hand, nullptr, 0, 0, 4, 4, 0);
    OIIO_CHECK_ASSERT(tile != nullptr);
    Strutil::print("tile @ 4,4 format {} ROI {}\n",
                   imagecache->tile_format(tile), imagecache->tile_roi(tile));
    OIIO_CHECK_EQUAL(imagecache->tile_format(tile), TypeHalf);
    // checkertex is an untiled EXR, and its compression reads whole groups
    // of scanlines, so the IC autotiles it into full-width 64-row tiles even
    // though autotile is off.
    OIIO_CHECK_EQUAL(imagecache->tile_roi(tile),
                     ROI(0, 256, 0, 64, 0, 1, 0, 3));
    TypeDesc tileformat;
    OIIO_CHECK_ASSERT(imagecache->tile_pixels(tile, tileformat) != nullptr);
    OIIO_CHECK_ASSERT(tileformat == TypeHalf);

    // Some error handling cases
    OIIO_CHECK_ASSERT(imagecache->get_tile(nullptr, nullptr, 0, 0, 4, 4, 0)
                      == nullptr);  // null tile ptr
    OIIO_CHECK_ASSERT(imagecache->get_tile(hand, nullptr, 1, 0, 400, 400, 0)
                      == nullptr);  // nonexistent tile

    imagecache->release_tile(tile);
}



// A file that can only be read in whole groups of scanlines is autotiled
// even when autotile is off, in tiles holding a whole number of groups --
// unless that would make the tile too big, in which case we settle for
// small unaligned tiles.
void
test_autotile_chunks()
{
    Strutil::print("\nTesting autotiling of chunked scanline files\n");
    auto imagecache = ImageCache::create(false /* not shared */);
    int autotile    = -1;
    OIIO_CHECK_ASSERT(imagecache->getattribute("autotile", autotile));
    OIIO_CHECK_EQUAL(autotile, 0);

    // 512x512, one 512-row strip: a strip-sized tile is only 1 MB, so the
    // tiles are the whole strip.
    auto hand = imagecache->get_image_handle(onestriptex);
    auto tile = imagecache->get_tile(hand, nullptr, 0, 0, 4, 4, 0);
    OIIO_CHECK_ASSERT(tile != nullptr);
    OIIO_CHECK_EQUAL(imagecache->tile_roi(tile),
                     ROI(0, 512, 0, 512, 0, 1, 0, 4));
    imagecache->release_tile(tile);

    // 1024x8192, one 8192-row strip: a strip-sized tile would be 32 MB, so
    // we give up on alignment and use the 64-row minimum instead.
    hand = imagecache->get_image_handle(bigstriptex);
    tile = imagecache->get_tile(hand, nullptr, 0, 0, 4, 4, 0);
    OIIO_CHECK_ASSERT(tile != nullptr);
    OIIO_CHECK_EQUAL(imagecache->tile_roi(tile),
                     ROI(0, 1024, 0, 64, 0, 1, 0, 4));
    imagecache->release_tile(tile);
}



static void
test_imagespec()
{
    Strutil::print("\nTesting imagespec retrieval\n");
    auto ic = ImageCache::create();

    {  // basic get_imagespec()
        ImageSpec spec;
        OIIO_CHECK_ASSERT(ic->get_imagespec(checkertex, spec));
        OIIO_CHECK_EQUAL(spec.width, 256);
    }
    {  // basic get_imagespec() with handle
        auto hand = ic->get_image_handle(checkertex);
        ImageSpec spec;
        OIIO_CHECK_ASSERT(ic->get_imagespec(hand, nullptr, spec));
        OIIO_CHECK_EQUAL(spec.width, 256);
    }

    {  // get_imagespec() for nonexistant file
        ImageSpec spec;
        OIIO_CHECK_FALSE(ic->get_imagespec(ustring("noexist.exr"), spec));
        OIIO_CHECK_ASSERT(ic->has_error());
        Strutil::print("get_imagespec() of non-existant file:\n  {}\n",
                       ic->geterror());
    }
    {  // imagespec() for nonexistant file
        const ImageSpec* spec = ic->imagespec(ustring("noexist.exr"));
        OIIO_CHECK_ASSERT(spec == nullptr && ic->has_error());
        Strutil::print("imagespec() of non-existant file:\n  {}\n",
                       ic->geterror());
    }
    {  // imagespec() for null handle
        const ImageSpec* spec = ic->imagespec(nullptr, nullptr);
        OIIO_CHECK_ASSERT(spec == nullptr && ic->has_error());
        Strutil::print("imagespec(handle) of non-existant file:\n  {}\n",
                       ic->geterror());
    }
    {  // imagespec() for out of range subimage
        const ImageSpec* spec = ic->imagespec(checkertex, 10);
        OIIO_CHECK_ASSERT(spec == nullptr && ic->has_error());
        Strutil::print("imagespec() out-of-range subimage:\n  {}\n",
                       ic->geterror());
    }
}



static void
test_get_cache_dimensions()
{
    Strutil::print("\nTesting cache dimensions retrieval\n");
    auto ic = ImageCache::create();

    {  // basic get_cache_dimensions()
        ImageSpec spec;
        OIIO_CHECK_ASSERT(ic->get_cache_dimensions(checkertex, spec));
        OIIO_CHECK_EQUAL(spec.width, 256);
    }
    {  // basic get_cache_dimensions() with handle
        auto hand = ic->get_image_handle(checkertex);
        ImageSpec spec;
        OIIO_CHECK_ASSERT(ic->get_cache_dimensions(hand, nullptr, spec));
        OIIO_CHECK_EQUAL(spec.width, 256);
    }

    {  // get_cache_dimensions() for nonexistant file
        ImageSpec spec;
        OIIO_CHECK_FALSE(
            ic->get_cache_dimensions(ustring("noexist.exr"), spec));
        OIIO_CHECK_ASSERT(ic->has_error());
        Strutil::print("get_cache_dimensions() of non-existant file:\n  {}\n",
                       ic->geterror());
    }
    {  // get_cache_dimensions() for null handle
        ImageSpec spec;
        const bool valid = ic->get_cache_dimensions(nullptr, nullptr, spec);
        OIIO_CHECK_ASSERT(!valid && ic->has_error());
        Strutil::print(
            "get_cache_dimensions(handle) of non-existant file:\n  {}\n",
            ic->geterror());
    }
    {  // get_cache_dimensions() for out of range subimage
        ImageSpec spec;
        const bool valid = ic->get_cache_dimensions(checkertex, spec, 10);
        OIIO_CHECK_ASSERT(!valid && ic->has_error());
        Strutil::print("get_cache_dimensions() out-of-range subimage:\n  {}\n",
                       ic->geterror());
    }
    {  // get_cache_dimensions() for out of range mip level
        ImageSpec spec;
        const bool valid = ic->get_cache_dimensions(checkertex, spec, 0, 100);
        OIIO_CHECK_ASSERT(!valid && ic->has_error());
        Strutil::print("get_cache_dimensions() out-of-range miplevel:\n  {}\n",
                       ic->geterror());
    }
}



static void
test_resolve_filename()
{
    Strutil::print("\nTesting resolve_filename\n");
    const std::string dir      = "imagecache_test_searchdir";
    const std::string name     = "resolve_me.exr";
    const std::string fullname = dir + "/" + name;
    OIIO_CHECK_ASSERT(Filesystem::create_directory(dir));
    OIIO_CHECK_ASSERT(Filesystem::write_text_file(fullname, "x"));

    auto ic = ImageCache::create(false);
    ic->attribute("searchpath", dir);

    // Found paths use the OS separator, so compare them in generic form.
    using Filesystem::generic_filepath;
    OIIO_CHECK_EQUAL(generic_filepath(ic->resolve_filename(name)), fullname);
    OIIO_CHECK_EQUAL(generic_filepath(ic->resolve_filename(name.c_str())),
                     fullname);
    OIIO_CHECK_EQUAL(generic_filepath(ic->resolve_filename(string_view(name))),
                     fullname);

    // A string_view need not be null-terminated at its end.
    const std::string longer = name + "_trailing";
    OIIO_CHECK_EQUAL(generic_filepath(ic->resolve_filename(
                         string_view(longer.data(), name.size()))),
                     fullname);

    // Not found in the searchpath: returned unchanged.
    OIIO_CHECK_EQUAL(ic->resolve_filename(string_view("noexist.exr")),
                     "noexist.exr");

    // Procedural names are returned unchanged even when a file of that name
    // is in the searchpath. "null" is a procedural input format, matched
    // here both by extension and by format name.
    const std::string procext  = dir + "/procedural.null";
    const std::string procname = dir + "/null";
    OIIO_CHECK_ASSERT(Filesystem::write_text_file(procext, "x"));
    OIIO_CHECK_ASSERT(Filesystem::write_text_file(procname, "x"));
    OIIO_CHECK_EQUAL(ic->resolve_filename(string_view("procedural.null")),
                     "procedural.null");
    const std::string nullplus = "nullXYZ";
    OIIO_CHECK_EQUAL(ic->resolve_filename(string_view(nullplus.data(), 4)),
                     "null");

    Filesystem::remove(procext);
    Filesystem::remove(procname);
    Filesystem::remove(fullname);
    Filesystem::remove(dir);
}



static void
test_get_image_info_span()
{
    Strutil::print("\nTesting span-based get_image_info\n");
    auto ic              = ImageCache::create();
    auto handle          = ic->get_image_handle(checkertex);
    ustring u_res        = ustring("resolution");
    TypeDesc int2        = TypeDesc(TypeDesc::INT, 2);
    ustring missing      = ustring("noexist.exr");
    const auto unwritten = std::byte(255);

    {  // typed span, by name and by handle
        int res[2] = { -1, -1 };
        OIIO_CHECK_ASSERT(
            ic->get_image_info(checkertex, 0, 0, u_res, int2, make_span(res)));
        OIIO_CHECK_EQUAL(res[0], 256);
        OIIO_CHECK_EQUAL(res[1], 256);
        res[0] = res[1] = -1;
        OIIO_CHECK_ASSERT(ic->get_image_info(handle, nullptr, 0, 0, u_res, int2,
                                             make_span(res)));
        OIIO_CHECK_EQUAL(res[0], 256);
        OIIO_CHECK_EQUAL(res[1], 256);
    }
    {  // string query through a typed span
        const char* format = nullptr;
        OIIO_CHECK_ASSERT(ic->get_image_info(checkertex, 0, 0,
                                             ustring("fileformat"), TypeString,
                                             make_span(&format, 1)));
        OIIO_CHECK_EQUAL(string_view(format), "openexr");
        ustring uformat;
        OIIO_CHECK_ASSERT(ic->get_image_info(handle, nullptr, 0, 0,
                                             ustring("fileformat"), TypeString,
                                             make_span(&uformat, 1)));
        OIIO_CHECK_EQUAL(uformat, "openexr");
    }
    {  // "exists": 1 for a real file; 0 and no error for a missing one.
        // Use a private cache: the shared one already marked the missing
        // file broken, so the query would generate no error to clear.
        auto pic   = ImageCache::create(false);
        int exists = -1;
        OIIO_CHECK_ASSERT(pic->get_image_info(checkertex, 0, 0,
                                              ustring("exists"), TypeInt,
                                              make_span(&exists, 1)));
        OIIO_CHECK_EQUAL(exists, 1);
        exists = -1;
        OIIO_CHECK_ASSERT(pic->get_image_info(missing, 0, 0, ustring("exists"),
                                              TypeInt, make_span(&exists, 1)));
        OIIO_CHECK_EQUAL(exists, 0);
        OIIO_CHECK_FALSE(pic->has_error());
    }

    {  // One byte larger than needed: succeeds, writes only datatype.size()
        std::vector<std::byte> buf(int2.size() + 1, unwritten);
        int res[2] = { -1, -1 };
        OIIO_CHECK_ASSERT(
            ic->get_image_info(checkertex, 0, 0, u_res, int2, make_span(buf)));
        memcpy(res, buf.data(), sizeof(res));
        OIIO_CHECK_EQUAL(res[0], 256);
        OIIO_CHECK_EQUAL(res[1], 256);
        OIIO_CHECK_ASSERT(buf.back() == unwritten);
        std::fill(buf.begin(), buf.end(), unwritten);
        OIIO_CHECK_ASSERT(ic->get_image_info(handle, nullptr, 0, 0, u_res, int2,
                                             make_span(buf)));
        memcpy(res, buf.data(), sizeof(res));
        OIIO_CHECK_EQUAL(res[0], 256);
        OIIO_CHECK_EQUAL(res[1], 256);
        OIIO_CHECK_ASSERT(buf.back() == unwritten);
    }

#if OIIO_TESTING_CONTRACT_VIOLATIONS
    {  // One byte too small: fails, writes nothing, error goes to the IC
        std::vector<std::byte> buf(int2.size() - 1, unwritten);
        const std::vector<std::byte> orig = buf;
        OIIO::geterror();
        OIIO_CHECK_FALSE(ic->has_error());
        OIIO_CHECK_CONTRACT_VIOLATION(
            ic->get_image_info(checkertex, 0, 0, u_res, int2, make_span(buf)));
        OIIO_CHECK_ASSERT(buf == orig);
        OIIO_CHECK_ASSERT(ic->has_error());
        OIIO_CHECK_FALSE(OIIO::has_error());
        ic->geterror();

        OIIO_CHECK_CONTRACT_VIOLATION(ic->get_image_info(handle, nullptr, 0, 0,
                                                         u_res, int2,
                                                         make_span(buf)));
        OIIO_CHECK_ASSERT(buf == orig);
        OIIO_CHECK_ASSERT(ic->has_error());
        OIIO_CHECK_FALSE(OIIO::has_error());
        ic->geterror();
    }
#endif
}



static void
test_attribute_span_size()
{
    Strutil::print("\nTesting span-based attribute/getattribute sizes\n");
    auto ic = ImageCache::create(false);
    const string_view name("max_errors_per_file");
    const auto unwritten = std::byte(255);

    {  // Exactly TypeInt.size(): succeeds
        int val = 5;
        OIIO_CHECK_ASSERT(
            ic->attribute(name, TypeInt, as_bytes(make_cspan(&val, 1))));
        int got = -1;
        OIIO_CHECK_ASSERT(
            ic->getattribute(name, TypeInt,
                             as_writable_bytes(make_span(&got, 1))));
        OIIO_CHECK_EQUAL(got, 5);
    }
    {  // One byte larger than needed: succeeds, uses only TypeInt.size()
        int val = 7;
        std::vector<std::byte> in(TypeInt.size() + 1, unwritten);
        memcpy(in.data(), &val, sizeof(val));
        OIIO_CHECK_ASSERT(ic->attribute(name, TypeInt, cspan<std::byte>(in)));
        int got = -1;
        OIIO_CHECK_ASSERT(ic->getattribute(name, got));
        OIIO_CHECK_EQUAL(got, 7);

        std::vector<std::byte> out(TypeInt.size() + 1, unwritten);
        OIIO_CHECK_ASSERT(ic->getattribute(name, TypeInt, make_span(out)));
        memcpy(&got, out.data(), sizeof(got));
        OIIO_CHECK_EQUAL(got, 7);
        OIIO_CHECK_ASSERT(out.back() == unwritten);
    }
    {  // Typed span larger than needed
        int vals[2] = { -1, -1 };
        OIIO_CHECK_ASSERT(ic->getattribute(name, TypeInt, make_span(vals)));
        OIIO_CHECK_EQUAL(vals[0], 7);
        OIIO_CHECK_EQUAL(vals[1], -1);
    }
    {  // Spans of non-const bytes, for both ImageCache and TextureSystem
        int val = 6;
        auto ts = TextureSystem::create(false);
        OIIO_CHECK_ASSERT(ic->attribute(name, TypeInt,
                                        as_writable_bytes(make_span(&val, 1))));
        OIIO_CHECK_ASSERT(ts->attribute(name, TypeInt,
                                        as_writable_bytes(make_span(&val, 1))));
        int got = -1;
        OIIO_CHECK_ASSERT(ic->getattribute(name, got));
        OIIO_CHECK_EQUAL(got, 6);
        got = -1;
        OIIO_CHECK_ASSERT(ts->getattribute(name, got));
        OIIO_CHECK_EQUAL(got, 6);
    }
    {  // String data as spans of char* and ustring
        const char* in = "/path/a";
        OIIO_CHECK_ASSERT(
            ic->attribute("searchpath", TypeString, make_span(&in, 1)));
        ustring uout;
        OIIO_CHECK_ASSERT(
            ic->getattribute("searchpath", TypeString, make_span(&uout, 1)));
        OIIO_CHECK_EQUAL(uout, "/path/a");

        ustring uin("/path/b");
        OIIO_CHECK_ASSERT(
            ic->attribute("searchpath", TypeString, make_span(&uin, 1)));
        const char* out = nullptr;
        OIIO_CHECK_ASSERT(
            ic->getattribute("searchpath", TypeString, make_span(&out, 1)));
        OIIO_CHECK_EQUAL(string_view(out), "/path/b");

        char cpath[] = "/path/c";
        char* cin    = cpath;
        OIIO_CHECK_ASSERT(
            ic->attribute("searchpath", TypeString, cspan<char*>(&cin, 1)));
        std::string sout;
        OIIO_CHECK_ASSERT(ic->getattribute("searchpath", sout));
        OIIO_CHECK_EQUAL(sout, "/path/c");
    }
    {  // Typed span larger than needed for attribute()
        int in[2] = { 8, -1 };
        OIIO_CHECK_ASSERT(ic->attribute(name, TypeInt, make_span(in)));
        int got = -1;
        OIIO_CHECK_ASSERT(ic->getattribute(name, got));
        OIIO_CHECK_EQUAL(got, 8);
    }

#if OIIO_TESTING_CONTRACT_VIOLATIONS
    {  // One byte too small: both fail, value unchanged, error goes to the IC
        int val = 9;
        std::vector<std::byte> in(TypeInt.size() - 1, unwritten);
        memcpy(in.data(), &val, in.size());
        OIIO::geterror();
        OIIO_CHECK_FALSE(ic->has_error());
        OIIO_CHECK_CONTRACT_VIOLATION(
            ic->attribute(name, TypeInt, cspan<std::byte>(in)));
        OIIO_CHECK_ASSERT(ic->has_error());
        OIIO_CHECK_FALSE(OIIO::has_error());
        ic->geterror();
        int got = -1;
        OIIO_CHECK_ASSERT(ic->getattribute(name, got));
        OIIO_CHECK_EQUAL(got, 8);

        std::vector<std::byte> out(TypeInt.size() - 1, unwritten);
        const std::vector<std::byte> orig = out;
        OIIO_CHECK_CONTRACT_VIOLATION(
            ic->getattribute(name, TypeInt, make_span(out)));
        OIIO_CHECK_ASSERT(out == orig);
        OIIO_CHECK_ASSERT(ic->has_error());
        OIIO_CHECK_FALSE(OIIO::has_error());
        ic->geterror();
    }
#endif
}



// Reader whose pixel data is bad from row 32 on: those reads scribble on the
// buffer, then fail.
class BadRowsInput final : public ImageInput {
public:
    BadRowsInput(bool tiled) : m_tiled(tiled) {}
    const char* format_name() const override { return "badrows"; }
    bool open(const std::string& /*name*/, ImageSpec& newspec) override
    {
        m_spec = ImageSpec(64, 64, 1, TypeUInt8);
        if (m_tiled)
            m_spec.tile_width = m_spec.tile_height = 16;
        newspec = m_spec;
        return true;
    }
    bool close() override { return true; }
    bool read_native_scanline(int /*subimage*/, int /*miplevel*/, int y,
                              int /*z*/, void* data) override
    {
        return fill(y, m_spec.scanline_bytes(), data);
    }
    bool read_native_tile(int /*subimage*/, int /*miplevel*/, int /*x*/, int y,
                          int /*z*/, void* data) override
    {
        return fill(y, m_spec.tile_bytes(), data);
    }
    // Scribble on the caller's buffer, as readers that decode in place do
    using ImageInput::read_native_tiles;
    bool read_native_tiles(int /*subimage*/, int /*miplevel*/, int xbegin,
                           int xend, int ybegin, int yend, int /*zbegin*/,
                           int /*zend*/, void* data) override
    {
        return fill(ybegin, size_t(xend - xbegin) * size_t(yend - ybegin),
                    data);
    }

private:
    bool m_tiled;

    bool fill(int y, size_t size, void* data)
    {
        bool ok = y < 32;
        memset(data, ok ? 0x22 : 0xab, size);
        if (!ok)
            errorfmt("bad row {}", y);
        return ok;
    }
};



// Pixels from a failed read must never be returned as if they were good, no
// matter how many times they, or their neighbors, are requested.
static void
test_failed_read(bool tiled, int autotile)
{
    print("\nTesting failed reads, tiled={} autotile={}\n", tiled, autotile);
    auto ic = ImageCache::create(false);
    ic->attribute("autotile", autotile);
    ic->attribute("autoscanline", 0);
    ustring name("badrows");
    ImageInput::Creator creator = []() -> ImageInput* {
        return new BadRowsInput(false);
    };
    if (tiled)
        creator = []() -> ImageInput* { return new BadRowsInput(true); };
    OIIO_CHECK_ASSERT(ic->add_file(name, creator));

    auto get = [&](int x, int y, unsigned char& val) {
        return ic->get_pixels(name, 0, 0, x, x + 1, y, y + 1, 0, 1, TypeUInt8,
                              &val);
    };
    // Second pass finds the tiles already in the cache. Repeating each pixel
    // finds it in the per-thread microcache.
    for (int pass = 0; pass < 2; ++pass) {
        for (int x = 0; x < 64; x += 16) {
            for (int repeat = 0; repeat < 2; ++repeat) {
                unsigned char val = 0x11;
                OIIO_CHECK_FALSE(get(x, 32, val));
                OIIO_CHECK_EQUAL(int(val), 0x11);
                OIIO_CHECK_ASSERT(ic->has_error());
                ic->geterror();
                OIIO_CHECK_ASSERT(ic->get_tile(name, 0, 0, x, 32, 0)
                                  == nullptr);
                ic->geterror();
            }
        }
    }

    // Good rows of an autotiled file are unaffected. (Otherwise, the image is
    // one tile, or the failed tile read marked the whole file as broken.)
    if (autotile) {
        for (int x = 0; x < 64; x += 16) {
            unsigned char val = 0x11;
            OIIO_CHECK_ASSERT(get(x, 16, val));
            OIIO_CHECK_EQUAL(int(val), 0x22);
        }
    }

    ic->geterror();

    // get_texels copies a failed tile's pixels to the caller's buffer. Use a
    // fresh cache so the tiled file isn't already marked broken, which would
    // make get_texels return before copying.
    auto ic2 = ImageCache::create(false);
    ic2->attribute("autotile", autotile);
    ic2->attribute("autoscanline", 0);
    OIIO_CHECK_ASSERT(ic2->add_file(name, creator));
    auto ts = TextureSystem::create(false, ic2);
    for (int repeat = 0; repeat < (tiled ? 1 : 2); ++repeat) {
        TextureOpt opt;
        std::vector<unsigned char> texels(16, 0x11);
        OIIO_CHECK_FALSE(ts->get_texels(name, opt, 0, 0, 16, 32, 33, 0, 1, 0, 1,
                                        TypeUInt8, texels.data()));
        for (auto t : texels)
            OIIO_CHECK_EQUAL(int(t), 0);
        ts->geterror();
    }
    ic2->geterror();
}



// get_tile for coordinates outside the image has no tile to return.
static void
test_get_tile_out_of_range()
{
    Strutil::print("\nTesting get_tile outside the image\n");
    const int res = 256;
    const ustring names[] = { ustring("oor_untiled.null?RES=256x256"),
                              ustring("oor_tiled.null?RES=256x256&TILE=64x64") };
    for (int autotile : { 0, 64 }) {
        std::shared_ptr<ImageCache> ic = ImageCache::create(false);
        ic->attribute("autotile", autotile);
        for (ustring name : names) {
            ImageCache::Tile* tile = ic->get_tile(name, 0, 0, res - 1, res - 1,
                                                  0);
            OIIO_CHECK_ASSERT(tile != nullptr);
            ic->release_tile(tile);
            const int outside[][3] = { { -1, 0, 0 },     { -64, 0, 0 },
                                       { -1024, 0, 0 },  { 0, -1024, 0 },
                                       { 0, 0, -1 },     { 0, 0, 1 },
                                       { res, 0, 0 },    { 0, res, 0 },
                                       { 102400, 0, 0 }, { 0, 102400, 0 },
                                       { 0, 0, 102400 } };
            for (auto& p : outside)
                OIIO_CHECK_ASSERT(ic->get_tile(name, 0, 0, p[0], p[1], p[2])
                                  == nullptr);
        }
    }
}



// A MIP level whose tile count does not fit in an int.
static void
test_huge_tile_count()
{
    Strutil::print("\nTesting image with 2^31 or more tiles\n");
    // The images are about 2 GB, which the default limit rejects on a
    // machine with less memory than that.
    int old_limit = OIIO::get_int_attribute("limits:imagesize_MB");
    OIIO::attribute("limits:imagesize_MB", 4096);
    const char* args = "&TILE=1x1&CHANNELS=1&TYPE=uint8";
    // 2^31 - 2^20 tiles is accepted, 2^31 is not
    OIIO_CHECK_ASSERT(
        ImageInput::open(Strutil::format("ok.null?RES=1048576x2047{}", args)));
    std::string toomany = Strutil::format("bad.null?RES=1048576x2048{}", args);
    OIIO_CHECK_ASSERT(!ImageInput::open(toomany));
    OIIO_CHECK_ASSERT(Strutil::contains(OIIO::geterror(), "too many tiles"));
    std::shared_ptr<ImageCache> ic = ImageCache::create(false);
    ImageSpec spec;
    OIIO_CHECK_ASSERT(!ic->get_imagespec(ustring(toomany), spec));
    OIIO_CHECK_ASSERT(Strutil::contains(ic->geterror(), "too many tiles"));
    OIIO::attribute("limits:imagesize_MB", old_limit);
}



int
main(int /*argc*/, char* /*argv*/[])
{
    create_temp_textures();

    test_get_pixels_cachechannels(0, 10);
    test_get_pixels_cachechannels(0, 4);
    test_get_pixels_cachechannels(0, 4, 0, 6);
    test_get_pixels_cachechannels(0, 4, 0, 4);
    test_get_pixels_cachechannels(6, 9);
    test_get_pixels_cachechannels(6, 9, 6, 9);

    test_app_buffer();
    test_tileptr();
    test_get_pixels_errors();
    test_custom_threadinfo();
    test_imagespec();
    test_resolve_filename();
    test_get_image_info_span();
    test_attribute_span_size();
    test_get_cache_dimensions();
    test_autotile_chunks();
    test_failed_read(false, 0);
    test_failed_read(false, 16);
    test_failed_read(true, 0);
    test_get_tile_out_of_range();
    test_huge_tile_count();

    auto ic = ImageCache::create();
    Strutil::print("\n\n{}\n", ic->getstats(5));
    ic->reset_stats();

    for (auto f : files_to_delete)
        Filesystem::remove(f);
    return unit_test_failures;
}
