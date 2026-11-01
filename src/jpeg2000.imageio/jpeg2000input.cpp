// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <algorithm>
#include <cstdio>
#include <vector>

#include <openjpeg.h>
#include <opj_config.h>

#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/sysutil.h>
#include <OpenImageIO/tiffutils.h>

#ifdef USE_OPENJPH
#    include <openjph/ojph_codestream.h>
#    include <openjph/ojph_file.h>
OIIO_PRAGMA_WARNING_PUSH
OIIO_GCC_PRAGMA(GCC diagnostic ignored "-Wdelete-incomplete")
#    include <openjph/ojph_mem.h>
OIIO_PRAGMA_WARNING_POP
#    include <openjph/ojph_message.h>
#    include <openjph/ojph_params.h>
#    include <openjph/ojph_version.h>
#endif

#ifndef OIIO_OPJ_VERSION
#    if defined(OPJ_VERSION_MAJOR)
// OpenJPEG >= 2.1 defines these symbols
#        define OIIO_OPJ_VERSION                                 \
            (OPJ_VERSION_MAJOR * 10000 + OPJ_VERSION_MINOR * 100 \
             + OPJ_VERSION_BUILD)
#    else
// Older, assume it's the minimum of 2.0
#        define OIIO_OPJ_VERSION 20000
#    endif
#endif


OIIO_PLUGIN_NAMESPACE_BEGIN

namespace {


// TODO(sergey): This actually a straight duplication from the png reader,
// consider de-duplicating the code somehow?
template<class T>
void
j2k_associateAlpha(T* data, int size, int channels, int alpha_channel,
                   float gamma)
{
    T max = std::numeric_limits<T>::max();
    if (gamma == 1) {
        for (int x = 0; x < size; ++x, data += channels)
            for (int c = 0; c < channels; c++)
                if (c != alpha_channel) {
                    unsigned int f = data[c];
                    data[c]        = (f * data[alpha_channel]) / max;
                }
    } else {  //With gamma correction
        float inv_max = 1.0 / max;
        for (int x = 0; x < size; ++x, data += channels) {
            float alpha_associate = pow(data[alpha_channel] * inv_max, gamma);
            // We need to transform to linear space, associate the alpha, and
            // then transform back.  That is, if D = data[c], we want
            //
            // D' = max * ( (D/max)^(1/gamma) * (alpha/max) ) ^ gamma
            //
            // This happens to simplify to something which looks like
            // multiplying by a nonlinear alpha:
            //
            // D' = D * (alpha/max)^gamma
            for (int c = 0; c < channels; c++)
                if (c != alpha_channel)
                    data[c] = static_cast<T>(data[c] * alpha_associate);
        }
    }
}

}  // namespace



#ifdef USE_OPENJPH
// A wrapper for ojph::infile_base to use OIIO's IOProxy
class jph_infile : public ojph::infile_base {
private:
    Filesystem::IOProxy* ioproxy;

public:
    jph_infile(Filesystem::IOProxy* iop) { ioproxy = iop; }
    ~jph_infile()
    {
        // if (ioproxy != NULL)
        //   ioproxy->close();
    }

    //read reads size bytes, returns the number of bytes read
    size_t read(void* ptr, size_t size) { return ioproxy->read(ptr, size); }
    //seek returns 0 on success
    int seek(ojph::si64 offset, enum infile_base::seek origin)
    {
        return ioproxy->seek(offset, origin);
    }
    ojph::si64 tell() { return ioproxy->tell(); };
    bool eof()
    {
        int64_t pos = ioproxy->tell();
        if (pos < 0)
            return false;  // Error condition, not EOF
        return pos == static_cast<int64_t>(ioproxy->size());
    }
    void close()
    {
        ioproxy->close();
        ioproxy = NULL;
    };
};
#endif



class Jpeg2000Input final : public ImageInput {
public:
    Jpeg2000Input() { init(); }
    ~Jpeg2000Input() override { close(); }
    const char* format_name(void) const override { return "jpeg2000"; }
    int supports(string_view feature) const override
    {
        return feature == "ioproxy";
        // FIXME: we should support Exif/IPTC, but currently don't.
    }
    bool valid_file(Filesystem::IOProxy* ioproxy) const override;
    bool open(const std::string& name, ImageSpec& spec) override;
    bool open(const std::string& name, ImageSpec& newspec,
              const ImageSpec& config) override;
    bool close(void) override;
    bool read_native_scanline(int subimage, int miplevel, int y, int z,
                              void* data) override;

private:
    std::string m_filename;
    std::vector<int> m_bpp;  // per channel bpp
    opj_image_t* m_image;
    opj_codec_t* m_codec;
    opj_stream_t* m_stream;
    bool m_keep_unassociated_alpha;  // Do not convert unassociated alpha

    void init(void);

    static bool is_jp2_header(const uint8_t header[12]);
    static bool is_j2k_header(const uint8_t header[5]);

    opj_codec_t* create_decompressor();
    void destroy_decompressor();

    void destroy_stream()
    {
        if (m_stream) {
            opj_stream_destroy(m_stream);
            m_stream = NULL;
        }
    }

