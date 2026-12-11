// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: BSD-3-Clause and Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/fmath.h>
#include <OpenImageIO/half.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/tiffutils.h>

#include "jpeg_pvt.h"

OIIO_PLUGIN_NAMESPACE_BEGIN

#define DBG if (0)


// References:
//  * JPEG library documentation: /usr/share/doc/libjpeg-devel-6b
//  * JFIF spec: https://www.w3.org/Graphics/JPEG/jfif3.pdf
//  * ITU T.871 (aka ISO/IEC 10918-5):
//      https://www.itu.int/rec/T-REC-T.871-201105-I/en



class JpgOutput final : public ImageOutput {
public:
    JpgOutput() { init(); }
    ~JpgOutput() override { close(); }
    const char* format_name(void) const override { return "jpeg"; }
    int supports(string_view feature) const override
    {
        return (feature == "exif" || feature == "iptc" || feature == "ioproxy");
    }
    bool open(const std::string& name, const ImageSpec& spec,
              OpenMode mode = Create) override;
    bool write_scanline(int y, int z, TypeDesc format, const void* data,
                        stride_t xstride) override;
    bool close() override;
    bool copy_image(ImageInput* in) override;

    const std::string& filename() const { return m_filename; }
    struct my_error_mgr {
        struct jpeg_error_mgr pub; /* "public" fields */
        jmp_buf setjmp_buffer;     /* for return to caller */
        JpgOutput* jpgoutput;      /* back pointer to *this */
    };
    typedef struct my_error_mgr* my_error_ptr;

    // libjpeg error callbacks, which call jpegerror()
    static void my_error_exit(j_common_ptr cinfo);
    static void my_output_message(j_common_ptr cinfo);

    // Called by my_error_exit
    void jpegerror(my_error_ptr myerr, bool fatal = false);

private:
    std::string m_filename;
    unsigned int m_dither;
    int m_next_scanline;  // Which scanline is the next to write?
    std::vector<unsigned char> m_scratch;
    bool m_fatalerr;     // JPEG writer hit a fatal error
    bool m_comp_create;  // Have we created the compressor?
    struct jpeg_compress_struct m_cinfo;
    my_error_mgr m_jerr;
    jvirt_barray_ptr* m_copy_coeffs;
    struct jpeg_decompress_struct* m_copy_decompressor;

    // m_outbuffer/m_outsize are used for jpeg-to-memory
    bool m_mem_dest            = false;  // jpeg_mem_dest() owns m_outbuffer
    unsigned char* m_outbuffer = nullptr;
#if OIIO_JPEG_LIB_VERSION >= 94
    // libjpeg switched jpeg_mem_dest() from accepting a `unsigned long*`
    // to a `size_t*` in version 9d.
    size_t m_outsize = 0;
#else
    // libjpeg < 9d, and so far all libjpeg-turbo releases, have a
    // jpeg_mem_dest() declaration that needs this to be unsigned long.
    unsigned long m_outsize = 0;
#endif

#if defined(USE_UHDR)
    // Ultra HDR output. When m_write_uhdr is true, we bypass the libjpeg
    // compressor entirely: scanlines are accumulated into m_uhdr_pixels (a
    // full-frame packed RGBA half-float buffer) during write_scanline(), and
    // the actual encode via libultrahdr happens in close(). libultrahdr needs
    // the whole raw image at once, so we cannot stream it.
    bool m_write_uhdr = false;
    std::vector<half> m_uhdr_pixels;  // Full-frame packed RGBA, 4 halfs/pixel
    uhdr_color_gamut_t m_uhdr_cg = UHDR_CG_UNSPECIFIED;
    int m_uhdr_quality           = 95;
#endif

    void init(void)
    {
        m_fatalerr          = false;
        m_comp_create       = false;
        m_copy_coeffs       = NULL;
        m_copy_decompressor = NULL;
        m_jerr.jpgoutput    = this;
        m_mem_dest          = false;
#if defined(USE_UHDR)
        m_write_uhdr = false;
        m_uhdr_pixels.clear();
        m_uhdr_cg      = UHDR_CG_UNSPECIFIED;
        m_uhdr_quality = 95;
#endif
        ioproxy_clear();
        clear_outbuffer();
    }

    void clear_outbuffer()
    {
        if (m_outbuffer) {
            free(m_outbuffer);
            m_outbuffer = nullptr;
        }
        m_outsize = 0;
    }

