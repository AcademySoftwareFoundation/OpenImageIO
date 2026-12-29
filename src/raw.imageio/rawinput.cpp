// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: BSD-3-Clause and Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <algorithm>
#include <ctime> /* time_t, struct tm, gmtime */
#include <iostream>
#include <memory>
#include <system_error>
#include <vector>

#include <OpenImageIO/half.h>

#include <OpenImageIO/color.h>
#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/fmath.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/platform.h>
#include <OpenImageIO/strutil.h>
#include <OpenImageIO/sysutil.h>
#include <OpenImageIO/tiffutils.h>

#if OIIO_GNUC_VERSION || OIIO_CLANG_VERSION
// fix warnings in libraw headers: use of auto_ptr
#    pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#endif

#if (OIIO_CLANG_VERSION && OIIO_CLANG_VERSION < 110000) \
    || OIIO_APPLE_CLANG_VERSION
// libraw uses auto_ptr, which is not in C++17 at all for clang, though
// it does seem to be for gcc. So for clang, alias it to unique_ptr.
namespace std {
template<class T> using auto_ptr = unique_ptr<T>;
}
#endif


// This plugin utilises LibRaw:
//   http://www.libraw.org/
// Documentation:
//   http://www.libraw.org/docs
// Example raw images from many camera models:
//   https://www.rawsamples.ch

#include <libraw/libraw.h>
#include <libraw/libraw_version.h>

#if LIBRAW_VERSION < LIBRAW_MAKE_VERSION(0, 21, 0)
#    error "OpenImageIO does not support such an old LibRaw"
#endif

// Some structure layouts changed mid-release on this snapshot
#define LIBRAW_VERSION_AT_LEAST_SNAPSHOT_202110      \
    (LIBRAW_VERSION >= LIBRAW_MAKE_VERSION(0, 21, 0) \
     && LIBRAW_SHLIB_CURRENT >= 22)


OIIO_PLUGIN_NAMESPACE_BEGIN

static std::unique_ptr<LibRaw>
new_libraw()
{
    // See https://github.com/AcademySoftwareFoundation/OpenImageIO/issues/2630
    // Something inside LibRaw constructor is not thread safe. Use a
    // static mutex here to make sure only one thread is constructing a
    // LibRaw at a time. Cross fingers and hope all the rest of LibRaw
    // is re-entrant.
    static std::mutex libraw_ctr_mutex;
    std::lock_guard<std::mutex> lock(libraw_ctr_mutex);
    return std::unique_ptr<LibRaw>(new LibRaw);
}



static int
open_libraw_file(LibRaw& processor, const std::string& name)
{
#ifdef _WIN32
    // Convert to wide chars, just on Windows.
    return processor.open_file(Strutil::utf8_to_utf16wstring(name).c_str());
#else
    return processor.open_file(name.c_str());
#endif
}



// Open the raw image held by an IOProxy. LibRaw decodes from memory given
// to open_buffer() directly, but through a custom datastream it would read
// pixel data one byte per virtual call, several times slower. So hand it
// the whole file: an IOMemReader's buffer as is, or else the contents of
// the proxy read into `storage` (kept as is if it already holds them).
// The memory must stay valid as long as LibRaw uses it.
static int
open_libraw_ioproxy(LibRaw& processor, Filesystem::IOProxy* io,
                    std::vector<unsigned char>& storage)
{
    if (string_view(io->proxytype()) == "memreader") {
        auto buffer = static_cast<Filesystem::IOMemReader*>(io)->buffer();
        return processor.open_buffer(buffer.data(), buffer.size());
    }
    if (storage.empty()) {
        storage.resize(io->size());
        if (storage.empty()
            || io->pread(storage.data(), storage.size(), 0) != storage.size()) {
            storage.clear();
            return LIBRAW_IO_ERROR;
        }
    }
    return processor.open_buffer(storage.data(), storage.size());
}



class RawInput final : public ImageInput {
public:
    RawInput() {}
    ~RawInput() override { close(); }
    const char* format_name(void) const override { return "raw"; }
    int supports(string_view feature) const override
    {
        return (feature == "exif" || feature == "thumbnail"
                || feature == "ioproxy"
                /* not yet? || feature == "iptc"*/);
    }
    bool valid_file(const std::string& filename) const override;
    bool valid_file(Filesystem::IOProxy* ioproxy) const override;
    bool open(const std::string& name, ImageSpec& newspec) override;
    bool open(const std::string& name, ImageSpec& newspec,
              const ImageSpec& config) override;
    bool close() override;
    bool read_native_scanline(int subimage, int miplevel, int y, int z,
                              void* data) override;
    bool get_thumbnail(ImageBuf& thumb, int subimage) override;

private:
    bool m_process  = true;
    bool m_unpacked = false;
    std::unique_ptr<LibRaw> m_processor;
    // Contents of an IOProxy that isn't already in memory
    std::vector<unsigned char> m_proxy_data;
    libraw_processed_image_t* m_image = nullptr;
    libraw_processed_image_t* m_thumb = nullptr;
    int m_thumb_index                 = -1;

    bool m_do_scene_linear_scale = false;
    float m_camera_to_scene_linear_scale
        = (1.0f / 0.45f);  // see open_raw for details
    bool m_do_balance_clamped = false;
    float m_balanced_max      = 1.0;
    std::string m_filename;
    ImageSpec m_config;  // save config requests
    std::string m_make;

    bool do_unpack();
    bool do_process();
    // Release LibRaw, but keep the IOProxy and its data for a reopen.
    void close_libraw();

    // Do the actual open. It expects m_filename and m_config to be set.
    bool open_raw(bool unpack, bool process, const std::string& name,
                  const ImageSpec& config);
    void get_makernotes();
    void get_makernotes_canon();
    void get_makernotes_nikon();
    void get_makernotes_olympus();
    void get_makernotes_fuji();
    void get_makernotes_kodak();
    void get_makernotes_pentax();
    void get_makernotes_panasonic();
    void get_makernotes_sony();
    void get_lensinfo();
    void get_shootinginfo();
    void get_colorinfo();

    template<typename T> static bool allval(cspan<T> d, T v = T(0))
    {
        return std::all_of(d.begin(), d.end(),
                           [&](const T& a) { return a == v; });
    }

    static std::string prefixedname(string_view prefix, std::string& name)
    {
        return prefix.size() ? (std::string(prefix) + ':' + name) : name;
    }

    void add(string_view prefix, std::string name, int data, bool force = true,
             int ignval = 0)
    {
        if (force || data != ignval)
            m_spec.attribute(prefixedname(prefix, name), data);
    }
    void add(string_view prefix, std::string name, float data,
             bool force = true, float ignval = 0)
    {
        if (force || data != ignval)
            m_spec.attribute(prefixedname(prefix, name), data);
    }
    void add(string_view prefix, std::string name, string_view data,
             bool force = true, int /*ignval*/ = 0)
    {
        if (force || (data.size() && data[0]))
            m_spec.attribute(prefixedname(prefix, name), data);
    }
    void add(string_view prefix, std::string name, unsigned long long data,
             bool force = true, unsigned long long ignval = 0)
    {
        if (force || data != ignval)
            m_spec.attribute(prefixedname(prefix, name), TypeDesc::UINT64,
                             &data);
    }
    void add(string_view prefix, std::string name, unsigned int data,
             bool force = true, int ignval = 0)
    {
        add(prefix, name, (int)data, force, ignval);
    }
    void add(string_view prefix, std::string name, unsigned short data,
             bool force = true, int ignval = 0)
    {
        add(prefix, name, (int)data, force, ignval);
    }
    void add(string_view prefix, std::string name, unsigned char data,
             bool force = true, int ignval = 0)
    {
        add(prefix, name, (int)data, force, ignval);
    }
    void add(string_view prefix, std::string name, double data,
             bool force = true, float ignval = 0)
    {
        add(prefix, name, float(data), force, ignval);
    }

    void add(string_view prefix, std::string name, cspan<int> data,
             bool force = true, int ignval = 0)
    {
        if (force || !allval(data, ignval)) {
            int size = data.size() > 1 ? data.size() : 0;
            m_spec.attribute(prefixedname(prefix, name),
                             TypeDesc(TypeDesc::INT, size), data.data());
        }
    }
    void add(string_view prefix, std::string name, cspan<short> data,
             bool force = true, short ignval = 0)
    {
        if (force || !allval(data, ignval)) {
            int size = data.size() > 1 ? data.size() : 0;
            m_spec.attribute(prefixedname(prefix, name),
                             TypeDesc(TypeDesc::INT16, size), data.data());
        }
    }
    void add(string_view prefix, std::string name, cspan<unsigned short> data,
             bool force = true, unsigned short ignval = 0)
    {
        if (force || !allval(data, ignval)) {
            int size = data.size() > 1 ? std::ssize(data) : 0;
            m_spec.attribute(prefixedname(prefix, name),
                             TypeDesc(TypeDesc::UINT16, size), data.data());
        }
    }
    void add(string_view prefix, std::string name, cspan<unsigned char> data,
             bool force = true, unsigned char ignval = 0)
    {
        if (force || !allval(data, ignval)) {
            int size = data.size() > 1 ? std::ssize(data) : 0;
            m_spec.attribute(prefixedname(prefix, name),
                             TypeDesc(TypeDesc::UINT8, size), data.data());
        }
    }
    void add(string_view prefix, std::string name, cspan<float> data,
             bool force = true, float ignval = 0)
    {
        if (force || !allval(data, ignval)) {
            int size = data.size() > 1 ? std::ssize(data) : 0;
            m_spec.attribute(prefixedname(prefix, name),
                             TypeDesc(TypeDesc::FLOAT, size), data.data());
        }
    }
    void add(string_view prefix, std::string name, cspan<double> data,
             bool force = true, float ignval = 0)
    {
        float* d = OIIO_ALLOCA(float, data.size());
        for (size_t i = 0; i < std::size(data); ++i)
            d[i] = data[i];
        add(prefix, name, cspan<float>(d, data.size()), force, ignval);
    }
};



// Export version number and create function symbols
OIIO_PLUGIN_EXPORTS_BEGIN

OIIO_EXPORT int raw_imageio_version = OIIO_PLUGIN_VERSION;