    template<typename T> void copy_scanline(int y, int z, void* data);

    uint16_t baseTypeConvertU10ToU16(int src)
    {
        return (uint16_t)((src << 6) | (src >> 4));
    }

    uint16_t baseTypeConvertU12ToU16(int src)
    {
        return (uint16_t)((src << 4) | (src >> 8));
    }

    template<typename T> void yuv_to_rgb(T* p_scanline)
    {
        for (int x = 0, i = 0; x < m_spec.width; ++x, i += m_spec.nchannels) {
            float y = convert_type<T, float>(p_scanline[i + 0]);
            float u = convert_type<T, float>(p_scanline[i + 1]) - 0.5f;
            float v = convert_type<T, float>(p_scanline[i + 2]) - 0.5f;
            float r = y + 1.402 * v;
            float g = y - 0.344 * u - 0.714 * v;
            float b = y + 1.772 * u;
            p_scanline[i + 0] = convert_type<float, T>(r);
            p_scanline[i + 1] = convert_type<float, T>(g);
            p_scanline[i + 2] = convert_type<float, T>(b);
        }
    }

    void setup_event_mgr(opj_codec_t* codec)
    {
        opj_set_error_handler(codec, openjpeg_error_callback, this);
        opj_set_warning_handler(codec, openjpeg_dummy_callback, NULL);
        opj_set_info_handler(codec, openjpeg_dummy_callback, NULL);
    }

    static OPJ_SIZE_T StreamRead(void* p_buffer, OPJ_SIZE_T p_nb_bytes,
                                 void* p_user_data)
    {
        auto in = static_cast<Jpeg2000Input*>(p_user_data);
        auto r  = in->ioproxy()->read(p_buffer, p_nb_bytes);
        return r ? OPJ_SIZE_T(r) : OPJ_SIZE_T(-1);
    }

    static OPJ_BOOL StreamSeek(OPJ_OFF_T p_nb_bytes, void* p_user_data)
    {
        auto in = static_cast<Jpeg2000Input*>(p_user_data);
        return in->ioseek(p_nb_bytes, SEEK_SET);
    }

    static OPJ_OFF_T StreamSkip(OPJ_OFF_T p_nb_bytes, void* p_user_data)
    {
        auto in = static_cast<Jpeg2000Input*>(p_user_data);
        return in->ioseek(p_nb_bytes, SEEK_CUR) ? p_nb_bytes : OPJ_SIZE_T(-1);
    }

    static void StreamFree(void* p_user_data) {}

    static void openjpeg_error_callback(const char* msg, void* data)
    {
        if (ImageInput* input = (ImageInput*)data) {
            input->errorfmt("{}",
                            msg && msg[0] ? msg : "Unknown OpenJpeg error");
        }
    }

    static void openjpeg_dummy_callback(const char* /*msg*/, void* /*data*/) {}

#ifdef USE_OPENJPH

private:                               // OJPH code
    bool ojph_read_header();           // Read the header and set up the spec
    bool ojph_read_image();            // We need to read the image once.
    bool ojph_image_read = false;      // Have we read the image yet?
    bool ojph_reader     = false;      // Are we using the ojph reader?
    std::vector<unsigned char> m_buf;  // Buffer the image pixels
    int buffer_bpp;                    // Bytes per pixel in the buffer
    ojph::codestream codestream;       // The HTJ2K codestream
    std::unique_ptr<jph_infile> m_jphinfile;
#endif
};


// Obligatory material to make this a recognizable imageio plugin
OIIO_PLUGIN_EXPORTS_BEGIN

OIIO_EXPORT int jpeg2000_imageio_version = OIIO_PLUGIN_VERSION;
OIIO_EXPORT const char*
jpeg2000_imageio_library_version()
{
    return ustring::fmtformat("OpenJpeg {}", opj_version()).c_str();
}
OIIO_EXPORT ImageInput*
jpeg2000_input_imageio_create()
{
    return new Jpeg2000Input;
}
OIIO_EXPORT const char* jpeg2000_input_extensions[] = { "jp2", "j2k",
#ifdef USE_OPENJPH
                                                        "j2c",
#endif
                                                        nullptr };

OIIO_PLUGIN_EXPORTS_END


void
Jpeg2000Input::init(void)
{
    m_image                   = NULL;
    m_codec                   = NULL;
    m_stream                  = NULL;
    m_keep_unassociated_alpha = false;
#ifdef USE_OPENJPH
    m_jphinfile.reset();
#endif
    ioproxy_clear();
}



bool
Jpeg2000Input::valid_file(Filesystem::IOProxy* ioproxy) const
{
    if (!ioproxy || ioproxy->mode() != Filesystem::IOProxy::Mode::Read)
        return false;

    uint8_t header[12];
    auto r = ioproxy->pread(header, sizeof(header), 0);
    if (r != sizeof(header)) {
        return false;
    }
    return is_jp2_header(header) || is_j2k_header(header);
}

#ifdef USE_OPENJPH