    // Run libjpeg calls in f, returning false if libjpeg reports a fatal
    // error. my_error_exit longjmps back here, so f must not hold any object
    // with a nontrivial destructor while it calls into libjpeg.
    template<class F> bool jpeg_call(F&& f)
    {
        if (m_fatalerr)
            return false;
        if (setjmp(m_jerr.setjmp_buffer))
            return false;  // jpegerror() already cleaned up
        f();
        return true;
    }

    void destroy_compress()
    {
        if (m_comp_create) {
            // The mem destination only publishes its (possibly reallocated)
            // buffer to m_outbuffer in term_destination, which an aborted
            // write never reached; without this, clear_outbuffer() would
            // free a stale pointer.
            if (m_mem_dest)
                m_cinfo.dest->term_destination(&m_cinfo);
            jpeg_destroy_compress(&m_cinfo);
            m_comp_create = false;
        }
    }

    bool write_marker(int marker, const void* data, size_t len)
    {
        // jpeg_write_marker takes an unsigned int, and its own overflow error
        // is just "Bogus marker length".
        if (len > 65533) {
            errorfmt(
                "JPEG metadata block of {} bytes exceeds 65533 bytes (\"{}\")",
                len, filename());
            m_fatalerr = true;
            destroy_compress();
            return false;
        }
        return jpeg_call([&]() {
            jpeg_write_marker(&m_cinfo, marker, (const JOCTET*)data,
                              (unsigned int)len);
        });
    }

    void set_subsampling(const int components[])
    {
        jpeg_set_colorspace(&m_cinfo, JCS_YCbCr);
        m_cinfo.comp_info[0].h_samp_factor = components[0];
        m_cinfo.comp_info[0].v_samp_factor = components[1];
        m_cinfo.comp_info[1].h_samp_factor = components[2];
        m_cinfo.comp_info[1].v_samp_factor = components[3];
        m_cinfo.comp_info[2].h_samp_factor = components[4];
        m_cinfo.comp_info[2].v_samp_factor = components[5];
    }

    // Read the XResolution/YResolution and PixelAspectRatio metadata, store
    // in density fields m_cinfo.X_density,Y_density.
    void resmeta_to_density();

#if defined(USE_UHDR)
    // Validate the spec for Ultra HDR output, infer the color gamut, and
    // allocate the full-frame pixel buffer. Called from open() when the
    // "jpeg:ultrahdr" attribute is set. Leaves m_write_uhdr false if the spec
    // is not suitable for Ultra HDR encoding, in which case open() silently
    // falls back to writing a regular JPEG.
    void setup_uhdr_output();

    // Encode the accumulated m_uhdr_pixels buffer with libultrahdr and write
    // the resulting JPEG stream to the IOProxy. Called from close().
    bool encode_uhdr();
#endif
};



OIIO_PLUGIN_EXPORTS_BEGIN

OIIO_EXPORT ImageOutput*
jpeg_output_imageio_create()
{
    return new JpgOutput;
}

OIIO_EXPORT const char* jpeg_output_extensions[]
    = { "jpg", "jpe", "jpeg", "jif", "jfif", "jfi", nullptr };

OIIO_PLUGIN_EXPORTS_END



static std::set<std::string> metadata_include { "oiio:ConstantColor",
                                                "oiio:AverageColor",
                                                "oiio:SHA-1" };
static std::set<std::string> metadata_exclude {
    "XResolution",    "YResolution", "PixelAspectRatio",
    "ResolutionUnit", "Orientation", "ImageDescription"
};

// For explanations of the error handling, see the "example.c" in the
// libjpeg distribution.


void
JpgOutput::my_error_exit(j_common_ptr cinfo)
{
    /* cinfo->err really points to a my_error_mgr struct, so coerce pointer */
    JpgOutput::my_error_ptr myerr = (JpgOutput::my_error_ptr)cinfo->err;
    OIIO_ASSERT(myerr);

    if (myerr->jpgoutput)
        myerr->jpgoutput->jpegerror(myerr, true);

    /* Return control to the setjmp point */
    longjmp(myerr->setjmp_buffer, 1);
}



void
JpgOutput::my_output_message(j_common_ptr cinfo)
{
    JpgOutput::my_error_ptr myerr = (JpgOutput::my_error_ptr)cinfo->err;
    OIIO_ASSERT(myerr);

    if (myerr->jpgoutput)
        myerr->jpgoutput->jpegerror(myerr, false);

    // This function is called only for non-fatal problems, so we don't
    // need to do the longjmp.
}