OIIO_EXPORT const char*
raw_imageio_library_version()
{
    return ustring::fmtformat("libraw {}", libraw_version()).c_str();
}

OIIO_EXPORT ImageInput*
raw_input_imageio_create()
{
    return new RawInput;
}

// Note: intentionally NOT including "hdr" here. Although some Hasselblad raw
// files use the .hdr extension, that collides with the far more common
// Radiance HDR format handled by the hdr plugin. Let the Radiance hdr reader
// get first crack at it. Genuine Hasselblad .hdr files are still detected via
// the try_all_readers fallback (on by default).
OIIO_EXPORT const char* raw_input_extensions[]
    = { "bay", "bmq", "cr2", "cr3", "crw", "cs1",  "dc2", "dcr", "dng",  "erf",
        "fff", "k25", "kdc", "mdc", "mos", "mrw",  "nef", "orf", "pef",  "pxn",
        "raf", "raw", "rdc", "sr2", "srf", "x3f",  "arw", "3fr", "cine", "ia",
        "kc2", "mef", "nrw", "qtk", "rw2", "sti",  "rwl", "srw", "drf",  "dsc",
        "ptx", "cap", "iiq", "rwz", "cr3", nullptr };

OIIO_PLUGIN_EXPORTS_END

namespace {
std::string
libraw_bayer_filter_to_str(unsigned int filters, const char* cdesc)
{
    char result[5] = { 0, 0, 0, 0, 0 };
    for (size_t i = 0; i < 4; i++) {
        size_t index = filters & 3;  // Grab the last 2 bits
        result[i]    = cdesc[index];
        filters >>= 2;
    }
    return result;
}

std::string
libraw_xtrans_filter_to_str(char (&filters)[6][6])
{
    const char mapping[3] = { 'R', 'G', 'B' };

    std::string result;
    result.resize(41);

    for (size_t y = 0; y < 6; y++) {
        for (size_t x = 0; x < 6; x++) {
            char c = filters[y][x];
            if (c > 2 || c < 0)
                c = 0;

            result[y * 7 + x] = mapping[(size_t)c];
        }
        if (y > 0)
            result[y * 7 - 1] = ' ';
    }
    return result;
}


// Sometimes LibRaw returns error codes that are its own -- they are all
// negative values and use libraw_strerror to turn into strings. But they also
// mix in positive error codes like EINVAL, for which we use
// std::generic_category(), a portable alternative to strerror_r().
std::string
libraw_errmsg(int ret)
{
    std::string msg;
    if (ret < 0) {
        // libraw specific error -- use its lookup
        if (const char* m = libraw_strerror(ret))
            msg = m;
    } else if (ret > 0) {
        msg = std::generic_category().message(ret);
    } else if (ret == 0) {
        msg = "ok";  // 0 means "no error"
    }
    if (msg.empty())
        msg = "unknown error";
    return msg;
}

}  // namespace

bool
RawInput::open(const std::string& name, ImageSpec& newspec)
{
    // If user doesn't want to provide any config, just use an empty spec.
    ImageSpec config;
    return open(name, newspec, config);
}



static void
exif_parser_cb(void* context, int tag, int tifftype, int len,
               unsigned int byteorder, void* ifp_ptr, INT64 /*base*/)
{
    auto* spec = static_cast<ImageSpec*>(context);
    auto* ifp  = static_cast<LibRaw_abstract_datastream*>(ifp_ptr);
    // Oy, the data offsets are all going to be relative to the start of the
    // stream, not relative to our current position and data block. So we
    // need to remember that offset and pass its negative as the
    // offset_adjustment to the handler.
    size_t streampos = ifp->tell();
    // std::cerr << "Stream position " << streampos << "\n";

    const TagInfo* taginfo = tag_lookup("Exif", tag);
    if (!taginfo) {
        // print(stderr, "NO TAGINFO FOR CALLBACK tag=%d (0x{:x}): tifftype={},len={} ({}), byteorder=0x{:x}\n",
        //       tag, tag, tifftype, len, type, byteorder);
        return;
    }
    // Both tifftype and len come straight out of the file. tiff_data_size()
    // returns size_t(-1) for a type it doesn't recognize, so validate before
    // multiplying, lest the product become a bogus allocation size.
    size_t elemsize = tiff_data_size(TIFFDataType(tifftype));
    if (len <= 0 || elemsize == 0 || elemsize == size_t(-1))
        return;
    if (size_t(len) > (1 << 20) / elemsize)
        return;  // sanity check -- too much memory
    size_t size   = elemsize * size_t(len);
    TypeDesc type = tiff_datatype_to_typedesc(TIFFDataType(tifftype),
                                              size_t(len));
    std::vector<unsigned char> buf(size);
    if (ifp->read(buf.data(), size, 1) != 1)
        return;  // truncated or otherwise unreadable

    // debug scaffolding
    // print(stderr, "CALLBACK tag={}: tifftype={},len={} ({}), byteorder=0x{:x}\n",
    //       taginfo->name, tifftype, len, type, byteorder);
    // for (int i = 0; i < std::min(16UL,size); ++i) {
    //     if (buf[i] >= ' ' && buf[i] < 128)
    //         std::cerr << char(buf[i]);
    //     print(stderr, "({}) ", int(buf[i]));
    // }
    // print(stderr, "\n");

    bool swab = (littleendian() != (byteorder == 0x4949));
    if (swab) {
        if (type.basetype == TypeDesc::UINT16)
            swap_endian((uint16_t*)buf.data(), len);
        if (type.basetype == TypeDesc::UINT32)
            swap_endian((uint32_t*)buf.data(), len);
    }

    if (taginfo->handler) {
        TIFFDirEntry dir;
        dir.tdir_tag    = uint16_t(tag);
        dir.tdir_type   = uint16_t(tifftype);
        dir.tdir_count  = uint32_t(len);
        dir.tdir_offset = 0;
        taginfo->handler(*taginfo, dir, buf, *spec, swab, -int(streampos));
        // std::cerr << "HANDLED " << taginfo->name << "\n";
        return;
    }
    if (taginfo->tifftype == TIFF_NOTYPE)
        return;  // skip
    if (tifftype == TIFF_RATIONAL || tifftype == TIFF_SRATIONAL) {
        spec->attribute(taginfo->name, type, buf.data());
        return;
    }
    if (type.basetype == TypeDesc::UINT16) {
        spec->attribute(taginfo->name, type, buf.data());
        return;
    }
    if (type.basetype == TypeDesc::UINT32) {
        spec->attribute(taginfo->name, type, buf.data());
        return;
    }
    if (type == TypeString) {
        spec->attribute(taginfo->name, string_view((char*)buf.data(), size));
        return;
    }
    // print(stderr, "RAW metadata NOT HANDLED: tag={}: tifftype={},len={} ({}), byteorder=0x{:x}\n",
    //       taginfo->name, tifftype, len, type, byteorder);
}



bool
RawInput::valid_file(const std::string& filename) const
{
    // The base class would go through an IOFile proxy, which reads the whole
    // file into memory. LibRaw reads only the headers of a file on disk.
    auto processor = new_libraw();
    return open_libraw_file(*processor, filename) == LIBRAW_SUCCESS;
}



bool
RawInput::valid_file(Filesystem::IOProxy* ioproxy) const
{
    if (!ioproxy || ioproxy->mode() != Filesystem::IOProxy::Mode::Read) {
        return false;
    }

    // Raw formats share no magic number, so let LibRaw identify the data.
    // This only parses the headers, it doesn't unpack any pixels.
    std::vector<unsigned char> storage;  // must outlive processor
    auto processor = new_libraw();
    return open_libraw_ioproxy(*processor, ioproxy, storage) == LIBRAW_SUCCESS;
}



bool
RawInput::open(const std::string& name, ImageSpec& newspec,
               const ImageSpec& config)
{
    m_filename = name;
    m_config   = config;
    ioproxy_retrieve_from_config(config);

    bool force_load = config.get_int_attribute("raw:ForceLoad");

    // For a fresh open, we are concerned with just reading all the
    // metadata quickly, because maybe that's all that will be needed. So
    // call open_raw passing unpack=false. This will not read the pixels! We
    // will need to close and re-open with unpack=true if and when we need
    // the actual pixel values.
    bool ok = open_raw(force_load, force_load, m_filename, m_config);
    if (!ok) {
        close();
        return false;
    }
    newspec = m_spec;
    return true;
}