// Convert a 32-bit signed integer to a 16-bit signed integer, with special
// handling for special numbers (NaN, Infinity, etc.) if requested.
ojph::si16
convert_si32_to_si16(const ojph::si32 si32_value,
                     bool convert_special_numbers_to_finite_numbers = false)
{
    if (si32_value > INT16_MAX)
        return INT16_MAX;
    else if (si32_value < INT16_MIN)
        return INT16_MIN;
    else if (true == convert_special_numbers_to_finite_numbers) {
        const ojph::si16 si16_value = (ojph::si16)si32_value;
        half half_value;
        half_value.setBits(si16_value);
        if (half_value.isFinite())
            return si16_value;

        // handle non-real number to real-number mapping
        if (half_value.isNan())
            half_value = 0.0f;
        else if (half_value.isInfinity() && !half_value.isNegative())
            half_value = HALF_MAX;
        else if (half_value.isInfinity() && half_value.isNegative())
            half_value = -1.0f * HALF_MAX;

        return half_value.bits();
    } else
        return (ojph::si16)si32_value;
}



// Bounds, from the SIZ/COD/COC markers, on the memory OpenJPH's
// codestream::create() allocates for a tile and block layout, none of which
// depends on the file size.
//
// `min_bytes` is the least a valid file with this layout can hold: every tile
// needs at least a 14-byte SOT+SOD, and every precinct of each component and
// resolution at least a 1-byte packet. The precincts are counted over the
// whole image with plain dyadic decomposition, so this never errs high.
//
// `cb_bytes` estimates the sample buffer OpenJPH allocates for each codeblock
// column of every subband (rows padded to 16 samples of up to 64 bits),
// whatever the band's height, so even a valid file can make it huge, e.g.
// with a single long row and tall, narrow codeblocks. It uses the full tile
// size for every band, so it errs high, even with DFS.
//
// Needs the per-component (COC) getters from OpenJPH 0.31; older versions
// skip the check.
static void
ojph_layout_bounds(ojph::codestream& codestream, uint64_t& min_bytes,
                   uint64_t& cb_bytes)
{
    min_bytes = cb_bytes = 0;
#    if OPENJPH_VERSION_MAJOR > 0 || OPENJPH_VERSION_MINOR >= 31
    ojph::param_siz siz = codestream.access_siz();
    ojph::param_cod cod = codestream.access_cod();
    ojph::point extent  = siz.get_image_extent();
    ojph::point offset  = siz.get_image_offset();
    ojph::point toffset = siz.get_tile_offset();
    ojph::size tsize    = siz.get_tile_size();
    if (!tsize.w || !tsize.h || extent.x <= offset.x || extent.y <= offset.y
        || extent.x <= toffset.x || extent.y <= toffset.y)
        return;
    auto ceil_div = [](uint64_t n, uint64_t d) { return (n + d - 1) / d; };
    // Most blocks of size 2^lg that n > 0 samples can straddle
    auto straddle = [](uint64_t n, int lg) {
        return ((n + (uint64_t(1) << lg) - 2) >> lg) + 1;
    };
    auto add = [](uint64_t& total, uint64_t bytes) {
        total += std::min(bytes, UINT64_MAX - total);
    };
    uint64_t ntiles   = clamped_mult64(ceil_div(extent.x - toffset.x, tsize.w),
                                       ceil_div(extent.y - toffset.y, tsize.h));
    uint64_t tw       = std::min(tsize.w, extent.x - offset.x);
    min_bytes         = clamped_mult64(ntiles, 14);
    uint64_t per_tile = 0;
    for (uint32_t c = 0, n = siz.get_num_components(); c < n; ++c) {
        ojph::point ds   = siz.get_downsampling(c);
        uint64_t dsx     = std::max(ds.x, 1u);
        uint64_t dsy     = std::max(ds.y, 1u);
        int levels       = int(cod.get_num_decompositions(c));
        ojph::size logcb = cod.get_log_block_dims(c);
        for (int r = 0; r <= levels; ++r) {
            ojph::size logpp = cod.get_log_precinct_size(c, r);
            // Resolution r of the image spans [ceil(offset / s),
            // ceil(extent / s)), where s = downsampling * 2^(levels - r).
            uint64_t sx = dsx << (levels - r);
            uint64_t sy = dsy << (levels - r);
            uint64_t rw = ceil_div(extent.x, sx) - ceil_div(offset.x, sx);
            uint64_t rh = ceil_div(extent.y, sy) - ceil_div(offset.y, sy);
            add(min_bytes,
                clamped_mult64(ceil_div(rw, uint64_t(1) << logpp.w),
                               ceil_div(rh, uint64_t(1) << logpp.h)));
            // Codeblocks of bands of r > 0 are capped at half a precinct.
            uint32_t off = r > 0;
            int xcb      = int(logpp.w >= off ? std::min(logcb.w, logpp.w - off)
                                              : logcb.w);
            int ycb      = int(logpp.h >= off ? std::min(logcb.h, logpp.h - off)
                                              : logcb.h);
            uint64_t stride = ((uint64_t(1) << xcb) + 15) & ~uint64_t(15);
            uint64_t cols   = straddle(ceil_div(tw, dsx), xcb);
            add(per_tile,
                clamped_mult64(r ? 3 : 1,
                               clamped_mult64(cols, (stride * 8) << ycb)));
        }
    }
    cb_bytes = clamped_mult64(ntiles, per_tile);
#    endif
}