void
JpgOutput::jpegerror(my_error_ptr /*myerr*/, bool fatal)
{
    // Send the error message to the ImageOutput
    char errbuf[JMSG_LENGTH_MAX] = "";
    (*m_cinfo.err->format_message)((j_common_ptr)&m_cinfo, errbuf);
    errorfmt("JPEG error: {} (\"{}\")", errbuf, filename());

    // Shut it down and clean it up. Unlike the reader, don't close() here,
    // so that the caller's close() still reports the failure.
    if (fatal) {
        m_fatalerr = true;
        destroy_compress();
    }
}



bool
JpgOutput::open(const std::string& name, const ImageSpec& newspec,
                OpenMode mode)
{
    // Save name and spec for later use
    m_filename = name;

    if (!check_open(mode, newspec,
                    { 0, JPEG_MAX_DIMENSION, 0, JPEG_MAX_DIMENSION, 0, 1, 0,
                      256 }))
        return false;
    // NOTE: we appear to let a large number of channels be allowed, but
    // that's only because we robustly truncate to only RGB no matter what we
    // are handed.

    ioproxy_retrieve_from_config(m_spec);
    if (!ioproxy_use_or_open(name))
        return false;

#if defined(USE_UHDR)
    // Ultra HDR output. If requested, we take a completely different path that
    // buffers the whole image and encodes it with libultrahdr in close(),
    // rather than streaming scanlines through libjpeg. A spec that Ultra HDR
    // can't represent is not an error: we just fall through to the regular
    // JPEG path below, the same way this writer silently drops extra channels
    // and converts to UINT8.
    if (m_spec.get_int_attribute("jpeg:ultrahdr"))
        setup_uhdr_output();
    if (m_write_uhdr) {
        m_next_scanline = 0;
        return true;
    }
#endif

    // Set up the normal JPEG error routines, then override error_exit and
    // output_message so we intercept all the errors.
    m_cinfo.err               = jpeg_std_error((jpeg_error_mgr*)&m_jerr);
    m_jerr.pub.error_exit     = my_error_exit;
    m_jerr.pub.output_message = my_output_message;
    Filesystem::IOProxy* m_io = ioproxy();
    FILE* fd                  = nullptr;
    if (!strcmp(m_io->proxytype(), "file"))
        fd = reinterpret_cast<Filesystem::IOFile*>(m_io)->handle();
    else
        clear_outbuffer();
    if (!jpeg_call([&]() {
            // jpeg_create_compress can fail after allocating, so flag it
            // first for destroy_compress to clean up. It can also fail
            // before zeroing m_cinfo, so clear a stale mem pointer.
            m_cinfo.mem   = nullptr;
            m_comp_create = true;
            jpeg_create_compress(&m_cinfo);
            if (fd)
                jpeg_stdio_dest(&m_cinfo, fd);
            else {
                jpeg_mem_dest(&m_cinfo, &m_outbuffer, &m_outsize);
                m_mem_dest = true;
            }
        })) {
        close();
        return false;
    }

    // Set image and compression parameters
    m_cinfo.image_width  = m_spec.width;
    m_cinfo.image_height = m_spec.height;

    // JFIF can only handle grayscale and RGB. Do the best we can with this
    // limited format by switching to 1 or 3 channels.
    if (m_spec.nchannels >= 3) {
        // For 3 or more channels, write the first 3 as RGB and drop any
        // additional channels.
        m_cinfo.input_components = 3;
        m_cinfo.in_color_space   = JCS_RGB;
    } else if (m_spec.nchannels == 2) {
        // Two channels are tricky. If the first channel name is "Y", assume
        // it's a luminance image and write it as a single-channel grayscale.
        // Otherwise, punt, write it as an RGB image with third channel black.
        if (m_spec.channel_name(0) == "Y") {
            m_cinfo.input_components = 1;
            m_cinfo.in_color_space   = JCS_GRAYSCALE;
        } else {
            m_cinfo.input_components = 3;
            m_cinfo.in_color_space   = JCS_RGB;
        }
    } else {
        // One channel, assume it's grayscale
        m_cinfo.input_components = 1;
        m_cinfo.in_color_space   = JCS_GRAYSCALE;
    }

    resmeta_to_density();

    m_cinfo.write_JFIF_header = TRUE;

    bool ok = true;
    if (m_copy_coeffs) {
        // Back door for copy()
        ok = jpeg_call([&]() {
            jpeg_copy_critical_parameters(m_copy_decompressor, &m_cinfo);
            jpeg_write_coefficients(&m_cinfo, m_copy_coeffs);
        });
    } else {
        // normal write of scanlines
        ok = jpeg_call([&]() { jpeg_set_defaults(&m_cinfo); });
        // Careful -- jpeg_set_defaults overwrites density
        resmeta_to_density();

        auto compqual          = m_spec.decode_compression_metadata("jpeg", 98);
        int quality            = Strutil::iequals(compqual.first, "jpeg")
                                     ? clamp(compqual.second, 1, 100)
                                     : 98;  // not jpeg? default qual
        const int* subsampling = nullptr;
        if (m_cinfo.input_components == 3) {
            std::string ss = m_spec.get_string_attribute(JPEG_SUBSAMPLING_ATTR);
            if (ss == JPEG_444_STR)
                subsampling = JPEG_444_COMP;
            else if (ss == JPEG_422_STR)
                subsampling = JPEG_422_COMP;
            else if (ss == JPEG_420_STR)
                subsampling = JPEG_420_COMP;
            else if (ss == JPEG_411_STR)
                subsampling = JPEG_411_COMP;
        }
        // Save as a progressive jpeg if requested by the user
        bool progressive = m_spec.get_int_attribute("jpeg:progressive");

        ok = ok && jpeg_call([&]() {
                 jpeg_set_quality(&m_cinfo, quality, TRUE);
                 if (subsampling)
                     set_subsampling(subsampling);
                 if (progressive)
                     jpeg_simple_progression(&m_cinfo);
                 jpeg_start_compress(&m_cinfo, TRUE);
             });
    }
    if (!ok) {
        close();
        return false;
    }
    m_next_scanline = 0;  // next scanline we'll write

    // Write JPEG comment, if sent an 'ImageDescription'
    std::string comment = m_spec.get_string_attribute("ImageDescription");
    if (comment.size()
        && !write_marker(JPEG_COM, comment.c_str(), comment.size() + 1)) {
        close();
        return false;
    }

    // Write other metadata as JPEG comments if requested
    if (m_spec.get_int_attribute("jpeg:com_attributes")) {
        for (const auto& p : m_spec.extra_attribs) {
            std::string name = p.name().string();
            auto colon       = name.find(':');
            if (metadata_include.count(name)) {
                // Allow explicitly included metadata
            } else if (metadata_exclude.count(name))
                continue;  // Suppress metadata that is processed separately
            else if (Strutil::istarts_with(name, "ICCProfile"))
                continue;  // Suppress ICC profile, gets written separately
            else if (colon != ustring::npos) {
                auto prefix = p.name().substr(0, colon);
                if (Strutil::iequals(prefix, "oiio"))
                    continue;  // Suppress internal metadata
                else if (Strutil::iequals(prefix, "exif")
                         || Strutil::iequals(prefix, "GPS")
                         || Strutil::iequals(prefix, "XMP"))
                    continue;  // Suppress EXIF metadata, gets written separately
                else if (Strutil::iequals(prefix, "iptc"))
                    continue;  // Suppress IPTC metadata
                else if (is_imageio_format_name(prefix))
                    continue;  // Suppress format-specific metadata
            }
            auto data = p.name().string() + ":" + p.get_string();
            if (!write_marker(JPEG_COM, data.c_str(), data.size())) {
                close();
                return false;
            }
        }
    }

    if (is_colorspace_srgb(m_spec, false))
        m_spec.attribute("Exif:ColorSpace", 1);

    // Write EXIF info
    std::vector<char> exif;
    // Start the blob with "Exif" and two nulls.  That's how it
    // always is in the JPEG files I've examined.
    exif.push_back('E');
    exif.push_back('x');
    exif.push_back('i');
    exif.push_back('f');
    exif.push_back(0);
    exif.push_back(0);
    encode_exif(m_spec, exif);
    if (!write_marker(JPEG_APP0 + 1, exif.data(), exif.size())) {
        close();
        return false;
    }

    // Write IPTC IIM metadata tags, if we have anything
    std::vector<char> iptc;
    if (m_spec.get_int_attribute("jpeg:iptc", 1)
        && encode_iptc_iim(m_spec, iptc)) {
        static char photoshop[] = "Photoshop 3.0";
        std::vector<char> head(photoshop, photoshop + strlen(photoshop) + 1);
        static char _8BIM[] = "8BIM";
        head.insert(head.end(), _8BIM, _8BIM + 4);
        head.push_back(4);  // 0x0404
        head.push_back(4);
        head.push_back(0);  // four bytes of zeroes
        head.push_back(0);
        head.push_back(0);
        head.push_back(0);
        head.push_back((char)(iptc.size() >> 8));  // size of block
        head.push_back((char)(iptc.size() & 0xff));
        iptc.insert(iptc.begin(), head.begin(), head.end());
        if (!write_marker(JPEG_APP0 + 13, iptc.data(), iptc.size())) {
            close();
            return false;
        }
    }

    // Write XMP packet, if we have anything
    std::string xmp = encode_xmp(m_spec, true);
    if (!xmp.empty()) {
        static char prefix[] = "http://ns.adobe.com/xap/1.0/";  //NOSONAR
        std::vector<char> block(prefix, prefix + strlen(prefix) + 1);
        block.insert(block.end(), xmp.c_str(), xmp.c_str() + xmp.length());
        if (!write_marker(JPEG_APP0 + 1, block.data(), block.size())) {
            close();
            return false;
        }
    }

    m_spec.set_format(TypeDesc::UINT8);  // JPG is only 8 bit

    // Write ICC profile, if we have anything
    std::vector<uint8_t> icc_profile = get_colorspace_icc_profile(m_spec);
    if (icc_profile.size()) {
        /* Calculate the number of markers we'll need, rounding up of course */
        size_t num_markers = icc_profile.size() / MAX_DATA_BYTES_IN_MARKER;
        if (num_markers * MAX_DATA_BYTES_IN_MARKER != std::size(icc_profile))
            num_markers++;
        int curr_marker = 1; /* per spec, count starts at 1*/
        std::vector<JOCTET> profile(MAX_DATA_BYTES_IN_MARKER + ICC_HEADER_SIZE);
        size_t icc_profile_length = icc_profile.size();
        while (icc_profile_length > 0) {
            // length of profile to put in this marker
            size_t length = std::min(icc_profile_length,
                                     size_t(MAX_DATA_BYTES_IN_MARKER));
            icc_profile_length -= length;
            // Write the JPEG marker header (APP2 code and marker length)
            strcpy((char*)profile.data(), "ICC_PROFILE");  // NOSONAR
            profile[11] = 0;
            profile[12] = curr_marker;
            profile[13] = (JOCTET)num_markers;
            OIIO_ASSERT(profile.size() >= ICC_HEADER_SIZE + length);
            spancpy(make_span(profile), ICC_HEADER_SIZE,
                    cspan<uint8_t>(icc_profile), length * (curr_marker - 1),
                    length);
            if (!write_marker(JPEG_APP0 + 2, profile.data(),
                              ICC_HEADER_SIZE + length)) {
                close();
                return false;
            }
            curr_marker++;
        }
    }

    m_dither = m_spec.get_int_attribute("oiio:dither", 0);

    return true;
}