bool
RawInput::open_raw(bool unpack, bool process, const std::string& name,
                   const ImageSpec& config)
{
    // std::cout << "open_raw " << name << " unpack=" << unpack << "\n";
    m_processor = new_libraw();

    // Temp spec for exif parser callback to dump into
    ImageSpec exifspec;
    m_processor->set_exifparser_handler(exif_parser_cb, &exifspec);

    // Force flip value if needed. If user_flip is -1, libraw ignores it
    m_processor->imgdata.params.user_flip
        = config.get_int_attribute("raw:user_flip", -1);

    const ParamValue* bad_pixels_attr = config.find_attribute("raw:bad_pixels",
                                                              TypeDesc::STRING);
    if (bad_pixels_attr) {
        m_processor->imgdata.params.bad_pixels
            = (char*)bad_pixels_attr->get_ustring().c_str();
    }

    int ret;
    imagesize_t filesize;
    if (Filesystem::IOProxy* io = ioproxy()) {
        ret      = open_libraw_ioproxy(*m_processor, io, m_proxy_data);
        filesize = io->size();
    } else {
        ret      = open_libraw_file(*m_processor, name);
        filesize = Filesystem::file_size(name);
    }
    if (ret != LIBRAW_SUCCESS) {
        errorfmt("Could not open file \"{}\", {}", m_filename,
                 libraw_errmsg(ret));
        return false;
    }

    // Cap LibRaw's internal allocations. This must be set *before* unpack().
    // Default max is 2048 MB.
    int maxmem = config.get_int_attribute("raw:max_raw_memory_mb", 2048);
    // In some versions of libraw, there is a known overflow if it's over
    // 16384, so cap it.
    m_processor->imgdata.rawparams.max_raw_memory_mb = std::min(maxmem, 16383);

    // Guard against decompression bombs / corrupt headers before calling
    // unpack(). LibRaw's own caps (65535/dimension, max_raw_memory_mb) are
    // far larger than this and miss a bogus-but-plausible resolution from
    // a truncated/fuzzed file; unpack() would then spend a long time
    // decoding garbage instead of erroring out.
    {
        int64_t raw_width  = m_processor->imgdata.sizes.raw_width;
        int64_t raw_height = m_processor->imgdata.sizes.raw_height;
        int64_t raw_bps    = m_processor->imgdata.rawdata.color.raw_bps;
        // raw_bps is not meaningful for every camera (Phase One stores a
        // format code there), and is 0 if the header didn't say. Fall back to
        // the 8 bits/sample floor rather than letting the guard evaporate.
        if (raw_bps < 8 || raw_bps > 32)
            raw_bps = 8;
        imagesize_t declared_bytes = imagesize_t(raw_width) * raw_height
                                     * raw_bps / 8;
        if (!check_compression_ratio(declared_bytes, filesize))
            return false;
    }

    OIIO_ASSERT(!m_unpacked);
    if (unpack) {
        if ((ret = m_processor->unpack()) != LIBRAW_SUCCESS) {
            errorfmt("Could not unpack \"{}\", {}", m_filename,
                     libraw_errmsg(ret));
            return false;
        }
        m_unpacked = true;
    }

    // Store flip before it is potentially overwritten
    // LibRaw's convention for flip values differs from Exif orientation tags
    // so we need to convert it
    int original_flip = 1;
    int libraw_flip   = m_processor->imgdata.sizes.flip;
    switch (libraw_flip) {
    case 3: original_flip = 3; break;
    case 5: original_flip = 8; break;
    case 6: original_flip = 6; break;
    default: break;
    }
    // Process image at half size if "raw:half_size" is not 0. It must be set
    // before adjust_sizes_info_only(), which then reports the size LibRaw
    // will produce: (width + 1) / 2 for a CFA image, and the full size for
    // an image LibRaw does not shrink (no CFA: monochrome, linear DNG, ...).
    // Without demosaicing the sensor data is read as it is, at full size.
    const bool undebayered
        = Strutil::iequals(config.get_string_attribute("raw:Demosaic"), "none");
    m_processor->imgdata.params.half_size
        = undebayered ? 0 : config.get_int_attribute("raw:half_size", 0);
    m_processor->adjust_sizes_info_only();

    // Set file information. The channel count is settled below, once the
    // output colour space is known.
    m_spec = ImageSpec(m_processor->imgdata.sizes.iwidth,
                       m_processor->imgdata.sizes.iheight,
                       m_processor->imgdata.idata.colors, TypeDesc::UINT16);
    // Move the exif attribs we already read into the spec we care about
    m_spec.extra_attribs.swap(exifspec.extra_attribs);

    // Enforce OIIO's global decode-bomb limits (limits:resolution,
    // limits:imagesize_MB) and LibRaw's own 65535-per-dimension cap.
    // idata.colors maxes out at 4 (some 4-color CFA patterns).
    if (!check_open(m_spec, { 0, 1 << 16, 0, 1 << 16, 0, 1, 0, 4 })
        || !check_compression_ratio(m_spec, filesize))
        return false;

    // Output 16 bit images
    m_processor->imgdata.params.output_bps = 16;

    // Disable exposure correction (unless config "raw:auto_bright" == 1)
    m_processor->imgdata.params.no_auto_bright
        = !config.get_int_attribute("raw:auto_bright", 0);
    // Turn off maximum threshold value (unless set to non-zero)
    m_processor->imgdata.params.adjust_maximum_thr
        = config.get_float_attribute("raw:adjust_maximum_thr", 0.0f);
    // Set camera minimum value if "raw:user_black" is not negative
    m_processor->imgdata.params.user_black
        = config.get_int_attribute("raw:user_black", -1);
    // Set camera maximum value if "raw:user_sat" is not 0
    m_processor->imgdata.params.user_sat
        = config.get_int_attribute("raw:user_sat", 0);
    {
        auto p = config.find_attribute("raw:aber");
        if (p) {
            auto type = p->type();
            if (type.equivalent(TypeDesc(TypeDesc::FLOAT, 2))
                || type.equivalent(TypeFloat2)) {
                m_processor->imgdata.params.aber[0] = p->get<float>(0);
                m_processor->imgdata.params.aber[2] = p->get<float>(1);
            } else if (type.equivalent(TypeDesc(TypeDesc::DOUBLE, 2))
                       || type.equivalent(
                           TypeDesc(TypeDesc::DOUBLE, TypeDesc::VEC2))) {
                m_processor->imgdata.params.aber[0] = p->get<double>(0);
                m_processor->imgdata.params.aber[2] = p->get<double>(1);
            }
        }
    }

    // Always disable the camera white-balance setting as it stops
    // other modes from working. Instead, we can put the camera white
    // balance values into the user mults if desired
    m_processor->imgdata.params.use_camera_wb = 0;
    if (config.get_int_attribute("raw:use_camera_wb", 1) == 1) {
        auto& color  = m_processor->imgdata.color;
        auto& params = m_processor->imgdata.params;

        float norm[4] = { color.cam_mul[0], color.cam_mul[1], color.cam_mul[2],
                          color.cam_mul[3] };

        //        // normalize white balance around green
        //        norm[0] /= norm[1];
        //        norm[2] /= norm[3] > 0 ? norm[3] : norm[1];
        //        norm[3] /= norm[3] > 0 ? norm[3] : norm[1];
        //        norm[1] /= norm[1];

        params.user_mul[0] = norm[0];
        params.user_mul[1] = norm[1];
        params.user_mul[2] = norm[2];
        params.user_mul[3] = norm[3];
    } else {
        if (config.get_int_attribute("raw:use_auto_wb", 0) == 1) {
            m_processor->imgdata.params.use_auto_wb = 1;
            // White balancing to a box requires use_auto_wb = 1
            auto p = config.find_attribute("raw:greybox");
            if (p) {
                auto type = p->type();
                if (type.equivalent(TypeDesc(TypeDesc::INT, 4))
                    || type.equivalent(TypeDesc(TypeDesc::INT, TypeDesc::VEC4))
                    || type.is_box2(TypeDesc::INT)) {
                    m_processor->imgdata.params.greybox[0] = p->get<int>(0);
                    m_processor->imgdata.params.greybox[1] = p->get<int>(1);
                    m_processor->imgdata.params.greybox[2] = p->get<int>(2);
                    m_processor->imgdata.params.greybox[3] = p->get<int>(3);
                }
            }
        } else {
            // Set user white balance coefficients.
            // Only has effect if "raw:use_camera_wb" is equal to 0,
            // i.e. we are not using the camera white balance
            auto p = config.find_attribute("raw:user_mul");
            if (p) {
                auto type = p->type();
                if (type.equivalent(TypeDesc(TypeDesc::FLOAT, 4))
                    || type.equivalent(TypeFloat4)) {
                    m_processor->imgdata.params.user_mul[0] = p->get<float>(0);
                    m_processor->imgdata.params.user_mul[1] = p->get<float>(1);
                    m_processor->imgdata.params.user_mul[2] = p->get<float>(2);
                    m_processor->imgdata.params.user_mul[3] = p->get<float>(3);
                } else if (type.equivalent(TypeDesc(TypeDesc::DOUBLE, 4))
                           || type.equivalent(
                               TypeDesc(TypeDesc::DOUBLE, TypeDesc::VEC4))) {
                    m_processor->imgdata.params.user_mul[0] = p->get<double>(0);
                    m_processor->imgdata.params.user_mul[1] = p->get<double>(1);
                    m_processor->imgdata.params.user_mul[2] = p->get<double>(2);
                    m_processor->imgdata.params.user_mul[3] = p->get<double>(3);
                }
            }
        }
    }

    // Use embedded color profile. Values mean:
    // 0: do not use embedded color profile
    // 1 (default): use embedded color profile (if present) for DNG files
    //    (always), for other files only if use_camera_wb is set.
    // 3: use embedded color data (if present) regardless of white
    //    balance setting.
    m_processor->imgdata.params.use_camera_matrix
        = config.get_int_attribute("raw:use_camera_matrix", 1);

    // Check to see if the user has explicitly requested output colorspace
    // primaries via a configuration hint "raw:ColorSpace". The default if
    // there is no such hint is convert to sRGB, so that if somebody just
    // naively reads a raw image and slaps it into a framebuffer for
    // display, it will work just like a jpeg. More sophisticated users
    // might request a particular color space, like "ACES". Note that a
    // request for "sRGB-linear" will give you sRGB primaries with a linear
    // response.
    const ColorConfig& colorconfig(ColorConfig::default_colorconfig());
    std::string cs = config.get_string_attribute("raw:ColorSpace",
                                                 "srgb_rec709_scene");
    if (Strutil::iequals(cs, "raw")) {
        // Values straight from the chip
        m_processor->imgdata.params.output_color = 0;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
    } else if (colorconfig.equivalent(cs, "srgb_rec709_scene")
               || Strutil::iequals(cs, "sRGB") /* Necessary? */) {
        // Request explicit sRGB, including usual sRGB response
        m_processor->imgdata.params.output_color = 1;
        m_processor->imgdata.params.gamm[0]      = 1.0 / 2.4;
        m_processor->imgdata.params.gamm[1]      = 12.92;
    } else if (colorconfig.equivalent(cs, "lin_rec709_scene")
               || Strutil::iequals(cs, "sRGB-linear")
               || Strutil::iequals(cs, "lin_srgb")
               || Strutil::iequals(cs, "lin_rec709")
               || Strutil::iequals(cs, "linear") /* DEPRECATED */) {
        // Request "sRGB" primaries, linear response
        m_processor->imgdata.params.output_color = 1;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
        cs                                       = "lin_rec709_scene";
    } else if (Strutil::iequals(cs, "Adobe")) {
        // Request Adobe color space with 2.2 gamma (no linear toe)
        m_processor->imgdata.params.output_color = 2;
        m_processor->imgdata.params.gamm[0]      = 1.0 / 2.2;
        m_processor->imgdata.params.gamm[1]      = 0.0;
    } else if (Strutil::iequals(cs, "Wide")) {
        m_processor->imgdata.params.output_color = 3;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
    } else if (Strutil::iequals(cs, "ProPhoto")) {
        // ProPhoto by convention has gamma 1.8
        m_processor->imgdata.params.output_color = 4;
        m_processor->imgdata.params.gamm[0]      = 1.0 / 1.8;
        m_processor->imgdata.params.gamm[1]      = 0.0;
    } else if (Strutil::iequals(cs, "ProPhoto-linear")) {
        // Linear version of PhotoPro
        m_processor->imgdata.params.output_color = 4;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
    } else if (Strutil::iequals(cs, "XYZ")) {
        // XYZ linear
        m_processor->imgdata.params.output_color = 5;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
    } else if (Strutil::iequals(cs, "ACES")) {
        // ACES linear
        m_processor->imgdata.params.output_color = 6;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
    } else if (Strutil::iequals(cs, "DCI-P3")) {
        // DCI-P3
        m_processor->imgdata.params.output_color = 7;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
    } else if (Strutil::iequals(cs, "Rec2020")) {
        // Rec2020
        m_processor->imgdata.params.output_color = 8;
        m_processor->imgdata.params.gamm[0]      = 1.0;
        m_processor->imgdata.params.gamm[1]      = 1.0;
    } else {
        errorfmt("raw:ColorSpace set to unknown value \"{}\"", cs);
        return false;
    }
    m_spec.set_colorspace(cs);

    // What dcraw_make_mem_image() will hand back: one channel for a
    // monochrome sensor, and three once LibRaw converts to an output colour
    // space, also for a four-colour sensor (CMYG, RGBE, ...). Only "raw"
    // output of a four-colour sensor keeps idata.colors channels.
    {
        const int colors = m_processor->imgdata.idata.colors;
        const int nchannels
            = colors == 1
                  ? 1
                  : (m_processor->imgdata.params.output_color == 0 ? colors
                                                                   : 3);
        if (nchannels != m_spec.nchannels) {
            m_spec.nchannels = nchannels;
            m_spec.default_channel_names();
        }
        if (nchannels == 4) {
            // The fourth channel is a sensor colour, not alpha. Name the
            // channels after the sensor's own colours (GMCY, RGBE, ...).
            m_spec.alpha_channel = -1;
            for (int c = 0; c < nchannels; ++c)
                m_spec.channelnames[c]
                    = std::string(1, m_processor->imgdata.idata.cdesc[c]);
        }
    }

    // Exposure adjustment
    float exposure = config.get_float_attribute("raw:Exposure", -1.0f);
    if (exposure >= 0.0f) {
        if (exposure < 0.25f || exposure > 8.0f) {
            errorfmt("raw:Exposure invalid value. range 0.25f - 8.0f");
            return false;
        }
        m_processor->imgdata.params.exp_correc
            = 1;  // enable exposure correction
        m_processor->imgdata.params.exp_shift
            = exposure;  // set exposure correction
        // Set the attribute in the output spec
        m_spec.attribute("raw:Exposure", exposure);
    }

    // Interpolation quality
    // note: LibRaw must be compiled with demosaic pack GPL2 to use demosaic
    // algorithms 5-9. It must be compiled with demosaic pack GPL3 for
    // algorithm 10 (AMAzE). If either of these packs are not included, it
    // will silently use option 3 - AHD.
    std::string demosaic = config.get_string_attribute("raw:Demosaic");
    if (demosaic.size()) {
        static const char* demosaic_algs[]
            = { "linear", "VNG", "PPG", "AHD", "DCB", "AHD-Mod", "AFD", "VCD",
                "Mixed", "LMMSE", "AMaZE", "DHT", "AAHD",
                // Future demosaicing algorithms should go here
                NULL };
        size_t d;
        for (d = 0; demosaic_algs[d]; d++)
            if (Strutil::iequals(demosaic, demosaic_algs[d]))
                break;
        if (demosaic_algs[d])
            m_processor->imgdata.params.user_qual = d;
        else if (Strutil::iequals(demosaic, "none")) {
            // User has selected no demosaicing, so no processing needs to be done
            m_process = false;

            // This will read back a single, bayered channel
            m_spec.nchannels = 1;
            m_spec.channelnames.clear();
            m_spec.channelnames.emplace_back("Y");

            uint32_t raw_bps = m_processor->imgdata.rawdata.color.raw_bps;

            float black_level = m_processor->imgdata.rawdata.color.black;
            if (black_level == 0) {
                auto& cblack  = m_processor->imgdata.rawdata.color.cblack;
                size_t size   = size_t(cblack[4]) * size_t(cblack[5]);
                size_t offset = 6;
                if (size == 0) {
                    size   = 4;
                    offset = 0;
                }
                // cblack[] is a fixed-size array; the black level pattern
                // dimensions it declares are not to be trusted.
                size = std::min(size, std::size(cblack) - offset);

                for (size_t i = 0; i < size; i++)
                    black_level += cblack[offset + i];
                black_level /= size;
            }

            // Put the details about the filter pattern into the metadata
            std::string filter;
            const bool is_xtrans
                = strncmp(m_processor->imgdata.idata.make, "Fujifilm", 8) == 0
                  && m_processor->imgdata.idata.filters == 9;

            if (is_xtrans) {
                filter = libraw_xtrans_filter_to_str(
                    m_processor->imgdata.idata.xtrans);
            } else {
                filter = libraw_bayer_filter_to_str(
                    m_processor->imgdata.idata.filters,
                    m_processor->imgdata.idata.cdesc);
            }

            if (filter.empty()) {
                filter = "unknown";
            }
            m_spec.attribute("raw:FilterPattern", filter);
            m_spec.attribute("raw:BlackLevel", black_level);
            m_spec.attribute("raw:BitsPerSample", raw_bps);

            // Also, any previously set demosaicing options are void, so remove them
            m_spec.erase_attribute("oiio:ColorSpace");
            m_spec.erase_attribute("raw:ColorSpace");
            m_spec.erase_attribute("raw:Exposure");
        } else {
            errorfmt("raw:Demosaic set to unknown value");
            return false;
        }
        // Set the attribute in the output spec
        m_spec.attribute("raw:Demosaic", demosaic);
    } else {
        m_processor->imgdata.params.user_qual = 3;
        m_spec.attribute("raw:Demosaic", "AHD");
    }

    // Apply crop. If the user has provided a custom crop with `raw:cropbox`,
    // use that. Otherwise crop to the imgdata.sizes.raw_inset_crops[0] if
    // available. That should match the crop used in the in-camera jpeg in
    // most cases. The crop is set as a 'display window', so the whole image
    // pixels are still available.
    {
        ushort crop_left   = 0;
        ushort crop_top    = 0;
        ushort crop_width  = 0;
        ushort crop_height = 0;
        ushort left_margin = m_processor->imgdata.sizes.left_margin;
        ushort top_margin  = m_processor->imgdata.sizes.top_margin;

        bool has_user_crop = false;
        auto p             = config.find_attribute("raw:cropbox");
        if (p) {
            auto type = p->type();
            if (type.equivalent(TypeDesc(TypeDesc::INT, 4))
                || type.equivalent(TypeDesc(TypeDesc::INT, TypeDesc::VEC4))
                || type.is_box2(TypeDesc::INT)) {
                crop_left   = p->get<int>(0);
                crop_top    = p->get<int>(1);
                crop_width  = p->get<int>(2);
                crop_height = p->get<int>(3);

                // The crop offsets in
                // m_processor->imgdata.sizes.raw_inset_crops are inclusive of
                // the image margins. Apply the same to the user-provided crop
                // to simplify the following logic.
                if (crop_left != 65535)
                    crop_left += left_margin;
                if (crop_top != 65535)
                    crop_top += top_margin;

                has_user_crop = true;
            }
        }

        if (!has_user_crop) {
            const auto& raw_inset_crops
                = m_processor->imgdata.sizes.raw_inset_crops[0];
            if (raw_inset_crops.cwidth != 0) {
                crop_left   = raw_inset_crops.cleft;
                crop_top    = raw_inset_crops.ctop;
                crop_width  = raw_inset_crops.cwidth;
                crop_height = raw_inset_crops.cheight;
            }
        }

        if (crop_width > 0 && crop_height > 0) {
            const auto& S        = m_processor->imgdata.sizes;
            ushort raw_width     = S.raw_width;
            ushort raw_height    = S.raw_height;
            ushort image_width   = S.width;
            ushort image_height  = S.height;
            ushort right_margin  = raw_width - image_width - left_margin;
            ushort bottom_margin = raw_height - image_height - top_margin;

            // If crop_left is undefined, assume central crop.
            if (crop_left == 65535) {
                crop_left = (image_width - crop_width) / 2 + left_margin;
            }

            // If crop_top is undefined, assume central crop.
            if (crop_top == 65535) {
                crop_top = (image_height - crop_height) / 2 + top_margin;
            }

            if (m_processor->imgdata.sizes.flip & 1) {
                crop_left   = raw_width - crop_width - crop_left;
                left_margin = right_margin;
            }

            if (m_processor->imgdata.sizes.flip & 2) {
                crop_top   = raw_height - crop_height - crop_top;
                top_margin = bottom_margin;
            }

            if (crop_top >= top_margin && crop_left >= left_margin) {
                crop_top -= top_margin;
                crop_left -= left_margin;
            }

            if (m_processor->imgdata.sizes.flip & 4) {
                std::swap(crop_left, crop_top);
                std::swap(crop_width, crop_height);
                std::swap(raw_width, raw_height);
            }

            if ((crop_left + crop_width <= raw_width)
                && (crop_top + crop_height <= raw_height)) {
                m_spec.full_x      = crop_left;
                m_spec.full_y      = crop_top;
                m_spec.full_width  = crop_width;
                m_spec.full_height = crop_height;
            }
        }
    }

    // Wavelets denoise before demosaic
    // Use wavelets to erase noise while preserving real detail.
    // The best threshold should be somewhere between 100 and 1000.
    m_processor->imgdata.params.threshold
        = config.get_float_attribute("raw:threshold", 0.0f);

    // Controls FBDD noise reduction before demosaic.
    // 0 - do not use FBDD noise reduction
    // 1 - light FBDD reduction
    // 2 (and more) - full FBDD reduction
    m_processor->imgdata.params.fbdd_noiserd
        = config.get_int_attribute("raw:fbdd_noiserd", 0);

    // Values returned by libraw are in linear, but are normalized based on the
    // whitepoint / sensor / ISO and shooting conditions.
    // Technically the transformation for each camera body / lens / setup
    // must be solved bespoke, but we can get reasonable results by applying a 2.22222x scaler.
    // This value can be obtained by:
    // * Placing a neutral 18% reflective grey-card (Kodak R-27) at 45deg in midday sun (no clouds)
    // * Spot measure the center of the card with a 1deg spot at f/8 in native ISO
    // * Set camera to manual mode and set shutter, aperture and ISO as spot meter indicates
    // * Take photo
    // * Convert RAW file to linear exr via this library ensuring the following flags are set:
    //     * Overriding scale factor to 1.0x (raw:camera_to_scene_linear_scale 1.0)
    //     * Set output gamut to XYZ (raw:Colorspace XYZ)
    // * Load image into scene linear editor (Nuke, Natron, etc)
    // * Convert gamut from XYZ to Rec709 using ColorMatrix with Bradford scaling:
    //               [[ 3.1466669502 -1.6664582265 -0.4801943177 ]
    //                [-0.9955212125  1.9557543133  0.0397657062 ]
    //                [ 0.0635932301 -0.2145607754  1.1509330170 ]]
    // * Desaturate image with Rec709 luma coefficients
    // * Multiply image until grey chart measures 0.18
    // * Re-run RAW conversion with this new multiplier (eg raw:camera_to_scene_linear_scale 2.2222)
    // The default value of (1.0f / 0.45f) was solved in this way from a Canon 7D
    if (config.find_attribute("raw:camera_to_scene_linear_scale") ||
        // Add a simple on/off to apply the default scaling
        config.find_attribute("raw:apply_scene_linear_scale")) {
        m_camera_to_scene_linear_scale
            = config.get_float_attribute("raw:camera_to_scene_linear_scale",
                                         (1.0f / 0.45f));
        m_do_scene_linear_scale = true;
        // Store scene linear values in HALF datatype rather than UINT16
        m_spec.set_format(TypeDesc::HALF);
        m_spec.attribute("raw:camera_to_scene_linear_scale",
                         m_camera_to_scene_linear_scale);
    }

    // Highlight adjustment
    // 0  = Clip
    // 1  = Unclip
    // 2  = Blend
    // 3+ = Recovery
    int highlight_mode = config.get_int_attribute("raw:HighlightMode", 0);
    if (highlight_mode < 0 || highlight_mode > 9) {
        errorfmt("raw:HighlightMode invalid value. range 0-9");
        return false;
    }
    m_processor->imgdata.params.highlight = highlight_mode;
    m_spec.attribute("raw:HighlightMode", highlight_mode);

    // When the highlights are clipped, it can cause images to take on an apparent hue
    // shift if all 3 channels aren't clipping uniformly. This often confuses HDRI merging
    // applications, causing strange values in areas of high brightness (suns, speculars, etc).
    // The balance_clamped option checks to see what the highest accepted value should be
    // and then hard clamps all channels to this value.
    // Enabling "balance_clamped" will change the return buffer type to HALF
    int balance_clamped = config.get_int_attribute("raw:balance_clamped",
                                                   0);  // default OFF
    if (highlight_mode != 0 /*Clip*/) {
        // FIXME: promote this debug message to a runtme warning
        OIIO::debugfmt(
            "raw:balance_clamped will have no effect as raw:HighlightMode is not 0\n");
    }
    if (m_process && balance_clamped != 0 && highlight_mode == 0 /*Clip*/) {
        m_spec.set_format(TypeDesc::HALF);
        m_spec.attribute("raw:balance_clamped", balance_clamped);

        // The following code can only run once the libraw processor is unpacked.
        // As these values only have effect on the debayered images, it is ok
        // to leave them unset the first time.
        if (m_unpacked) {
            float old_max_thr = m_processor->imgdata.params.adjust_maximum_thr;

            // Disable max threshold for highlight adjustment
            m_processor->imgdata.params.adjust_maximum_thr = 0.0f;

            // Get unadjusted max value (need to force a read first)
            ret = m_processor->raw2image_ex(/*subtract_black=*/true);
            if (ret != LIBRAW_SUCCESS) {
                errorfmt("HighlightMode adjustment detection read failed ({})",
                         libraw_errmsg(ret));
                return false;
            }
            ret = m_processor->adjust_maximum();
            if (ret != LIBRAW_SUCCESS) {
                errorfmt("HighlightMode minimum adjustment failed ({})",
                         libraw_errmsg(ret));
                return false;
            }
            float unadjusted = m_processor->imgdata.color.maximum;

            // Set the max threshold to either the default 1.0, or user requested max
            m_processor->imgdata.params.adjust_maximum_thr
                = (old_max_thr == 0.0f) ? 1.0 : old_max_thr;

            // Get new max value
            ret = m_processor->adjust_maximum();
            if (ret != LIBRAW_SUCCESS) {
                errorfmt("HighlightMode maximum adjustment failed ({})",
                         libraw_errmsg(ret));
                return false;
            }
            float adjusted = m_processor->imgdata.color.maximum;

            // Restore old max threshold
            m_processor->imgdata.params.adjust_maximum_thr = old_max_thr;

            if (unadjusted <= 0.0f) {
                // invalid data
            } else {
                m_do_balance_clamped = true;
                m_balanced_max       = adjusted / unadjusted;
            }
        }
    }

    if (process) {
        do_process();
    }

    // Metadata

    const libraw_image_sizes_t& sizes(m_processor->imgdata.sizes);
    m_spec.attribute("PixelAspectRatio", (float)sizes.pixel_aspect);

    // Libraw rotate the pixels automatically.
    // The "flip" field gives the information about this rotation.
    // This rotation is dependent on the camera orientation sensor.
    // This information may be important for the user.
    if (sizes.flip != 0) {
        m_spec.attribute("raw:flip", sizes.flip);
    }

    // FIXME: sizes. top_margin, left_margin, raw_pitch, mask?

    const libraw_iparams_t& idata(m_processor->imgdata.idata);
    const libraw_colordata_t& color(m_processor->imgdata.color);

    if (idata.make[0]) {
        m_make = std::string(idata.make);
        m_spec.attribute("Make", idata.make);
    } else {
        m_make.clear();
    }
    if (idata.model[0])
        m_spec.attribute("Model", idata.model);
    if (idata.software[0])
        m_spec.attribute("Software", idata.software);
    else if (color.model2[0])
        m_spec.attribute("Software", color.model2);

    // FIXME: idata. dng_version, is_foveon, colors, filters, cdesc

    m_spec.attribute("Exif:Flash", (int)color.flash_used);

    // FIXME -- all sorts of things in this struct

    const libraw_imgother_t& other(m_processor->imgdata.other);
    m_spec.attribute("Exif:ISOSpeedRatings", (int)other.iso_speed);
    m_spec.attribute("ExposureTime", other.shutter);
    m_spec.attribute("Exif:ShutterSpeedValue", -std::log2(other.shutter));
    m_spec.attribute("FNumber", other.aperture);
    m_spec.attribute("Exif:ApertureValue", 2.0f * std::log2(other.aperture));
    m_spec.attribute("Exif:FocalLength", other.focal_len);
    struct tm m_tm;
    Sysutil::get_local_time(&m_processor->imgdata.other.timestamp, &m_tm);
    char datetime[20];
    strftime(datetime, 20, "%Y-%m-%d %H:%M:%S", &m_tm);
    m_spec.attribute("DateTime", datetime);
    add("raw", "ShotOrder", other.shot_order, false);
    // FIXME: other.shot_order
    if (other.desc[0])
        m_spec.attribute("ImageDescription", other.desc);
    if (other.artist[0])
        m_spec.attribute("Artist", other.artist);
    if (other.parsed_gps.gpsparsed) {
        add("GPS", "Latitude", other.parsed_gps.latitude, false, 0.0f);
        add("GPS", "Longitude", other.parsed_gps.longitude, false, 0.0f);
        add("GPS", "TimeStamp", other.parsed_gps.gpstimestamp, false, 0.0f);
        add("GPS", "Altitude", other.parsed_gps.altitude, false, 0.0f);
        add("GPS", "LatitudeRef", string_view(&other.parsed_gps.latref, 1),
            false);
        add("GPS", "LongitudeRef", string_view(&other.parsed_gps.longref, 1),
            false);
        add("GPS", "AltitudeRef", string_view(&other.parsed_gps.altref, 1),
            false);
        add("GPS", "Status", string_view(&other.parsed_gps.gpsstatus, 1),
            false);
    }
    const libraw_makernotes_t& makernotes(m_processor->imgdata.makernotes);
    const libraw_metadata_common_t& common(makernotes.common);
    // float FlashEC;
    // float FlashGN;
    // float CameraTemperature;
    // float SensorTemperature;
    // float SensorTemperature2;
    // float LensTemperature;
    // float AmbientTemperature;
    // float BatteryTemperature;
    // float exifAmbientTemperature;
    add("Exif", "Humidity", common.exifHumidity, false, 0.0f);
    add("Exif", "Pressure", common.exifPressure, false, 0.0f);
    add("Exif", "WaterDepth", common.exifWaterDepth, false, 0.0f);
    add("Exif", "Acceleration", common.exifAcceleration, false, 0.0f);
    add("Exif", "CameraElevationAngle", common.exifCameraElevationAngle, false,
        0.0f);
    // float real_ISO;

    // libraw reoriented the image for us, so squash any orientation
    // metadata we may have found in the Exif. Preserve the original as
    // "raw:Orientation".
    int ori = m_spec.get_int_attribute("Orientation", 1);
    if (ori > 1)
        m_spec.attribute("raw:Orientation", ori);
    m_spec.attribute("Orientation", 1);

    // If user flip is set to 0, it means we ignore the flip
    // Let's set the orientation exif flags to the original flip
    // value so that it is still displayed correctly
    if (config.get_int_attribute("raw:user_flip", -1) == 0) {
        m_spec.attribute("Orientation", original_flip);
    }

    auto thumb_count = m_processor->imgdata.thumbs_list.thumbcount;
    if (thumb_count > 0) {
        m_thumb_index = config.get_int_attribute("raw:thumbnail_index", -1);

        int width  = 0;
        int height = 0;

        if (m_thumb_index < -1) {
            errorfmt("Invalid thumbnail index ({})", m_thumb_index);
            return false;
        }
        if (m_thumb_index == -1) {
            // Use the default from LibRaw, which will always be the largest one
            width  = m_processor->imgdata.thumbnail.twidth;
            height = m_processor->imgdata.thumbnail.theight;
        } else {
            m_thumb_index = std::min(m_thumb_index, thumb_count - 1);

            // sort the thumbnails by their size if requested
            int sort_order = config.get_int_attribute("raw:thumbnail_sort", 0);

            if (sort_order < -1 || sort_order > 1) {
                errorfmt("Invalid thumbnail sort order ({})", sort_order);
                return false;
            }

            if (sort_order != 0) {
                auto index_map = std::vector<size_t>(thumb_count);
                for (auto i = 0; i < thumb_count; ++i)
                    index_map[i] = i;

                if (sort_order == -1) {
                    std::sort(index_map.begin(), index_map.end(),
                              [&](size_t a, size_t b) {
                                  return m_processor->imgdata.thumbs_list
                                             .thumblist[a]
                                             .tlength
                                         < m_processor->imgdata.thumbs_list
                                               .thumblist[b]
                                               .tlength;
                              });
                } else {
                    std::sort(index_map.begin(), index_map.end(),
                              [&](size_t a, size_t b) {
                                  return m_processor->imgdata.thumbs_list
                                             .thumblist[a]
                                             .tlength
                                         > m_processor->imgdata.thumbs_list
                                               .thumblist[b]
                                               .tlength;
                              });
                }

                m_thumb_index = index_map[m_thumb_index];
            }

            width  = m_processor->imgdata.thumbs_list.thumblist[m_thumb_index]
                         .twidth;
            height = m_processor->imgdata.thumbs_list.thumblist[m_thumb_index]
                         .theight;
        }

        // LibRaw sometimes won't set the twidth/theight if the type is JPEG,
        // however the OIIO::ImageBuf interface checks for non-zero
        // "thumbnail_width" and "thumbnail_height" to determine if a thumbnail
        // is present. In that case we set them to -1 which emables the ImageBuf
        // interface but is clear that the dimensions have not been set.
        if (width == 0)
            width = -1;
        if (height == 0)
            height = -1;

        m_spec.attribute("thumbnail_width", width);
        m_spec.attribute("thumbnail_height", height);
    }

    get_lensinfo();
    get_shootinginfo();
    get_colorinfo();
    get_makernotes();

    return true;
}