bool
Jpeg2000Input::ojph_read_header()
{
    ojph::param_siz siz = codestream.access_siz();
    int ch              = siz.get_num_components();
    const int w    = int(siz.get_image_extent().x - siz.get_image_offset().x);
    const int h    = int(siz.get_image_extent().y - siz.get_image_offset().y);
    TypeDesc dtype = TypeDesc::UINT8;

    if (ch < 1) {
        errorfmt("No components in HTJ2K codestream");
        close();
        return false;
    }
    // A component may be empty even when the image is not, and OpenJPH would
    // spin pulling past it. With a color transform, OpenJPH decodes in
    // interleaved order, which needs every component to be the same size.
    for (uint32_t c = 0, n = uint32_t(ch); c < n; ++c) {
        if (!siz.get_recon_width(c) || !siz.get_recon_height(c)) {
            errorfmt("HTJ2K component {} is empty", c);
            close();
            return false;
        }
        if (!codestream.is_planar()
            && (siz.get_downsampling(c).x != siz.get_downsampling(0).x
                || siz.get_downsampling(c).y != siz.get_downsampling(0).y)) {
            errorfmt("HTJ2K color transform with unequal component "
                     "subsampling is not supported");
            close();
            return false;
        }
    }
#    if OPENJPH_VERSION_MAJOR == 0 && OPENJPH_VERSION_MINOR < 27
    // OpenJPH before 0.27 crashes pulling a tile-component with no columns,
    // as happens where tiles are narrower than a component's horizontal
    // subsampling. (Tile rows with no samples are skipped by every version.)
    // Tiles at least as wide as the subsampling can only be empty at the
    // edges, so check those. Narrower tiles hold at most one column each, so
    // all are nonempty only if there are as many sample columns as tiles.
    auto tiles_nonempty = [](uint64_t off, uint64_t ext, uint64_t toff,
                             uint64_t tsz, uint64_t ds) {
        if (!tsz || ext <= off || ext <= toff)
            return false;
        auto samples = [ds](uint64_t a, uint64_t b) {
            return (b + ds - 1) / ds - (a + ds - 1) / ds;
        };
        uint64_t ntiles = (ext - toff + tsz - 1) / tsz;
        uint64_t first  = std::max(off, toff);
        uint64_t last   = toff + (ntiles - 1) * tsz;
        if (tsz < ds)
            return samples(first, ext) == ntiles;
        return samples(first, std::min(ext, toff + tsz))
               && samples(std::max(off, last), ext);
    };
    for (uint32_t c = 0, n = uint32_t(ch); c < n; ++c) {
        if (!tiles_nonempty(siz.get_image_offset().x, siz.get_image_extent().x,
                            siz.get_tile_offset().x, siz.get_tile_size().w,
                            std::max(siz.get_downsampling(c).x, 1u))) {
            errorfmt("HTJ2K component {} has no samples in some tile, which "
                     "OpenJPH before 0.27 cannot decode",
                     c);
            close();
            return false;
        }
    }
#    endif
    if (ch > 4)
        ch = 4;  // Only do the first 4 channels.
    m_bpp.resize(ch);

    for (int c = 0; c < ch; c++) {
        switch (siz.get_bit_depth(c)) {
        case 8:
            dtype    = TypeDesc::UINT8;
            m_bpp[c] = 1;
            break;
        case 10:
        case 12:
        case 16:
            m_bpp[c] = 2;
            dtype    = TypeDesc::UINT16;
            break;
        case 32:
            m_bpp[c] = 4;
            dtype    = TypeDesc::UINT;
            break;
        default:
            errorfmt("Unsupported bit depth {} for channel {}",
                     siz.get_bit_depth(c), c);
            close();
            return false;
        }
        if (m_bpp[c] != m_bpp[0]) {
            errorfmt("All channels need to be the same bitdepth");
            close();
            return false;
        }
    }

    m_spec = ImageSpec(w, h, ch, dtype);

    // The dimensions come straight from the SIZ marker, and ojph_read_image()
    // allocates the whole image up front, so the size has to be vetted here --
    // the guards on the OpenJPEG path below do not run for HTJ2K files.
    // OpenJPH's own working memory can also dwarf the pixels, so vet that.
    const uint64_t filesize = ioproxy() ? ioproxy()->size() : 0;
    if (!check_open(m_spec, { 0, std::numeric_limits<int>::max(), 0,
                              std::numeric_limits<int>::max(), 0, 1, 0, 4 })
        || !check_compression_ratio(m_spec, filesize)) {
        close();
        return false;
    }
    uint64_t min_bytes, cb_bytes;
    ojph_layout_bounds(codestream, min_bytes, cb_bytes);
    if (filesize && min_bytes > filesize) {
        errorfmt(
            "{} header's tile and precinct layout needs at least {} bytes, but the file is only {} bytes; probably a corrupt or malicious header",
            format_name(), min_bytes, filesize);
        close();
        return false;
    }
    if (!check_compression_ratio(cb_bytes, filesize)) {
        close();
        return false;
    }

    m_spec.default_channel_names();
    m_spec.attribute("oiio:BitsPerSample", siz.get_bit_depth(0));
    m_spec.set_colorspace("srgb_rec709_scene");

    return true;
}