void
JpgOutput::resmeta_to_density()
{
    // Clear cruft from Exif that might confuse us
    m_spec.erase_attribute("Exif:XResolution");
    m_spec.erase_attribute("Exif:YResolution");
    m_spec.erase_attribute("Exif:ResolutionUnit");

    string_view resunit = m_spec.get_string_attribute("ResolutionUnit");
    if (Strutil::iequals(resunit, "none"))
        m_cinfo.density_unit = 0;
    else if (Strutil::iequals(resunit, "in"))
        m_cinfo.density_unit = 1;
    else if (Strutil::iequals(resunit, "cm"))
        m_cinfo.density_unit = 2;
    else
        m_cinfo.density_unit = 0;

    // We want to use the metadata to set the X_density and Y_density fields in
    // the JPEG header, but the problem is over-constrained. What are the
    // possibilities?
    //
    // what is set?   xres yres par
    //                                assume 72,72 par=1
    //                  *             set yres = xres (par = 1.0)
    //                       *        set xres=yres (par = 1.0)
    //                  *    *        keep (par is implied)
    //                           *    set yres=72, xres based on par
    //                  *        *    set yres based on par
    //                       *   *    set xres based on par
    //                  *    *   *    par wins if they don't match
    //
    float XRes   = m_spec.get_float_attribute("XResolution");
    float YRes   = m_spec.get_float_attribute("YResolution");
    float aspect = m_spec.get_float_attribute("PixelAspectRatio");
    if (aspect <= 0.0f) {
        // PixelAspectRatio was not set in the ImageSpec. So just use the
        // "resolution" values and pass them without judgment. If only one was
        // set, make them equal and assume 1.0 aspect ratio. If neither were
        // set, punt and set the fields to 0.
        if (XRes <= 0.0f && YRes <= 0.0f) {
            // No clue, set the fields to 1,1 to be valid and 1.0 aspect.
            m_cinfo.X_density = 1;
            m_cinfo.Y_density = 1;
            return;
        }
        if (XRes <= 0.0f)
            XRes = YRes;
        if (YRes <= 0.0f)
            YRes = XRes;
        aspect = YRes / XRes;
    } else {
        // PixelAspectRatio was set in the ImageSpec. Let that trump the
        // "resolution" fields, if they contradict.
        //
        // Here's where things get tricky. By logic and reason, as well as
        // the JFIF spec and ITU T.871, the pixel aspect ratio is clearly
        // ydensity/xdensity (because aspect is xlength/ylength, and density
        // is 1/length). BUT... for reasons lost to history, a number of
        // apps get this exactly backwards, and these include PhotoShop,
        // Nuke, and RV. So, alas, we must replicate the mistake, or else
        // all these common applications will misunderstand the JPEG files
        // written by OIIO and vice versa. In other words, we must reverse
        // the sense of how aspect ratio relates to density, contradicting
        // the JFIF spec but conforming to Nuke/etc's behavior. Sigh.
        if (XRes <= 0.0f && YRes <= 0.0f) {
            // resolutions were not set
            if (aspect >= 1.0f) {
                XRes = 72.0f;
                YRes = XRes / aspect;
            } else {
                YRes = 72.0f;
                XRes = YRes * aspect;
            }
        } else if (XRes <= 0.0f) {
            // Xres not set, but Yres was and we know aspect
            // e.g., yres = 100, aspect = 2.0
            // This SHOULD be the right answer:
            //     XRes = YRes / aspect;
            // But because of the note above, reverse it:
            //     XRes = YRes * aspect;
            XRes = YRes * aspect;
        } else {
            // All other cases -- XRes is set, so reset Yres to conform to
            // the requested PixelAspectRatio.
            // This SHOULD be the right answer:
            //     YRes = XRes * aspect;
            // But because of the note above, reverse it:
            //     YRes = XRes / aspect;
            YRes = XRes / aspect;
        }
    }
    // Clamp as float before the cast. Corrupt input files can leave the
    // resolution attributes infinite or NaN, and the cast would then be
    // undefined behavior.
    int X_density     = int(clamp(XRes + 0.5f, 1.0f, 65535.0f));
    int Y_density     = int(clamp(YRes + 0.5f, 1.0f, 65535.0f));
    m_cinfo.X_density = X_density;
    m_cinfo.Y_density = Y_density;
}