// Helper macro: add metadata with the same name as mn.name, but don't
// force it if it's the `ignore` value.
#define MAKER(name, ignore) add(m_make, #name, mn.name, false, ignore)

// Helper: add metadata, no matter what the value.
#define MAKERF(name) add(m_make, #name, mn.name, true)



void
RawInput::get_makernotes()
{
    if (Strutil::istarts_with(m_make, "Canon"))
        get_makernotes_canon();
    else if (Strutil::istarts_with(m_make, "Nikon"))
        get_makernotes_nikon();
    else if (Strutil::istarts_with(m_make, "Olympus"))
        get_makernotes_olympus();
    else if (Strutil::istarts_with(m_make, "Fuji"))
        get_makernotes_fuji();
    else if (Strutil::istarts_with(m_make, "Kodak"))
        get_makernotes_kodak();
    else if (Strutil::istarts_with(m_make, "Panasonic"))
        get_makernotes_panasonic();
    else if (Strutil::istarts_with(m_make, "Pentax"))
        get_makernotes_pentax();
    else if (Strutil::istarts_with(m_make, "Sony"))
        get_makernotes_sony();
}



void
RawInput::get_makernotes_canon()
{
    auto const& mn(m_processor->imgdata.makernotes.canon);
    // MAKER (CanonColorDataVer, 0);
    // MAKER (CanonColorDataSubVer, 0);
    MAKERF(SpecularWhiteLevel);
    MAKERF(ChannelBlackLevel);
    MAKERF(AverageBlackLevel);
    MAKERF(MeteringMode);
    MAKERF(SpotMeteringMode);
    MAKERF(FlashMeteringMode);
    MAKERF(FlashExposureLock);
    MAKERF(ExposureMode);
    MAKERF(AESetting);
    MAKERF(ImageStabilization);
    MAKERF(FlashMode);
    MAKERF(FlashActivity);
    MAKER(FlashBits, 0);
    MAKER(ManualFlashOutput, 0);
    MAKER(FlashOutput, 0);
    MAKER(FlashGuideNumber, 0);
    MAKERF(ContinuousDrive);
    MAKER(SensorWidth, 0);
    MAKER(SensorHeight, 0);
#if LIBRAW_VERSION_AT_LEAST_SNAPSHOT_202110
    add(m_make, "SensorLeftBorder", mn.DefaultCropAbsolute.l, false, 0);
    add(m_make, "SensorTopBorder", mn.DefaultCropAbsolute.t, false, 0);
    add(m_make, "SensorRightBorder", mn.DefaultCropAbsolute.r, false, 0);
    add(m_make, "SensorBottomBorder", mn.DefaultCropAbsolute.b, false, 0);
    add(m_make, "BlackMaskLeftBorder", mn.LeftOpticalBlack.l, false, 0);
    add(m_make, "BlackMaskTopBorder", mn.LeftOpticalBlack.t, false, 0);
    add(m_make, "BlackMaskRightBorder", mn.LeftOpticalBlack.r, false, 0);
    add(m_make, "BlackMaskBottomBorder", mn.LeftOpticalBlack.b, false, 0);
#else
    MAKER(SensorLeftBorder, 0);
    MAKER(SensorTopBorder, 0);
    MAKER(SensorRightBorder, 0);
    MAKER(SensorBottomBorder, 0);
    MAKER(BlackMaskLeftBorder, 0);
    MAKER(BlackMaskTopBorder, 0);
    MAKER(BlackMaskRightBorder, 0);
    MAKER(BlackMaskBottomBorder, 0);
#endif
    // Extra added with libraw 0.19:
    // unsigned int mn.multishot[4]
    MAKER(AFMicroAdjMode, 0);
    MAKER(AFMicroAdjValue, 0.0f);
}