bool
Jpeg2000Input::ojph_read_image()
{
    buffer_bpp          = m_bpp[0];
    int w               = m_spec.width;
    int h               = m_spec.height;
    int ch              = m_spec.nchannels;
    ojph::param_siz siz = codestream.access_siz();

    const size_t bufsize
        = clamped_mult64(clamped_mult64(uint64_t(w), uint64_t(h)),
                         clamped_mult64(uint64_t(ch), uint64_t(buffer_bpp)));
    std::vector<int> colmap;
    try {
        m_buf.resize(bufsize);
        colmap.resize(size_t(w) * ch);
        codestream.create();
    } catch (const std::exception& e) {
        errorfmt("openjph exception {}", e.what());
        return false;
    }

    int file_bit_depth = siz.get_bit_depth(0);  // Assuming RGBA are the same.

    // Each component is pulled at its own (possibly subsampled) size, and
    // each sample is replicated over the full-resolution pixels it covers.
    const int64_t x0 = siz.get_image_offset().x;
    const int64_t y0 = siz.get_image_offset().y;
    for (int c = 0; c < ch; ++c) {
        const int64_t dx  = std::max(siz.get_downsampling(c).x, 1u);
        const int64_t cx0 = (x0 + dx - 1) / dx;
        const int cw      = int(siz.get_recon_width(c));
        for (int x = 0; x < w; ++x)
            colmap[size_t(c) * w + x] = int(
                std::clamp<int64_t>((x0 + x) / dx - cx0, 0, cw - 1));
    }

    auto pull = [&](int c) -> const ojph::line_buf* {
        ojph::ui32 comp_num  = 0;
        ojph::line_buf* line = nullptr;
        try {
            line = codestream.pull(comp_num);
        } catch (const std::exception& e) {
            errorfmt("openjph exception {}", e.what());
        }
        if (!line || !line->i32 || int(comp_num) != c
            || (c < ch && line->size < siz.get_recon_width(c))) {
            if (!has_error())
                errorfmt("Could not pull HTJ2K scanline");
            return nullptr;
        }
        return line;
    };

    // Store row r of component c into every image row it covers.
    auto store = [&](int c, int r, const ojph::line_buf* line) {
        const int64_t dy     = std::max(siz.get_downsampling(c).y, 1u);
        const int64_t cy0    = (y0 + dy - 1) / dy;
        const int chh        = int(siz.get_recon_height(c));
        int64_t ybegin       = r == 0 ? 0 : (cy0 + r) * dy - y0;
        int64_t yend         = r == chh - 1 ? h : (cy0 + r + 1) * dy - y0;
        ybegin               = std::clamp<int64_t>(ybegin, 0, h);
        yend                 = std::clamp<int64_t>(yend, ybegin, h);
        const ojph::si32* sp = line->i32;
        const int* cmap      = &colmap[size_t(c) * w];
        for (int64_t i = ybegin; i < yend; ++i) {
            const size_t pix = size_t(i) * w * ch + c;
            if (m_spec.format == TypeDesc::UINT8) {
                unsigned char* dout = &m_buf[pix];
                for (int j = 0; j < w; ++j, dout += ch)
                    *dout = sp[cmap[j]];
            } else if (m_spec.format == TypeDesc::UINT16) {
                unsigned short* dout = (unsigned short*)&m_buf[0] + pix;
                for (int j = 0; j < w; ++j, dout += ch)
                    *dout = bit_range_convert(sp[cmap[j]], file_bit_depth,
                                              buffer_bpp * 8);
            }
        }
    };

    // We are going to read the whole image into the buffer, since with openjph
    // its hard to easily grab part of the image.
    if (codestream.is_planar()) {
        for (int c = 0; c < ch; ++c) {
            for (int r = 0, chh = siz.get_recon_height(c); r < chh; ++r) {
                const ojph::line_buf* line = pull(c);
                if (!line)
                    return false;
                store(c, r, line);
            }
        }
    } else {
        // Interleaved order delivers a row of every component in turn, which
        // ojph_read_header() ensured all have the same size.
        const int ncomps = siz.get_num_components();
        for (int r = 0, chh = siz.get_recon_height(0); r < chh; ++r) {
            for (int c = 0; c < ncomps; ++c) {
                const ojph::line_buf* line = pull(c);
                if (!line)
                    return false;
                if (c < ch)
                    store(c, r, line);
            }
        }
    }

    ojph_image_read = true;
    return true;
}