#if defined(USE_UHDR)
void
JpgOutput::setup_uhdr_output()
{
    // libultrahdr's half-float HDR intent requires linear pixel data. Only
    // float-based OIIO formats can carry HDR values, so decline integer specs.
    if (m_spec.format != TypeDesc::HALF && m_spec.format != TypeDesc::FLOAT)
        return;
    if (m_spec.nchannels < 3)
        return;

    // The encoder mandates a known color gamut (BT.709 / Display-P3 / BT.2100)
    // and linear transfer for the half-float HDR intent. Infer the gamut from
    // the image's linear scene-referred color space; for anything else
    // (non-linear transfer, or primaries we can't map, e.g. ACEScg) we decline
    // Ultra HDR output.
    string_view cs = m_spec.get_string_attribute("oiio:ColorSpace");
    if (equivalent_colorspace(cs, "lin_rec709_scene"))
        m_uhdr_cg = UHDR_CG_BT_709;
    else if (equivalent_colorspace(cs, "lin_p3d65_scene"))
        m_uhdr_cg = UHDR_CG_DISPLAY_P3;
    else if (equivalent_colorspace(cs, "lin_rec2020_scene"))
        m_uhdr_cg = UHDR_CG_BT_2100;
    else
        return;

    auto compqual = m_spec.decode_compression_metadata("jpeg", 95);
    if (Strutil::iequals(compqual.first, "jpeg"))
        m_uhdr_quality = clamp(compqual.second, 1, 100);
    else
        m_uhdr_quality = 95;

    // Allocate the full-frame packed RGBA half buffer. write_scanline() fills
    // it row by row; encode_uhdr() consumes it in close().
    m_uhdr_pixels.assign(size_t(m_spec.width) * size_t(m_spec.height) * 4,
                         half(0.0f));
    m_write_uhdr = true;
}