void
RawInput::get_makernotes_nikon()
{
    auto const& mn(m_processor->imgdata.makernotes.nikon);
    MAKER(ExposureBracketValue, 0.0f);
    MAKERF(ActiveDLighting);
    MAKERF(ShootingMode);
    MAKERF(ImageStabilization);
    MAKER(VibrationReduction, 0);
    MAKERF(VRMode);
    MAKER(FlashSetting, 0);
    MAKER(FlashType, 0);
    MAKERF(FlashExposureCompensation);
    MAKERF(ExternalFlashExposureComp);
    MAKERF(FlashExposureBracketValue);
    MAKERF(FlashMode);
    // signed char FlashExposureCompensation2;
    // signed char FlashExposureCompensation3;
    // signed char FlashExposureCompensation4;
    MAKERF(FlashSource);
    MAKERF(FlashFirmware);
    MAKERF(ExternalFlashFlags);
    MAKERF(FlashControlCommanderMode);
    MAKER(FlashOutputAndCompensation, 0);
    MAKER(FlashFocalLength, 0);
    MAKER(FlashGNDistance, 0);
    MAKERF(FlashGroupControlMode);
    MAKERF(FlashGroupOutputAndCompensation);
    MAKER(FlashColorFilter, 0);

    MAKER(NEFCompression, 0);
    MAKER(ExposureMode, -1);
    MAKER(nMEshots, 0);
    MAKER(MEgainOn, 0);
    MAKERF(ME_WB);
    MAKERF(AFFineTune);
    MAKERF(AFFineTuneIndex);
    MAKERF(AFFineTuneAdj);
}