// Custom OpenJPH error handler. OpenJPH requires the handler to throw; we
// turn every reported error into a std::runtime_error that open() catches so
// it can fall through to the OpenJPEG code path. The message text is not
// forwarded: relaying a va_list through another C-varargs call is undefined
// behavior, and OpenJPH's error stream is disabled process-wide anyway.
class Oiio_Reader_Error_handler final : public ojph::message_error {
public:
    void operator()(int error_code, const char* file_name, int line_num,
                    const char* /*fmt*/, ...) override
    {
        throw std::runtime_error(
            Strutil::format("ojph error 0x{:08X} at {}:{}", error_code,
                            file_name ? file_name : "", line_num));
    }
};


// OpenJPH's error handling is process-global: set_error_stream and
// configure_error write plain globals that every OpenJPH call reads. The
// handler must therefore outlive every OpenJPH call in the process --
// including scanline decodes that run long after open() returns -- and the
// globals must not be written while another thread is decoding. Install once,
// from a thread-safe static initializer, and never restore.
static void
ojph_install_error_handler()
{
    static const bool installed = []() {
        static Oiio_Reader_Error_handler handler;
        ojph::set_error_stream(nullptr);
        ojph::configure_error(&handler);
        return true;
    }();
    (void)installed;
}

#endif  // USE_OPENJPH