bool
JpgOutput::encode_uhdr()
{
    uhdr_raw_image_t img {};
    img.fmt                       = UHDR_IMG_FMT_64bppRGBAHalfFloat;
    img.cg                        = m_uhdr_cg;
    img.ct                        = UHDR_CT_LINEAR;
    img.range                     = UHDR_CR_FULL_RANGE;
    img.w                         = m_spec.width;
    img.h                         = m_spec.height;
    img.planes[UHDR_PLANE_PACKED] = m_uhdr_pixels.data();
    img.planes[UHDR_PLANE_U]      = nullptr;
    img.planes[UHDR_PLANE_V]      = nullptr;
    img.stride[UHDR_PLANE_PACKED] = m_spec.width;  // in pixels
    img.stride[UHDR_PLANE_U]      = 0;
    img.stride[UHDR_PLANE_V]      = 0;

    uhdr_codec_private_t* enc = uhdr_create_encoder();
    if (!enc) {
        errorfmt("Could not create Ultra HDR encoder");
        return false;
    }

    // Helper to check a libultrahdr call result, emit a useful error, and
    // release the encoder on failure.
    auto check = [&](const uhdr_error_info_t& err, const char* what) -> bool {
        if (err.error_code == UHDR_CODEC_OK)
            return true;
        if (err.has_detail)
            errorfmt("Ultra HDR {} failed (code {}): {}", what,
                     int(err.error_code), err.detail);
        else
            errorfmt("Ultra HDR {} failed (code {})", what,
                     int(err.error_code));
        uhdr_release_encoder(enc);
        return false;
    };

    if (!check(uhdr_enc_set_raw_image(enc, &img, UHDR_HDR_IMG), "set_raw_image"))
        return false;
    if (!check(uhdr_enc_set_quality(enc, m_uhdr_quality, UHDR_BASE_IMG),
               "set_quality"))
        return false;
    if (!check(uhdr_enc_set_output_format(enc, UHDR_CODEC_JPG),
               "set_output_format"))
        return false;
    if (!check(uhdr_encode(enc), "encode"))
        return false;

    uhdr_compressed_image_t* stream = uhdr_get_encoded_stream(enc);
    if (!stream || !stream->data) {
        errorfmt("Ultra HDR encoder produced no output stream");
        uhdr_release_encoder(enc);
        return false;
    }

    if (ioproxy()->write(stream->data, stream->data_sz) != stream->data_sz) {
        errorfmt("Error writing Ultra HDR data to \"{}\"", m_filename);
        uhdr_release_encoder(enc);
        return false;
    }

    uhdr_release_encoder(enc);
    return true;
}
#endif