void
RawInput::get_makernotes_olympus()
{
    auto const& mn(m_processor->imgdata.makernotes.olympus);
    MAKERF(SensorCalibration);
    MAKERF(FocusMode);
    MAKERF(AutoFocus);
    MAKERF(AFPoint);
    // unsigned     AFAreas[64];
    MAKERF(AFPointSelected);
    MAKERF(AFResult);
    // MAKERF(ImageStabilization);  Removed after 0.19
    MAKERF(ColorSpace);
    MAKERF(AFFineTune);
    if (mn.AFFineTune)
        MAKERF(AFFineTuneAdj);
}



void
RawInput::get_makernotes_panasonic()
{
    auto const& mn(m_processor->imgdata.makernotes.panasonic);
    MAKERF(Compression);
    MAKER(BlackLevelDim, 0);
    MAKERF(BlackLevel);
}



void
RawInput::get_makernotes_pentax()
{
    auto const& mn(m_processor->imgdata.makernotes.pentax);
    MAKERF(FocusMode);
    MAKERF(AFPointsInFocus);
    MAKERF(DriveMode);
    MAKERF(AFPointSelected);
    MAKERF(FocusPosition);
    MAKERF(AFAdjustment);
}



void
RawInput::get_makernotes_kodak()
{
    auto const& mn(m_processor->imgdata.makernotes.kodak);
    MAKERF(BlackLevelTop);
    MAKERF(BlackLevelBottom);
    MAKERF(offset_left);
    MAKERF(offset_top);
    MAKERF(clipBlack);
    MAKERF(clipWhite);
    // float romm_camDaylight[3][3];
    // float romm_camTungsten[3][3];
    // float romm_camFluorescent[3][3];
    // float romm_camFlash[3][3];
    // float romm_camCustom[3][3];
    // float romm_camAuto[3][3];
}