bool
Jpeg2000Input::open(const std::string& name, ImageSpec& p_spec)
{
    m_filename = name;

    if (!ioproxy_use_or_open(name))
        return false;

#ifdef USE_OPENJPH
    m_jphinfile.reset(new jph_infile(ioproxy()));
    ojph_reader = true;
    ojph_install_error_handler();

    try {
        codestream.read_headers(m_jphinfile.get());
        return ojph_read_header();
    } catch (const std::runtime_error& e) {
        ojph_reader = false;
        m_jphinfile.reset();
    }
#endif  // USE_OPENJPH

    ioseek(0);

    m_codec = create_decompressor();
    if (!m_codec) {
        errorfmt("Could not create Jpeg2000 stream decompressor");
        close();
        return false;
    }

    setup_event_mgr(m_codec);

    opj_dparameters_t parameters;
    opj_set_default_decoder_parameters(&parameters);
    opj_setup_decoder(m_codec, &parameters);

#if OIIO_OPJ_VERSION >= 20200
    // Set up multithread in OpenJPEG library -- added in OpenJPEG 2.2,
    // but it doesn't seem reliably safe until 2.4.
    int nthreads = threads();
    if (!nthreads)
        nthreads = OIIO::get_int_attribute("threads");
    opj_codec_set_threads(m_codec, nthreads);
#endif

    m_stream = opj_stream_default_create(true /* is_input */);
    if (!m_stream) {
        errorfmt("Could not create Jpeg2000 stream");
        close();
        return false;
    }

    opj_stream_set_user_data(m_stream, this, StreamFree);
    opj_stream_set_read_function(m_stream, StreamRead);
    opj_stream_set_seek_function(m_stream, StreamSeek);
    opj_stream_set_skip_function(m_stream, StreamSkip);
    opj_stream_set_user_data_length(m_stream, ioproxy()->size());
    // opj_stream_set_write_function(m_stream, StreamWrite);

    OIIO_ASSERT(m_image == nullptr);
    if (!opj_read_header(m_stream, m_codec, &m_image) || !m_image
        || has_error()) {
        if (!has_error())
            errorfmt("Could not read Jpeg2000 header");
        close();
        return false;
    }

    // Check the header-claimed size before the expensive opj_decode. Channel
    // count can still grow during decode (palette expansion), but that only
    // makes the image larger, so this is a safe lower-bound estimate.
    {
        int w = (m_image->x1 > m_image->x0) ? int(m_image->x1 - m_image->x0)
                                            : 0;
        int h = (m_image->y1 > m_image->y0) ? int(m_image->y1 - m_image->y0)
                                            : 0;
        uint32_t prov_prec = 0;
        for (uint32_t c = 0; c < m_image->numcomps; ++c)
            prov_prec = std::max(prov_prec, m_image->comps[c].prec);
        ImageSpec provspec(w, h, int(m_image->numcomps),
                           prov_prec <= 8 ? TypeDesc::UINT8 : TypeDesc::UINT16);
        provspec.full_width  = m_image->x1;
        provspec.full_height = m_image->y1;
        if (!check_open(provspec,
                        { 0, std::numeric_limits<int>::max(), 0,
                          std::numeric_limits<int>::max(), 0, 1, 0, 16384 })) {
            close();
            return false;
        }

        // Guard against decompression bombs / corrupt headers: a tiny
        // codestream claiming a multi-gigabyte image, which opj_decode
        // would then hang and allocate gigabytes trying to produce.
        imagesize_t filesize = ioproxy() ? ioproxy()->size() : 0;
        if (!check_compression_ratio(provspec, filesize)) {
            close();
            return false;
        }

        // Every tile needs at least one tile-part (a 14-byte SOT+SOD).
        if (opj_codestream_info_v2_t* cinfo = opj_get_cstr_info(m_codec)) {
            uint64_t min_bytes = uint64_t(cinfo->tw) * uint64_t(cinfo->th) * 14;
            opj_destroy_cstr_info(&cinfo);
            if (filesize && min_bytes > filesize) {
                errorfmt(
                    "{} header's tile layout needs at least {} bytes, but the file is only {} bytes; probably a corrupt or malicious header",
                    format_name(), min_bytes, filesize);
                close();
                return false;
            }
        }
    }

    if (!opj_decode(m_codec, m_stream, m_image) || has_error()) {
        if (!has_error())
            errorfmt("Could not decode Jpeg2000 data");
        close();
        return false;
    }
    destroy_decompressor();
    destroy_stream();

    // we support only one, three or four components in image (final only
    // after decode, since palette expansion can change it)
    const int channelCount = m_image->numcomps;
    if (channelCount != 1 && channelCount != 3 && channelCount != 4) {
        errorfmt(
            "Only images with one, three or four components are supported");
        close();
        return false;
    }

    // The JPEG2000 canvas (x0,y0)-(x1,y1) is the authoritative image size.
    // Each component samples that canvas at its own subsampling factor.
    const unsigned int canvas_w = (m_image->x1 > m_image->x0)
                                      ? m_image->x1 - m_image->x0
                                      : 0;
    const unsigned int canvas_h = (m_image->y1 > m_image->y0)
                                      ? m_image->y1 - m_image->y0
                                      : 0;
    for (int c = 0; c < channelCount; ++c) {
        const opj_image_comp_t& comp(m_image->comps[c]);
        if (!comp.data) {
            errorfmt("Could not read Jpeg2000 component, no channel data {}",
                     c);
            close();
            return false;
        }
        // Reject corrupt files whose component geometry is inconsistent with
        // the image canvas. A subsampling factor must be nonzero and cannot
        // exceed the canvas (a step larger than the whole image is not a real
        // image); such values otherwise inflate the derived ImageSpec far
        // beyond the actual canvas and lead to out-of-bounds reads of the
        // decoded component data.
        if (comp.dx == 0 || comp.dy == 0 || comp.dx > canvas_w
            || comp.dy > canvas_h) {
            errorfmt(
                "Invalid Jpeg2000 component {} subsampling {}x{} for {}x{} image",
                c, comp.dx, comp.dy, canvas_w, canvas_h);
            close();
            return false;
        }
    }

    unsigned int maxPrecision = 0;
    ROI datawindow;
    m_bpp.clear();
    m_bpp.reserve(channelCount);
    for (int i = 0; i < channelCount; i++) {
        const opj_image_comp_t& comp(m_image->comps[i]);
        m_bpp.push_back(comp.prec);
        maxPrecision = std::max(comp.prec, maxPrecision);
        ROI roichan(comp.x0, comp.x0 + comp.w * comp.dx, comp.y0,
                    comp.y0 + comp.h * comp.dy);
        datawindow = roi_union(datawindow, roichan);
    }
    TypeDesc format = (maxPrecision <= 8) ? TypeDesc::UINT8 : TypeDesc::UINT16;
    m_spec   = ImageSpec(datawindow.width(), datawindow.height(), channelCount,
                         format);
    m_spec.x = datawindow.xbegin;
    m_spec.y = datawindow.ybegin;
    m_spec.full_x      = m_image->x0;
    m_spec.full_y      = m_image->y0;
    m_spec.full_width  = m_image->x1;
    m_spec.full_height = m_image->y1;

    // Validation of resolution, now authoritative with the final channel count
    if (!check_open(m_spec,
                    { 0, std::numeric_limits<int>::max(), 0,
                      std::numeric_limits<int>::max(), 0, 1, 0, 16384 })) {
        close();
        return false;
    }

    m_spec.attribute("oiio:BitsPerSample", maxPrecision);
    m_spec.set_colorspace("srgb_rec709_scene");

    if (m_image->icc_profile_len && m_image->icc_profile_buf) {
        m_spec.attribute("ICCProfile",
                         TypeDesc(TypeDesc::UINT8, m_image->icc_profile_len),
                         m_image->icc_profile_buf);
        std::string errormsg;
        bool ok = decode_icc_profile(
            cspan<uint8_t>((const uint8_t*)m_image->icc_profile_buf,
                           m_image->icc_profile_len),
            m_spec, errormsg);
        if (!ok && OIIO::get_int_attribute("imageinput:strict")) {
            errorfmt("Possible corrupt file, could not decode ICC profile: {}\n",
                     errormsg);
            close();
            return false;
        }
    }

    p_spec = m_spec;
    return true;
}



bool
Jpeg2000Input::open(const std::string& name, ImageSpec& newspec,
                    const ImageSpec& config)
{
    // Check 'config' for any special requests
    if (config.get_int_attribute("oiio:UnassociatedAlpha", 0) == 1)
        m_keep_unassociated_alpha = true;
    ioproxy_retrieve_from_config(config);
    return open(name, newspec);
}