bool
JpgOutput::write_scanline(int y, int z, TypeDesc format, const void* data,
                          stride_t xstride)
{
    y -= m_spec.y;
    if (y != m_next_scanline) {
        errorfmt("Attempt to write scanlines out of order to {}", m_filename);
        return false;
    }

#if defined(USE_UHDR)
    if (m_write_uhdr) {
        if (y >= m_spec.height) {
            errorfmt("Attempt to write too many scanlines to {}", m_filename);
            return false;
        }
        m_spec.auto_stride(xstride, format, m_spec.nchannels);
        // Destination row: packed RGBA half. Pre-fill alpha to 1.0 so that
        // RGB (3-channel) inputs get an opaque alpha; RGBA inputs overwrite it.
        half* row = m_uhdr_pixels.data() + size_t(y) * m_spec.width * 4;
        for (int x = 0; x < m_spec.width; ++x)
            row[x * 4 + 3] = half(1.0f);
        // Copy up to 4 channels (RGB, or RGBA) into the packed buffer,
        // converting to half. Any channels beyond 4 are dropped.
        int ncopy = std::min(m_spec.nchannels, 4);
        convert_image(ncopy, m_spec.width, 1, 1, data, format, xstride,
                      AutoStride, AutoStride, row, TypeDesc::HALF,
                      4 * sizeof(half), AutoStride, AutoStride);
        ++m_next_scanline;
        return true;
    }
#endif

    if (m_fatalerr) {
        errorfmt("Cannot write to {} after an earlier JPEG error", m_filename);
        return false;
    }
    if (y >= (int)m_cinfo.image_height) {
        errorfmt("Attempt to write too many scanlines to {}", m_filename);
        return false;
    }
    assert(y == (int)m_cinfo.next_scanline);

    // Here's where we do the dirty work of conforming to JFIF's limitation
    // of 1 or 3 channels, by temporarily doctoring the spec so that
    // to_native_scanline properly contiguizes the first 1 or 3 channels,
    // then we restore it.  The call to to_native_scanline below needs
    // m_spec.nchannels to be set to the true number of channels we're
    // writing, or it won't arrange the data properly.  But if we doctored
    // m_spec.nchannels permanently, then subsequent calls to write_scanline
    // (including any surrounding call to write_image) with
    // stride=AutoStride would screw up the strides since the user's stride
    // is actually not 1 or 3 channels.
    m_spec.auto_stride(xstride, format, m_spec.nchannels);
    int save_nchannels = m_spec.nchannels;
    m_spec.nchannels   = m_cinfo.input_components;

    if (save_nchannels == 2 && m_spec.nchannels == 3) {
        // Edge case: expanding 2 channels to 3
        uint8_t* tmp = OIIO_ALLOCA(uint8_t, m_spec.width * 3);
        memset(tmp, 0, m_spec.width * 3);
        convert_image(2, m_spec.width, 1, 1, data, format, xstride, AutoStride,
                      AutoStride, tmp, TypeDesc::UINT8, 3 * sizeof(uint8_t),
                      AutoStride, AutoStride);
        data = tmp;
    } else {
        data = to_native_scanline(format, data, xstride, m_scratch, m_dither, y,
                                  z);
    }
    m_spec.nchannels = save_nchannels;

    if (!jpeg_call(
            [&]() { jpeg_write_scanlines(&m_cinfo, (JSAMPLE**)&data, 1); }))
        return false;
    ++m_next_scanline;

    return true;
}