void
RawInput::get_makernotes_fuji()
{
    auto const& mn(m_processor->imgdata.makernotes.fuji);

    add(m_make, "ExpoMidPointShift", mn.ExpoMidPointShift);
    add(m_make, "DynamicRange", mn.DynamicRange);
    add(m_make, "FilmMode", mn.FilmMode);
    add(m_make, "DynamicRangeSetting", mn.DynamicRangeSetting);
    add(m_make, "DevelopmentDynamicRange", mn.DevelopmentDynamicRange);
    add(m_make, "AutoDynamicRange", mn.AutoDynamicRange);

    MAKERF(FocusMode);
    MAKERF(AFMode);
    MAKERF(FocusPixel);
    MAKERF(ImageStabilization);
    MAKERF(FlashMode);
    MAKERF(WB_Preset);
    MAKERF(ShutterType);
    MAKERF(ExrMode);
    MAKERF(Macro);
    MAKERF(Rating);
}



void
RawInput::get_makernotes_sony()
{
    auto const& mn(m_processor->imgdata.makernotes.sony);

    MAKERF(CameraType);

    // uchar Sony0x9400_version; /* 0 if not found/deciphered, 0xa, 0xb, 0xc following exiftool convention */
    // uchar Sony0x9400_ReleaseMode2;
    // unsigned Sony0x9400_SequenceImageNumber;
    // uchar Sony0x9400_SequenceLength1;
    // unsigned Sony0x9400_SequenceFileNumber;
    // uchar Sony0x9400_SequenceLength2;
    MAKERF(AFMicroAdjValue);
    MAKERF(AFMicroAdjOn);
    MAKER(AFMicroAdjRegisteredLenses, 0);
    MAKERF(group2010);
    if (mn.real_iso_offset != 0xffff)
        MAKERF(real_iso_offset);
    MAKERF(firmware);
    MAKERF(ImageCount3_offset);
    MAKER(ImageCount3, 0);
    if (mn.ElectronicFrontCurtainShutter == 0
        || mn.ElectronicFrontCurtainShutter == 1)
        MAKERF(ElectronicFrontCurtainShutter);
    MAKER(MeteringMode2, 0);
    add(m_make, "DateTime", mn.SonyDateTime);
    // MAKERF(TimeStamp);  Removed after 0.19, is in 'other'
    MAKER(ShotNumberSincePowerUp, 0);
}



void
RawInput::get_lensinfo()
{
    {
        auto const& mn(m_processor->imgdata.lens);
        MAKER(MinFocal, 0.0f);
        MAKER(MaxFocal, 0.0f);
        MAKER(MaxAp4MinFocal, 0.0f);
        MAKER(MaxAp4MaxFocal, 0.0f);
        MAKER(EXIF_MaxAp, 0.0f);
        MAKER(LensMake, 0);
        MAKER(Lens, 0);
        MAKER(LensSerial, 0);
        MAKER(InternalLensSerial, 0);
        MAKER(FocalLengthIn35mmFormat, 0);
    }
    {
        auto const& mn(m_processor->imgdata.lens.makernotes);
        MAKER(LensID, 0ULL);
        MAKER(Lens, 0);
        MAKER(LensFormat, 0);
        MAKER(LensMount, 0);
        MAKER(CamID, 0ULL);
        MAKER(CameraFormat, 0);
        MAKER(CameraMount, 0);
        MAKER(body, 0);
        MAKER(FocalType, 0);
        MAKER(LensFeatures_pre, 0);
        MAKER(LensFeatures_suf, 0);
        MAKER(MinFocal, 0.0f);
        MAKER(MaxFocal, 0.0f);
        MAKER(MaxAp4MinFocal, 0.0f);
        MAKER(MaxAp4MaxFocal, 0.0f);
        MAKER(MinAp4MinFocal, 0.0f);
        MAKER(MinAp4MaxFocal, 0.0f);
        MAKER(MaxAp, 0.0f);
        MAKER(MinAp, 0.0f);
        MAKER(CurFocal, 0.0f);
        MAKER(CurAp, 0.0f);
        MAKER(MaxAp4CurFocal, 0.0f);
        MAKER(MinAp4CurFocal, 0.0f);
        MAKER(MinFocusDistance, 0.0f);
        MAKER(FocusRangeIndex, 0.0f);
        MAKER(LensFStops, 0.0f);
        MAKER(TeleconverterID, 0ULL);
        MAKER(Teleconverter, 0);
        MAKER(AdapterID, 0ULL);
        MAKER(Adapter, 0);
        MAKER(AttachmentID, 0ULL);
        MAKER(Attachment, 0);
        MAKER(FocalUnits, 0);
        MAKER(FocalLengthIn35mmFormat, 0.0f);
    }

    if (Strutil::iequals(m_make, "Nikon")) {
        auto const& mn(m_processor->imgdata.lens.nikon);
        add(m_make, "EffectiveMaxAp", mn.EffectiveMaxAp);
        add(m_make, "LensIDNumber", mn.LensIDNumber);
        add(m_make, "LensFStops", mn.LensFStops);
        add(m_make, "MCUVersion", mn.MCUVersion);
        add(m_make, "LensType", mn.LensType);
    }
    if (Strutil::iequals(m_make, "DNG")) {
        auto const& mn(m_processor->imgdata.lens.dng);
        MAKER(MaxAp4MaxFocal, 0.0f);
        MAKER(MaxAp4MinFocal, 0.0f);
        MAKER(MaxFocal, 0.0f);
        MAKER(MinFocal, 0.0f);
    }
}



void
RawInput::get_shootinginfo()
{
    auto const& mn(m_processor->imgdata.shootinginfo);
    MAKER(DriveMode, -1);
    MAKER(FocusMode, -1);
    MAKER(MeteringMode, -1);
    MAKERF(AFPoint);
    MAKER(ExposureMode, -1);
    MAKERF(ImageStabilization);
    MAKER(BodySerial, 0);
    MAKER(InternalBodySerial, 0);
}



void
RawInput::get_colorinfo()
{
    add("raw", "pre_mul",
        cspan<float>(&(m_processor->imgdata.color.pre_mul[0]),
                     &(m_processor->imgdata.color.pre_mul[4])),
        false, 0.f);
    add("raw", "cam_mul",
        cspan<float>(&(m_processor->imgdata.color.cam_mul[0]),
                     &(m_processor->imgdata.color.cam_mul[4])),
        false, 0.f);
    add("raw", "rgb_cam",
        cspan<float>(&(m_processor->imgdata.color.rgb_cam[0][0]),
                     &(m_processor->imgdata.color.rgb_cam[2][4])),
        false, 0.f);
    add("raw", "cam_xyz",
        cspan<float>(&(m_processor->imgdata.color.cam_xyz[0][0]),
                     &(m_processor->imgdata.color.cam_xyz[3][3])),
        false, 0.f);

    {
        float wb[4];
        wb[0] = m_processor->imgdata.color.cam_mul[0];
        wb[1] = m_processor->imgdata.color.cam_mul[1];
        wb[2] = m_processor->imgdata.color.cam_mul[2];
        wb[3] = m_processor->imgdata.color.cam_mul[3];

        float scale = wb[1];

        if (wb[3] == 0)
            wb[3] = wb[1];
        else
            scale = (scale + wb[3]) * 0.5f;

        if (scale != 0) {
            wb[0] /= scale;
            wb[1] /= scale;
            wb[2] /= scale;
            wb[3] /= scale;
        }

        add("raw", "WhiteBalance", cspan<float>(wb), false, 0.f);
    }

    if (m_processor->imgdata.idata.dng_version) {
        add("raw", "dng:version", m_processor->imgdata.idata.dng_version);

        auto const& c = m_processor->imgdata.rawdata.color;
        add("raw", "dng:baseline_exposure", c.dng_levels.baseline_exposure);

        for (int i = 0; i < 2; i++) {
            std::string index = std::to_string(i + 1);
            add("raw", "dng:calibration_illuminant" + index,
                c.dng_color[i].illuminant);

            add("raw", "dng:color_matrix" + index,
                cspan<float>(&(c.dng_color[i].colormatrix[0][0]),
                             &(c.dng_color[i].colormatrix[3][3])),
                false, 0.f);

            add("raw", "dng:camera_calibration" + index,
                cspan<float>(&(c.dng_color[i].calibration[0][0]),
                             &(c.dng_color[i].calibration[3][4])),
                false, 0.f);
        }
    }
}



bool
RawInput::close()
{
    close_libraw();
    m_proxy_data.clear();
    m_proxy_data.shrink_to_fit();
    ioproxy_clear();
    return true;
}



void
RawInput::close_libraw()
{
    if (m_image) {
        LibRaw::dcraw_clear_mem(m_image);
        m_image = nullptr;
    }

    if (m_thumb) {
        LibRaw::dcraw_clear_mem(m_thumb);
        m_thumb = nullptr;
    }

    m_processor.reset();
    m_unpacked = false;
    m_process  = true;
}



bool
RawInput::do_unpack()
{
    if (m_unpacked)
        return true;

    // We need to unpack but we didn't when we opened the file. Close and
    // re-open with unpack (from the same IOProxy, if there is one).
    ImageSpec oldspec = m_spec;
    close_libraw();
    if (!open_raw(true, false, m_filename, m_config))
        return false;
    m_unpacked = true;
    // Re-opening rebuilt m_spec from LibRaw's post-unpack sizes, but the
    // caller already sized its buffer from the spec we advertised at open
    // time. Refuse to read into it if the pixel layout moved underneath us.
    if (m_spec.width != oldspec.width || m_spec.height != oldspec.height
        || m_spec.nchannels != oldspec.nchannels
        || m_spec.format != oldspec.format) {
        errorfmt("Image dimensions of \"{}\" changed after unpacking",
                 m_filename);
        return false;
    }
    return true;
}



bool
RawInput::do_process()
{
    if (!m_image) {
        int ret = m_processor->dcraw_process();
        if (ret != LIBRAW_SUCCESS) {
            errorfmt("Processing image failed, {}", libraw_errmsg(ret));
            return false;
        }

        m_image = m_processor->dcraw_make_mem_image(&ret);
        if (!m_image) {
            errorfmt("LibRaw failed to create in memory image ({})",
                     libraw_errmsg(ret));
            return false;
        }

        if (m_image->type != LIBRAW_IMAGE_BITMAP) {
            errorfmt("LibRaw did not return expected image type");
            LibRaw::dcraw_clear_mem(m_image);
            m_image = nullptr;
            return false;
        }
        if (m_image->colors != m_spec.nchannels
            || m_image->width != m_spec.width
            || m_image->height != m_spec.height) {
            errorfmt(
                "LibRaw returned a {}x{}x{} image that does not match the {}x{}x{} spec of \"{}\"",
                m_image->width, m_image->height, m_image->colors, m_spec.width,
                m_spec.height, m_spec.nchannels, m_filename);
            // Do not keep the rejected image: a later read would take it for
            // a processed one and skip this check.
            LibRaw::dcraw_clear_mem(m_image);
            m_image = nullptr;
            return false;
        }
    }
    return true;
}