bool
Jpeg2000Input::read_native_scanline(int subimage, int miplevel, int y, int z,
                                    void* data)
{
    lock_guard lock(*this);
    if (!seek_subimage(subimage, miplevel))
        return false;
    if (y < m_spec.y || y >= m_spec.y + m_spec.height)
        return false;  // out of range scanline

#ifdef USE_OPENJPH
    if (ojph_reader) {
        if (!ojph_image_read && !ojph_read_image())
            return false;
        // The whole image is buffered up front, so a failed or short decode
        // must not be copied out of regardless.
        const int64_t scanline_size = int64_t(buffer_bpp) * m_spec.width
                                      * m_spec.nchannels;
        const int64_t offset        = scanline_size * y;
        if (y < 0 || offset < 0
            || offset + scanline_size > int64_t(m_buf.size())) {
            errorfmt("Scanline {} is outside the decoded HTJ2K image", y);
            return false;
        }
        memcpy(data, &m_buf[offset], scanline_size);
    } else {
#endif  // USE_OPENJPH

        if (m_spec.format == TypeDesc::UINT8)
            copy_scanline<uint8_t>(y, z, data);
        else
            copy_scanline<uint16_t>(y, z, data);
#ifdef USE_OPENJPH
    }
#endif

    // JPEG2000 specifically dictates unassociated (un-"premultiplied") alpha.
    // Convert to associated unless we were requested not to do so.
    if (m_spec.alpha_channel != -1 && !m_keep_unassociated_alpha) {
        float gamma = m_spec.get_float_attribute("oiio:Gamma", 2.2f);
        if (m_spec.format == TypeDesc::UINT16)
            j2k_associateAlpha((unsigned short*)data, m_spec.width,
                               m_spec.nchannels, m_spec.alpha_channel, gamma);
        else
            j2k_associateAlpha((unsigned char*)data, m_spec.width,
                               m_spec.nchannels, m_spec.alpha_channel, gamma);
    }


    return true;
}



inline bool
Jpeg2000Input::close(void)
{
    if (m_image) {
        opj_image_destroy(m_image);
        m_image = NULL;
    }
    destroy_decompressor();
    destroy_stream();
    init();
    return true;
}



bool
Jpeg2000Input::is_jp2_header(const uint8_t header[12])
{
    const uint8_t jp2_header[] = { 0x0,  0x0,  0x0,  0x0C, 0x6A, 0x50,
                                   0x20, 0x20, 0x0D, 0x0A, 0x87, 0x0A };
    return memcmp(header, jp2_header, sizeof(jp2_header)) == 0;
}



bool
Jpeg2000Input::is_j2k_header(const uint8_t header[5])
{
    const uint8_t j2k_header[] = { 0xFF, 0x4F, 0xFF, 0x51, 0x00 };
    return memcmp(header, j2k_header, sizeof(j2k_header)) == 0;
}



opj_codec_t*
Jpeg2000Input::create_decompressor()
{
    uint8_t header[12];
    auto r = ioproxy()->pread(header, sizeof(header), 0);
    if (r != sizeof(header)) {
        errorfmt("Empty file \"{}\"", m_filename);
        return nullptr;
    }
    return opj_create_decompress(is_jp2_header(header) ? OPJ_CODEC_JP2
                                                       : OPJ_CODEC_J2K);
}



void
Jpeg2000Input::destroy_decompressor()
{
    if (m_codec) {
        opj_destroy_codec(m_codec);
        m_codec = NULL;
    }
}



template<typename T>
void
Jpeg2000Input::copy_scanline(int y, int /*z*/, void* data)
{
    T* scanline = static_cast<T*>(data);
    int nc      = m_spec.nchannels;
    // It's easier to loop over channels
    int bits = sizeof(T) * 8;
    for (int c = 0; c < nc; ++c) {
        const opj_image_comp_t& comp(m_image->comps[c]);
        // The decoded component data is a comp.w x comp.h array of samples,
        // possibly subsampled by comp.dx/comp.dy relative to the full image.
        // A malformed file can have component geometry that doesn't match the
        // image spec, so bounds-check every access against the actual array
        // rather than trusting the dimensions to line up.
        if (!comp.data || comp.dx == 0 || comp.dy == 0) {
            for (int x = 0; x < m_spec.width; ++x)
                scanline[x * nc + c] = T(0);
            continue;
        }
        int comp_row = (y - int(comp.y0)) / int(comp.dy);
        for (int x = 0; x < m_spec.width; ++x) {
            int comp_col = x / int(comp.dx);
            if (comp_row < 0 || comp_row >= int(comp.h) || comp_col < 0
                || comp_col >= int(comp.w)) {
                // Outside the window of this channel
                scanline[x * nc + c] = T(0);
            } else {
                unsigned int val = comp.data[comp_row * comp.w + comp_col];
                if (comp.sgnd)
                    val += (1 << (bits / 2 - 1));
                scanline[x * nc + c] = (T)bit_range_convert(val, comp.prec,
                                                            bits);
            }
        }
    }
    if (m_image->color_space == OPJ_CLRSPC_SYCC && nc >= 3)
        yuv_to_rgb(scanline);
}


OIIO_PLUGIN_NAMESPACE_END