bool
JpgOutput::close()
{
    if (!ioproxy_opened()) {  // Already closed
        init();
        return true;
    }

#if defined(USE_UHDR)
    if (m_write_uhdr) {
        // If the caller wrote fewer scanlines than the full height, the tail of
        // m_uhdr_pixels is left at its initialized value (0 with alpha 1.0),
        // which is a reasonable fill. Encode whatever we have.
        bool ok = encode_uhdr();
        init();
        return ok;
    }
#endif

    if (m_fatalerr) {
        init();
        return false;
    }

    bool ok = true;
    if (m_next_scanline < spec().height && m_copy_coeffs == NULL) {
        // But if we've only written some scanlines, write the rest to avoid
        // errors
        std::vector<JSAMPLE> buf(size_t(m_cinfo.image_width)
                                     * m_cinfo.input_components,
                                 0);
        JSAMPLE* data = buf.data();
        while (ok && m_next_scanline < spec().height) {
            ok = jpeg_call([&]() { jpeg_write_scanlines(&m_cinfo, &data, 1); });
            ++m_next_scanline;
        }
    }

    ok = ok && jpeg_call([&]() { jpeg_finish_compress(&m_cinfo); });
    if (!ok) {
        init();
        return false;
    }
    destroy_compress();

    if (m_outsize) {
        // We had an IOProxy of some type that was not IOFile. JPEG doesn't
        // have fully general IO overloads, but it can write to memory
        // buffers, we did that, so now we have to copy that in one big chunk
        // to IOProxy.
        if (ioproxy()->write(m_outbuffer, m_outsize) != m_outsize) {
            errorfmt("Error writing \"{}\"", m_filename);
            ok = false;
        }
    }

    init();
    return ok;
}



bool
JpgOutput::copy_image(ImageInput* in)
{
    if (in && !strcmp(in->format_name(), "jpeg")) {
        JpgInput* jpg_in    = dynamic_cast<JpgInput*>(in);
        std::string in_name = jpg_in->filename();
        DBG std::cout << "JPG copy_image from " << in_name << "\n";

        // Save the original input spec and close it
        ImageSpec orig_in_spec = in->spec();
        in->close();
        DBG std::cout << "Closed old file\n";

        // Re-open the input spec, with special request that the JpgInput
        // will recognize as a request to merely open, but not start the
        // decompressor.
        ImageSpec in_spec;
        ImageSpec config_spec;
        config_spec.attribute("_jpeg:raw", 1);
        if (!in->open(in_name, in_spec, config_spec)) {
            errorfmt("{}", in->geterror());
            return false;
        }

        // Re-open the output
        std::string out_name    = m_filename;
        ImageSpec orig_out_spec = spec();
        close();
        m_copy_coeffs       = (jvirt_barray_ptr*)jpg_in->coeffs();
        m_copy_decompressor = &jpg_in->m_cinfo;
        bool ok             = open(out_name, orig_out_spec);
        // Strangeness -- the write_coefficients somehow sets things up
        // so that certain writes only happen in close(), which MUST
        // happen while the input file is still open.  So we go ahead
        // and close() now, so that the caller of copy_image() doesn't
        // close the input file first and then wonder why they crashed.
        ok = close() && ok;
        return ok;
    }

    return ImageOutput::copy_image(in);
}

OIIO_PLUGIN_NAMESPACE_END