bool
RawInput::read_native_scanline(int subimage, int miplevel, int y, int /*z*/,
                               void* data)
{
    lock_guard lock(*this);
    if (!seek_subimage(subimage, miplevel))
        return false;

    if (y < 0 || y >= m_spec.height)  // out of range scanline
        return false;

    if (!m_unpacked && !do_unpack())
        return false;

    if (!m_process) {
        // The user has selected not to apply any debayering.

        if (m_processor->imgdata.rawdata.raw_image == nullptr) {
            errorfmt(
                "Raw undebayered data is not available for this file \"{}\"",
                m_filename);
            return false;
        }

        // The raw_image buffer holds the unrotated sensor grid, including the
        // junk pixels around the margins that the visible image excludes, so
        // we must map each output pixel back to its sensor location the same
        // way LibRaw's own flip_index() does: bit 2 transposes, bit 1 mirrors
        // vertically, bit 0 mirrors horizontally.
        auto& sizes             = m_processor->imgdata.sizes;
        const int flip          = sizes.flip;
        const int64_t raw_width = sizes.raw_width;
        // Extents of the image prior to the bit-2 transpose.
        const int64_t iwidth  = (flip & 4) ? m_spec.height : m_spec.width;
        const int64_t iheight = (flip & 4) ? m_spec.width : m_spec.height;
        // Nothing but the header says the image extents fit in the sensor data
        // LibRaw unpacked, so bound the largest index we can touch before
        // indexing anything. LibRaw always allocates at least raw_width by
        // raw_height samples for raw_image.
        const int64_t maxindex = raw_width * (sizes.top_margin + iheight - 1)
                                 + sizes.left_margin + iwidth - 1;
        if (maxindex >= raw_width * int64_t(sizes.raw_height)) {
            errorfmt(
                "Corrupt raw file \"{}\": the {}x{} image does not fit in the {}x{} sensor data",
                m_filename, iwidth, iheight, sizes.raw_width, sizes.raw_height);
            return false;
        }
        const uint16_t* raw_image = m_processor->imgdata.rawdata.raw_image
                                    + raw_width * sizes.top_margin
                                    + sizes.left_margin;

        if (flip == 0) {
            // Unrotated: the scanline is contiguous in the raw buffer.
            convert_pixel_values(TypeDesc::UINT16, raw_image + raw_width * y,
                                 m_spec.format, data, m_spec.width);
        } else {
            // Any other rotation makes the output scanline run perpendicular
            // to, or backwards along, the raw data, so gather it first.
            auto buffer = std::make_unique<uint16_t[]>(m_spec.width);
            for (int64_t x = 0; x < m_spec.width; ++x) {
                int64_t r = (flip & 4) ? x : y;
                int64_t c = (flip & 4) ? y : x;
                if (flip & 2)
                    r = iheight - 1 - r;
                if (flip & 1)
                    c = iwidth - 1 - c;
                buffer[x] = raw_image[raw_width * r + c];
            }
            convert_pixel_values(TypeDesc::UINT16, buffer.get(), m_spec.format,
                                 data, m_spec.width);
        }
        return true;
    }

    // Check the state of the internal RAW reader.
    // Have to load the entire image at once, so only do this once
    if (!m_image) {
        if (!do_process()) {
            return false;
        }
    }

    imagesize_t length = imagesize_t(m_spec.width)
                         * m_image->colors;  // Should always be 3 colors

    // The caller's buffer is sized from m_spec, and m_image is whatever LibRaw
    // decided to hand back; neither may be overrun if the two disagree.
    if (m_image->colors > m_spec.nchannels
        || (length * (y + 1)) * sizeof(uint16_t) > m_image->data_size) {
        errorfmt(
            "LibRaw returned a {}x{}x{} image that does not match the {}x{}x{} spec of \"{}\"",
            m_image->width, m_image->height, m_image->colors, m_spec.width,
            m_spec.height, m_spec.nchannels, m_filename);
        return false;
    }

    // Because we are reading UINT16's, we need to cast m_image->data
    unsigned short* scanline = &(((unsigned short*)m_image->data)[length * y]);

    // Copy or convert pixels from libraw to oiio
    convert_pixel_values(TypeDesc::UINT16, scanline, m_spec.format, data,
                         length);

    // Check if we need to balance any clamped values (implies HALF output)
    if (m_do_balance_clamped) {
        half* dst         = static_cast<half*>(data);
        auto balance_func = [&](half& f) -> half {
            return std::min((float)f, m_balanced_max);
        };
        std::transform(dst, dst + length, dst, balance_func);
    }

    // Perform any scene linear scaling (implies HALF output)
    if (m_do_scene_linear_scale) {
        float scale_value = m_camera_to_scene_linear_scale;

        // In any mode other than Clip highlights, LibRAW refuses
        // to multiply the image values to the correct level.
        // Perform that conversion here as the user requested
        // scene linear values directly.
        if (m_processor->imgdata.params.highlight != 0 /*Clip*/) {
            //TODO: Find this number
            scale_value *= 2.5f;
        }

        half* dst       = static_cast<half*>(data);
        auto scale_func = [&](half& f) -> half {
            return (float)f * scale_value;
        };
        std::transform(dst, dst + length, dst, scale_func);
    }
    return true;
}



template<typename... Args>
void
thumb_errorfmt(const RawInput* input, int subimage, const char* format,
               const Args&... args)
{
    std::string fmt = "Failed to extract thumbnail at index "
                      + std::to_string(subimage) + ": " + format + ".";
    input->errorfmt(fmt.c_str(), args...);
}

bool
RawInput::get_thumbnail(ImageBuf& thumb, int subimage)
{
    if (m_processor == nullptr) {
        thumb_errorfmt(this, m_thumb_index,
                       "ImageInput hasn't been initialised properly");
        return false;
    }

    int errcode;
    if (m_thumb_index == -1)
        errcode = m_processor->unpack_thumb();
    else
        errcode = m_processor->unpack_thumb_ex(m_thumb_index);

    if (errcode != 0) {
        if (errcode != LIBRAW_REQUEST_FOR_NONEXISTENT_THUMBNAIL)
            thumb_errorfmt(this, m_thumb_index, "unpack_thumb_ex error ({})",
                           libraw_errmsg(errcode));
        return false;
    }

    std::unique_ptr<libraw_processed_image_t, void (*)(libraw_processed_image_t*)>
        m_thumb(m_processor->dcraw_make_mem_thumb(&errcode),
                LibRaw::dcraw_clear_mem);
    if (m_thumb == nullptr) {
        thumb_errorfmt(this, subimage, "dcraw_make_mem_thumb error ({})",
                       libraw_errmsg(errcode));
        return false;
    }

    std::string image_type;
    if (m_thumb->type == LibRaw_image_formats::LIBRAW_IMAGE_JPEG)
        image_type = "jpeg";
    else if (m_thumb->type == LibRaw_image_formats::LIBRAW_IMAGE_BITMAP)
        image_type = "bmp";
#if LIBRAW_VERSION >= LIBRAW_MAKE_VERSION(0, 22, 0)
    else if (m_thumb->type == LibRaw_image_formats::LIBRAW_IMAGE_JPEGXL)
        image_type = "jpegxl";
    else if (m_thumb->type == LibRaw_image_formats::LIBRAW_IMAGE_H265)
        image_type = "h265";
#endif

    if (image_type == "h265") {
        thumb_errorfmt(this, m_thumb_index,
                       "h265 thumbnails are not supported yet");
        return false;
    }

    if (image_type.empty()) {
        thumb_errorfmt(this, m_thumb_index, "unknown image type {}",
                       static_cast<int>(m_thumb->type));
        return false;
    }

    if (image_type == "bmp") {
        size_t data_size = size_t(m_thumb->width) * size_t(m_thumb->height)
                           * size_t(m_thumb->colors);
        if (data_size == 0 || data_size != m_thumb->data_size
            || m_thumb->colors > 4)
            return false;

        ImageSpec image_spec(m_thumb->width, m_thumb->height, m_thumb->colors,
                             TypeDesc::UCHAR);
        thumb.reset(image_spec);
        thumb.set_pixels(thumb.roi_full(), TypeDesc::UCHAR, m_thumb->data);
    } else {
        auto image_input = OIIO::ImageInput::create(image_type, false);
        if (image_input == nullptr) {
            thumb_errorfmt(this, m_thumb_index,
                           "OIIO::ImageInput::create(\"{}\") error",
                           image_type);
            return false;
        }

        Filesystem::IOMemReader proxy(m_thumb->data, m_thumb->data_size);
        bool result = image_input->valid_file(&proxy);
        if (!result) {
            thumb_errorfmt(this, m_thumb_index,
                           "the thumbnail is not a valid image of type \"{}\"",
                           image_type);
            return false;
        }

        ImageSpec temp_spec, image_spec;
        Filesystem::IOProxy* pp = &proxy;
        temp_spec.attribute("oiio:ioproxy", TypeDesc::PTR, &pp);

        result = image_input->open("", image_spec, temp_spec);
        if (!result) {
            thumb_errorfmt(
                this, m_thumb_index,
                "failed to initialise an ImageInput object with the thumbnail"
                " data");
            return false;
        }

        thumb.reset(image_spec);
        result = image_input->read_image(0, 0, 0, image_spec.nchannels,
                                         image_spec.format,
                                         thumb.localpixels());
        if (!result) {
            thumb_errorfmt(
                this, m_thumb_index,
                "failed to initialise an ImageInput object of type \"{}\" with"
                " the thumbnail data",
                image_type);
            image_input->close();
            return false;
        }
        image_input->close();
    }

    return true;
}

OIIO_PLUGIN_NAMESPACE_END
