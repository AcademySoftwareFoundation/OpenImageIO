// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <algorithm>
#include <cassert>
#include <cstdio>

#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/fmath.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/strutil.h>
#include <OpenImageIO/tiffutils.h>

#include "jpeg_pvt.h"

OIIO_PLUGIN_NAMESPACE_BEGIN


// N.B. The class definition for JpgInput is in jpeg_pvt.h.


// Export version number and create function symbols
OIIO_PLUGIN_EXPORTS_BEGIN

OIIO_EXPORT int jpeg_imageio_version = OIIO_PLUGIN_VERSION;

OIIO_EXPORT const char*
jpeg_imageio_library_version()
{
#ifdef LIBJPEG_TURBO_VERSION
    return "jpeg-turbo " OIIO_STRINGIZE(
        LIBJPEG_TURBO_VERSION) "/jp" OIIO_STRINGIZE(JPEG_LIB_VERSION);
#else
    return "jpeglib " OIIO_STRINGIZE(JPEG_LIB_VERSION_MAJOR) "." OIIO_STRINGIZE(
        JPEG_LIB_VERSION_MINOR);
#endif
}

OIIO_EXPORT ImageInput*
jpeg_input_imageio_create()
{
    return new JpgInput;
}

OIIO_EXPORT const char* jpeg_input_extensions[]
    = { "jpg", "jpe", "jpeg", "jif", "jfif", "jfi", nullptr };

OIIO_PLUGIN_EXPORTS_END


static const uint8_t JPEG_MAGIC1 = 0xff;
static const uint8_t JPEG_MAGIC2 = 0xd8;

static const char exif_marker_prefix[] = "Exif\0";

static const char icc_marker_prefix[] = "ICC_PROFILE";

static bool
is_exif_marker(jpeg_saved_marker_ptr marker)
{
    return marker->marker == (JPEG_APP0 + 1)
           && marker->data_length >= sizeof(exif_marker_prefix)
           && !memcmp(marker->data, exif_marker_prefix,
                      sizeof(exif_marker_prefix));
}

static bool
is_icc_profile_marker(jpeg_saved_marker_ptr marker)
{
    return marker->marker == (JPEG_APP0 + 2)
           && marker->data_length >= ICC_HEADER_SIZE
           && !memcmp(marker->data, icc_marker_prefix,
                      sizeof(icc_marker_prefix));
}

static bool
is_iptc_marker(jpeg_saved_marker_ptr marker)
{
    return marker->marker == (JPEG_APP0 + 13) && marker->data_length >= 13
           && !memcmp(marker->data, "Photoshop 3.0", 13);
}

// Locate the IPTC (International Press Telecommunications Council) metadata
// in a JPEG "APP13" marker. This assumes it's in the form of an IIM
// (Information Interchange Model), which is actually considered obsolete and
// is replaced by an XML scheme called XMP. On success, set `block` to the IIM
// data within the APP13 segment `buf` and return true; return false if it is
// not well-formed IPTC.
static bool
jpeg_iptc_block(string_view buf, string_view& block)
{
    // APP13 blob doesn't have to be IPTC info.  Look for the IPTC marker,
    // which is the string "Photoshop 3.0" followed by a null character.
    if (!Strutil::starts_with(buf, "Photoshop 3.0"))
        return false;
    buf.remove_prefix(13);
    if (buf.size() < 1 || buf[0] != '\0')
        return false;
    buf.remove_prefix(1);

    // Next are the 4 bytes "8BIM"
    if (!Strutil::starts_with(buf, "8BIM"))
        return false;
    buf.remove_prefix(4);

    // Next two bytes are the segment type, in big endian.
    // We expect 1028 to indicate IPTC data block.
    if (buf.size() < 2
        || ((static_cast<unsigned char>(buf[0]) << 8)
            + static_cast<unsigned char>(buf[1]))
               != 1028)
        return false;
    buf.remove_prefix(2);

    // Next are 4 bytes of 0 padding, just skip it.
    if (buf.size() < 4)
        return false;
    buf.remove_prefix(4);

    // Next is 2 byte (big endian) giving the size of the segment
    if (buf.size() < 2)
        return false;
    size_t segmentsize = (static_cast<unsigned char>(buf[0]) << 8)
                         + static_cast<unsigned char>(buf[1]);
    buf.remove_prefix(2);

    // Ensure the declared segment size does not exceed the remaining buffer,
    // then restrict buf to exactly segmentsize bytes.
    if (segmentsize > buf.size())
        return false;
    block = buf.substr(0, segmentsize);
    return true;
}

// Append the IIM records of one APP13 segment to `all`. A record running past
// the segment's end is clipped there, so that it cannot swallow the records of
// the next segment. The record framing must match decode_iptc_iim().
static void
append_iim_records(string_view block, std::string& all)
{
    while (block.size() >= 5 && block[0] == 0x1c
           && (block[1] == 0x02 || block[1] == 0x01)) {
        size_t len = (static_cast<unsigned char>(block[3]) << 8)
                     + static_cast<unsigned char>(block[4]);
        len        = std::min(len, block.size() - 5);
        all.append(block.data(), 3);
        all += static_cast<char>(len >> 8);
        all += static_cast<char>(len & 0xff);
        all.append(block.data() + 5, len);
        block.remove_prefix(5 + len);
    }
}

// Ultra HDR files using the ISO 21496-1 gain map format (as written by
// libultrahdr 1.x) signal the gain map metadata in an APP2 marker whose
// payload begins with "urn:iso:std:". This is distinct from the legacy Adobe
// gain map format, which is detected via the "hdrgm:Version" XMP attribute.
static const char iso_gainmap_marker_prefix[] = "urn:iso:std:";

static bool
is_iso_gainmap_marker(jpeg_saved_marker_ptr marker)
{
    return marker->marker == (JPEG_APP0 + 2)
           && marker->data_length >= sizeof(iso_gainmap_marker_prefix) - 1
           && !memcmp(marker->data, iso_gainmap_marker_prefix,
                      sizeof(iso_gainmap_marker_prefix) - 1);
}


// For explanations of the error handling, see the "example.c" in the
// libjpeg distribution.


void
JpgInput::my_error_exit(j_common_ptr cinfo)
{
    /* cinfo->err really points to a my_error_mgr struct, so coerce pointer */
    JpgInput::my_error_ptr myerr = (JpgInput::my_error_ptr)cinfo->err;
    OIIO_ASSERT(myerr);

    if (myerr->jpginput)
        myerr->jpginput->jpegerror(myerr, true);

    /* Return control to the setjmp point */
    longjmp(myerr->setjmp_buffer, 1);
}



void
JpgInput::my_output_message(j_common_ptr cinfo)
{
    JpgInput::my_error_ptr myerr = (JpgInput::my_error_ptr)cinfo->err;
    OIIO_ASSERT(myerr);

    if (myerr->jpginput)
        myerr->jpginput->jpegerror(myerr, false);

    // This function is called only for non-fatal problems, so we don't
    // need to do the longjmp.
    // longjmp(myerr->setjmp_buffer, 1);
}



static std::string
comp_info_to_attr(const jpeg_decompress_struct& cinfo)
{
    // Compare the current 6 samples with our known definitions
    // to determine the corresponding subsampling attr
    std::vector<int> comp;
    comp.push_back(cinfo.comp_info[0].h_samp_factor);
    comp.push_back(cinfo.comp_info[0].v_samp_factor);
    comp.push_back(cinfo.comp_info[1].h_samp_factor);
    comp.push_back(cinfo.comp_info[1].v_samp_factor);
    comp.push_back(cinfo.comp_info[2].h_samp_factor);
    comp.push_back(cinfo.comp_info[2].v_samp_factor);
    size_t size = comp.size();

    if (std::equal(JPEG_444_COMP, JPEG_444_COMP + size, comp.begin()))
        return JPEG_444_STR;
    else if (std::equal(JPEG_422_COMP, JPEG_422_COMP + size, comp.begin()))
        return JPEG_422_STR;
    else if (std::equal(JPEG_420_COMP, JPEG_420_COMP + size, comp.begin()))
        return JPEG_420_STR;
    else if (std::equal(JPEG_411_COMP, JPEG_411_COMP + size, comp.begin()))
        return JPEG_411_STR;
    return "";
}



void
JpgInput::jpegerror(my_error_ptr /*myerr*/, bool fatal)
{
    // Send the error message to the ImageInput
    char errbuf[JMSG_LENGTH_MAX] = "";
    (*m_cinfo.err->format_message)((j_common_ptr)&m_cinfo, errbuf);
    errorfmt("JPEG error: {} (\"{}\")", errbuf, filename());

    // Shut it down and clean it up
    if (fatal) {
        m_fatalerr = true;
        close();
        m_fatalerr = true;  // because close() will reset it
    }
}



bool
JpgInput::valid_file(Filesystem::IOProxy* ioproxy) const
{
    // Check magic number to assure this is a JPEG file
    if (!ioproxy || ioproxy->mode() != Filesystem::IOProxy::Read)
        return false;

    uint8_t magic[2] {};
    const size_t numRead = ioproxy->pread(magic, sizeof(magic), 0);
    return numRead == sizeof(magic) && magic[0] == JPEG_MAGIC1
           && magic[1] == JPEG_MAGIC2;
}



bool
JpgInput::open(const std::string& name, ImageSpec& newspec,
               const ImageSpec& config)
{
    auto p = config.find_attribute("_jpeg:raw", TypeInt);
    m_raw  = p && *(int*)p->data();
    ioproxy_retrieve_from_config(config);
    m_config.reset(new ImageSpec(config));  // save config spec
    return open(name, newspec);
}



bool
JpgInput::open(const std::string& name, ImageSpec& newspec)
{
    m_filename = name;

    if (!ioproxy_use_or_open(name))
        return false;
    // If an IOProxy was passed, it had better be a File or a
    // MemReader, that's all we know how to use with jpeg.
    Filesystem::IOProxy* m_io = ioproxy();
    std::string proxytype     = m_io->proxytype();
    if (proxytype != "file" && proxytype != "memreader") {
        errorfmt("JPEG reader can't handle proxy type {}", proxytype);
        close();
        return false;
    }

    // Check magic number to assure this is a JPEG file
    uint8_t magic[2] = { 0, 0 };
    if (m_io->pread(magic, sizeof(magic), 0) != sizeof(magic)) {
        errorfmt("Empty file \"{}\"", name);
        close_file();
        return false;
    }

    if (magic[0] != JPEG_MAGIC1 || magic[1] != JPEG_MAGIC2) {
        close_file();
        errorfmt(
            "\"{}\" is not a JPEG file, magic number doesn't match (was 0x{:x}{:x})",
            name, int(magic[0]), int(magic[1]));
        return false;
    }

    // Set up the normal JPEG error routines, then override error_exit and
    // output_message so we intercept all the errors.
    m_cinfo.err               = jpeg_std_error((jpeg_error_mgr*)&m_jerr);
    m_jerr.pub.error_exit     = my_error_exit;
    m_jerr.pub.output_message = my_output_message;
    if (setjmp(m_jerr.setjmp_buffer)) {
        // Jump to here if there's a libjpeg internal error
        // Prevent memory leaks, see example.c in jpeg distribution
        jpeg_destroy_decompress(&m_cinfo);
        close_file();
        return false;
    }

    // initialize decompressor
    jpeg_create_decompress(&m_cinfo);
    m_decomp_create = true;
    // specify the data source
    if (proxytype == "file") {
        auto fd = reinterpret_cast<Filesystem::IOFile*>(m_io)->handle();
        jpeg_stdio_src(&m_cinfo, fd);
    } else {
        auto buffer = reinterpret_cast<Filesystem::IOMemReader*>(m_io)->buffer();
        jpeg_mem_src(&m_cinfo, const_cast<unsigned char*>(buffer.data()),
                     buffer.size());
    }

    // Request saving of EXIF and other special tags for later spelunking
    for (int mark = 0; mark < 16; ++mark)
        jpeg_save_markers(&m_cinfo, JPEG_APP0 + mark, 0xffff);
    jpeg_save_markers(&m_cinfo, JPEG_COM, 0xffff);  // comment marker

    // read the file parameters
    if (jpeg_read_header(&m_cinfo, FALSE) != JPEG_HEADER_OK || m_fatalerr) {
        errorfmt("Bad JPEG header for \"{}\"", filename());
        close();
        return false;
    }

    int nchannels = m_cinfo.num_components;

    if (m_cinfo.jpeg_color_space == JCS_CMYK
        || m_cinfo.jpeg_color_space == JCS_YCCK) {
        // CMYK jpegs get converted by us to RGB
        m_cinfo.out_color_space = JCS_CMYK;  // pre-convert YCbCrK->CMYK
        nchannels               = 3;
        m_cmyk                  = true;
    }

    // Validate the declared resolution before jpeg_start_decompress or
    // jpeg_read_coefficients, either of which may allocate buffers scaled to
    // the full image size (a progressive JPEG allocates its whole-image
    // coefficient array inside jpeg_start_decompress).
    m_spec = ImageSpec(m_cinfo.image_width, m_cinfo.image_height, nchannels,
                       TypeDesc::UINT8);

    // Validity check resolutions.
    if (!check_open(m_spec, { 0, 1 << 16, 0, 1 << 16, 0, 1, 0, 3 })) {
        close();
        return false;
    }

    // check_open's size cap still admits dimensions that are absurd for a tiny
    // file, so also bound the declared-vs-compressed ratio.
    imagesize_t filesize = m_io ? m_io->size() : Filesystem::file_size(name);
    if (!check_compression_ratio(m_spec, filesize)) {
        close();
        return false;
    }

    if (m_raw)
        m_coeffs = jpeg_read_coefficients(&m_cinfo);
    else
        jpeg_start_decompress(&m_cinfo);  // start working
    if (m_fatalerr) {
        close();
        return false;
    }
    m_next_scanline = 0;  // next scanline we'll read

    // The output dimensions ought to match the header's, but re-validate if
    // libjpeg adjusted them. Reading raw coefficients doesn't necessarily set
    // the output dimensions.
    if (!m_raw
        && (int(m_cinfo.output_width) != m_spec.width
            || int(m_cinfo.output_height) != m_spec.height)) {
        m_spec = ImageSpec(m_cinfo.output_width, m_cinfo.output_height,
                           nchannels, TypeDesc::UINT8);
        if (!check_open(m_spec, { 0, 1 << 16, 0, 1 << 16, 0, 1, 0, 3 })
            || !check_compression_ratio(m_spec, filesize)) {
            close();
            return false;
        }
    }

    // Assume JPEG is in sRGB unless the Exif or XMP tags say otherwise.
    m_spec.set_colorspace("srgb_rec709_scene");

    if (m_cinfo.jpeg_color_space == JCS_CMYK)
        m_spec.attribute("jpeg:ColorSpace", "CMYK");
    else if (m_cinfo.jpeg_color_space == JCS_YCCK)
        m_spec.attribute("jpeg:ColorSpace", "YCbCrK");

    // If the chroma subsampling is detected and matches something
    // we expect, then set an attribute so that it can be preserved
    // in future operations.
    std::string subsampling = comp_info_to_attr(m_cinfo);
    if (!subsampling.empty())
        m_spec.attribute(JPEG_SUBSAMPLING_ATTR, subsampling);

    // A file may split IPTC over several APP13 segments. Decode them as one
    // block at the last one, so IPTC overrides other metadata (e.g. XMP)
    // before that point. Decoding each separately would re-store the growing
    // join of every repeatable tag, quadratic in the segment count.
    std::string iptc;
    jpeg_saved_marker_ptr last_iptc = nullptr;
    for (jpeg_saved_marker_ptr m = m_cinfo.marker_list; m; m = m->next) {
        string_view block;
        if (is_iptc_marker(m)
            && jpeg_iptc_block(string_view((const char*)m->data, m->data_length),
                               block)) {
            append_iim_records(block, iptc);
            last_iptc = m;
        }
    }

    bool iso_gainmap_signal = false;
    for (jpeg_saved_marker_ptr m = m_cinfo.marker_list; m; m = m->next) {
        if (is_iso_gainmap_marker(m))
            iso_gainmap_signal = true;
        if (is_exif_marker(m)) {
            // The block starts with "Exif\0\0", so skip 6 bytes to get
            // to the start of the actual Exif data TIFF directory
            auto exif = cspan<uint8_t>((uint8_t*)m->data + 6,
                                       m->data_length - 6);
            bool ok   = decode_exif(exif, m_spec);
            if (!ok && OIIO::get_int_attribute("imageinput:strict")) {
                errorfmt("Could not decode Exif");
                close();
                return false;
            }
            ok = scan_for_thumbnail(exif);
            if (!ok && OIIO::get_int_attribute("imageinput:strict")) {
                errorfmt("Corrupted thumbnail data");
                close();
                return false;
            }
        } else if (m->marker == (JPEG_APP0 + 1) && m->data_length >= 28
                   && !strncmp((const char*)m->data,
                               "http://ns.adobe.com/xap/1.0/", 28)) {  //NOSONAR
            std::string xml((const char*)m->data, m->data_length);
            bool ok = decode_xmp(xml, m_spec);
            if (!ok && OIIO::get_int_attribute("imageinput:strict")) {
                errorfmt("Corrupted XMP data");
                close();
                return false;
            }
        } else if (is_iptc_marker(m)) {
            string_view block;
            bool ok = jpeg_iptc_block(string_view((const char*)m->data,
                                                  m->data_length),
                                      block);
            if (m == last_iptc)
                decode_iptc_iim(iptc, m_spec);
            if (!ok && OIIO::get_int_attribute("imageinput:strict")) {
                errorfmt("Corrupted IPTC data");
                close();
                return false;
            }
        } else if (m->marker == JPEG_COM) {
            std::string data((const char*)m->data, m->data_length);
            // Additional string metadata can be stored in JPEG files as
            // comment markers in the form "key:value" or "ident:key:value".
            // If the string contains a single colon, we assume key:value.
            // If there's multiple, we try splitting as ident:key:value and
            // check if ident and key are reasonable (in particular, whether
            // ident is a C-style identifier and key is not surrounded by
            // whitespace). If ident passes but key doesn't, assume key:value.
            auto separator = data.find(':');
            if (OIIO::get_int_attribute("jpeg:com_attributes")
                && (separator != std::string::npos && separator > 0)) {
                std::string left  = data.substr(0, separator);
                std::string right = data.substr(separator + 1);
                separator         = right.find(':');
                if (separator != std::string::npos && separator > 0) {
                    std::string mid   = right.substr(0, separator);
                    std::string value = right.substr(separator + 1);
                    if (Strutil::string_is_identifier(left)
                        && (mid == Strutil::trimmed_whitespace(mid))) {
                        // Valid parsing: left is ident, mid is key
                        std::string attribute = left + ":" + mid;
                        if (!m_spec.find_attribute(attribute, TypeDesc::STRING))
                            m_spec.attribute(attribute, value);
                        continue;
                    }
                }
                if (left == Strutil::trimmed_whitespace(left)) {
                    // Valid parsing: left is key, right is value
                    if (!m_spec.find_attribute(left, TypeDesc::STRING))
                        m_spec.attribute(left, right);
                    continue;
                }
            }
            // If we made it this far, treat the comment as a description
            if (!m_spec.find_attribute("ImageDescription", TypeDesc::STRING))
                m_spec.attribute("ImageDescription", data);
        }
    }

    // Handle density/pixelaspect. We need to do this AFTER the exif is
    // decoded, in case it contains useful information.
    float xdensity = m_spec.get_float_attribute("XResolution");
    float ydensity = m_spec.get_float_attribute("YResolution");
    if (m_cinfo.X_density && m_cinfo.Y_density) {
        xdensity = float(m_cinfo.X_density);
        ydensity = float(m_cinfo.Y_density);
        if (xdensity > 1 && ydensity > 1) {
            m_spec.attribute("XResolution", xdensity);
            m_spec.attribute("YResolution", ydensity);
            // We're kind of assuming that if either cinfo.X_density or
            // Y_density is 1, then those fields are only used to indicate
            // pixel aspect ratio, but don't override [XY]Resolution that may
            // have come from the Exif.
        }
    }
    if (xdensity && ydensity) {
        // Pixel aspect ratio SHOULD be computed like this:
        //     float aspect = ydensity / xdensity;
        // But Nuke and Photoshop do it backwards, and so we do, too, because
        // we are lemmings.
        float aspect = xdensity / ydensity;
        if (aspect != 1.0f)
            m_spec.attribute("PixelAspectRatio", aspect);
        if (m_spec.extra_attribs.contains("XResolution")) {
            switch (m_cinfo.density_unit) {
            case 0: m_spec.attribute("ResolutionUnit", "none"); break;
            case 1: m_spec.attribute("ResolutionUnit", "in"); break;
            case 2: m_spec.attribute("ResolutionUnit", "cm"); break;
            }
        }
    }

    if (!read_icc_profile(&m_cinfo, m_spec)) {
        close();
        return false;
    }

    // Try to interpret as Ultra HDR image.
    // The libultrahdr API requires to load the whole file content in memory
    // therefore we first check for a cheap signal of the format to avoid this
    // costly process when not necessary. Two gain map formats are recognized:
    // the legacy Adobe format, signaled by the "hdrgm:Version" XMP attribute,
    // and the ISO 21496-1 format (written by libultrahdr 1.x), signaled by an
    // APP2 "urn:iso:std:" marker.
    // https://developer.android.com/media/platform/hdr-image-format#signal_of_the_format
    if (m_spec.find_attribute("hdrgm:Version") || iso_gainmap_signal)
        m_is_uhdr = read_uhdr(m_io);

    newspec = m_spec;
    return true;
}



bool
JpgInput::bad_icc_profile(string_view msg)
{
    if (!OIIO::get_int_attribute("imageinput:strict"))
        return true;
    errorfmt("Possible corrupt file, could not decode ICC profile: {}", msg);
    return false;
}



bool
JpgInput::read_icc_profile(j_decompress_ptr cinfo, ImageSpec& spec)
{
    bool found      = false;
    int num_markers = 0;
    std::vector<uint8_t> icc_buf;
    unsigned int total_length = 0;
    const int MAX_SEQ_NO      = 255;
    unsigned char marker_present
        [MAX_SEQ_NO
         + 1];  // one extra is used to store the flag if marker is found, set to one if marker is found
    unsigned int data_length[MAX_SEQ_NO + 1];  // store the size of each marker
    unsigned int data_offset[MAX_SEQ_NO + 1];  // store the offset of each marker
    memset(marker_present, 0, (MAX_SEQ_NO + 1));

    for (jpeg_saved_marker_ptr m = cinfo->marker_list; m; m = m->next) {
        if (is_icc_profile_marker(m)) {
            if (!found)
                num_markers = GETJOCTET(m->data[13]);
            else if (num_markers != GETJOCTET(m->data[13]))
                return bad_icc_profile("inconsistent marker count");
            found      = true;
            int seq_no = GETJOCTET(m->data[12]);
            if (seq_no <= 0 || seq_no > num_markers)
                return bad_icc_profile("invalid marker sequence number");
            if (marker_present[seq_no])
                return bad_icc_profile("duplicate marker");
            marker_present[seq_no] = 1;  // flag found marker
            data_length[seq_no]    = m->data_length - ICC_HEADER_SIZE;
        }
    }
    if (!found)
        return true;  // no ICC profile

    for (int seq_no = 1; seq_no <= num_markers; seq_no++) {
        if (marker_present[seq_no] == 0)
            return bad_icc_profile("missing marker");
        data_offset[seq_no] = total_length;
        total_length += data_length[seq_no];
    }

    if (total_length == 0)
        return bad_icc_profile("empty profile");

    icc_buf.resize(total_length * sizeof(JOCTET));

    // and fill it in
    for (jpeg_saved_marker_ptr m = cinfo->marker_list; m; m = m->next) {
        if (is_icc_profile_marker(m)) {
            int seq_no = GETJOCTET(m->data[12]);
            if (data_offset[seq_no] + data_length[seq_no] > icc_buf.size())
                return bad_icc_profile("invalid marker length");
            spancpy(make_span(icc_buf), data_offset[seq_no],
                    make_cspan(m->data + ICC_HEADER_SIZE, data_length[seq_no]),
                    0, data_length[seq_no]);
        }
    }

    // Decode into a scratch spec so a bad profile adds nothing to `spec`.
    ImageSpec icc_spec;
    std::string errormsg;
    if (!decode_icc_profile(icc_buf, icc_spec, errormsg))
        return bad_icc_profile(errormsg);
    spec.attribute("ICCProfile", TypeDesc(TypeDesc::UINT8, total_length),
                   icc_buf.data());
    for (auto& p : icc_spec.extra_attribs)
        spec.extra_attribs.add_or_replace(std::move(p), false);
    return true;
}



bool
JpgInput::read_uhdr(Filesystem::IOProxy* ioproxy)
{
#if defined(USE_UHDR)
    // Read entire file content into buffer.
    const size_t buffer_size = ioproxy->size();
    std::vector<unsigned char> buffer(buffer_size);
    ioproxy->pread(buffer.data(), buffer_size, 0);

    // Check if this is an actual Ultra HDR image.
    const bool detect_uhdr = is_uhdr_image(buffer.data(), buffer.size());
    if (!detect_uhdr)
        return false;

    // Create Ultra HDR decoder.
    // Do not forget to release it once we don't need it,
    // i.e if this function returns false
    // or when we call close().
    m_uhdr_dec = uhdr_create_decoder();

    // Prepare decoder input.
    // Note: we currently do not override any of the
    // default settings.
    uhdr_compressed_image_t uhdr_compressed;
    uhdr_compressed.data     = buffer.data();
    uhdr_compressed.data_sz  = buffer.size();
    uhdr_compressed.capacity = buffer.size();
    uhdr_dec_set_image(m_uhdr_dec, &uhdr_compressed);

    // Decode Ultra HDR image
    // and check for decoding errors.
    uhdr_error_info_t err_info = uhdr_decode(m_uhdr_dec);

    if (err_info.error_code != UHDR_CODEC_OK) {
        errorfmt("Ultra HDR decoding failed with error code {}",
                 int(err_info.error_code));
        if (err_info.has_detail != 0)
            errorfmt("Additional error details: {}", err_info.detail);
        uhdr_release_decoder(m_uhdr_dec);
        return false;
    }

    // Update spec with decoded image properties.
    // Note: we currently only support a subset of all possible
    // Ultra HDR image formats.
    uhdr_raw_image_t* uhdr_raw = uhdr_get_decoded_image(m_uhdr_dec);

    int nchannels;
    TypeDesc desc;
    switch (uhdr_raw->fmt) {
    case UHDR_IMG_FMT_32bppRGBA8888:
        nchannels = 4;
        desc      = TypeDesc::UINT8;
        break;
    case UHDR_IMG_FMT_64bppRGBAHalfFloat:
        nchannels = 4;
        desc      = TypeDesc::HALF;
        break;
    case UHDR_IMG_FMT_24bppRGB888:
        nchannels = 3;
        desc      = TypeDesc::UINT8;
        break;
    default:
        errorfmt("Unsupported Ultra HDR image format: {}", int(uhdr_raw->fmt));
        uhdr_release_decoder(m_uhdr_dec);
        return false;
    }

    ImageSpec newspec = ImageSpec(uhdr_raw->w, uhdr_raw->h, nchannels, desc);
    newspec.extra_attribs = std::move(m_spec.extra_attribs);
    m_spec                = newspec;

    return true;
#else
    return false;
#endif
}



template<typename Tcmyk, typename Trgb>
static void
cmyk_to_rgb(cspan<Tcmyk> cmyk, span<Trgb> rgb)
{
    size_t n = cmyk.size() / 4;
    OIIO_ASSERT(rgb.size() == n * 3);
    for (size_t i = 0; i < n; ++i) {
        // JPEG seems to store CMYK as 1-x
        float C        = convert_type<Tcmyk, float>(cmyk[4 * i + 0]);
        float M        = convert_type<Tcmyk, float>(cmyk[4 * i + 1]);
        float Y        = convert_type<Tcmyk, float>(cmyk[4 * i + 2]);
        float K        = convert_type<Tcmyk, float>(cmyk[4 * i + 3]);
        float R        = C * K;
        float G        = M * K;
        float B        = Y * K;
        rgb[3 * i + 0] = convert_type<float, Trgb>(R);
        rgb[3 * i + 1] = convert_type<float, Trgb>(G);
        rgb[3 * i + 2] = convert_type<float, Trgb>(B);
    }
}



bool
JpgInput::read_native_scanline(int subimage, int miplevel, int y, int /*z*/,
                               void* data)
{
    return read_native_scanlines(subimage, miplevel, y, y + 1,
                                 as_writable_bytes(data, m_spec.scanline_bytes(
                                                             true)));
}



bool
JpgInput::read_native_scanlines(int subimage, int miplevel, int ybegin,
                                int yend, int z, void* data)
{
    if (ybegin >= yend) {
        errorfmt("Invalid scanline range requested: {}-{}", ybegin, yend);
        return false;
    }
    size_t size = m_spec.scanline_bytes(true) * size_t(yend - ybegin);
    return read_native_scanlines(subimage, miplevel, ybegin, yend,
                                 as_writable_bytes(data, size));
}



bool
JpgInput::read_native_scanlines(int subimage, int miplevel, int ybegin,
                                int yend, span<std::byte> data)
{
    lock_guard lock(*this);
    if (!seek_subimage(subimage, miplevel))
        return false;
    if (m_raw)
        return false;
    if (ybegin < 0 || yend > (int)m_cinfo.output_height || ybegin >= yend) {
        // out of range scanlines
        errorfmt(
            "JPEG read_native_scanlines: Out of valid range scanline indices (b={} e={}).",
            ybegin, yend);
        return false;
    }

    // Validate that the span provided can hold the requested scanlines.
    if (!valid_raw_span_size(data, m_spec, m_spec.x, m_spec.x + m_spec.width,
                             ybegin, yend))
        return false;

    if (m_next_scanline > ybegin) {
        // User is trying to read an earlier scanline than the one we're
        // up to.  Easy fix: close the file and re-open.
        // Don't forget to save and restore any configuration settings.
        ImageSpec configsave;
        if (m_config)
            configsave = *m_config;
        ImageSpec dummyspec;
        int subimage = current_subimage();
        if (!close() || !open(m_filename, dummyspec, configsave)
            || !seek_subimage(subimage, 0))
            return false;  // Somehow, the re-open failed
        OIIO_DASSERT(m_next_scanline == 0 && current_subimage() == subimage);
    }

#if defined(USE_UHDR)
    if (m_is_uhdr) {
        uhdr_raw_image_t* uhdr_raw = uhdr_get_decoded_image(m_uhdr_dec);

        unsigned int nbytes;
        switch (uhdr_raw->fmt) {
        case UHDR_IMG_FMT_32bppRGBA8888: nbytes = 4; break;
        case UHDR_IMG_FMT_64bppRGBAHalfFloat: nbytes = 8; break;
        case UHDR_IMG_FMT_24bppRGB888: nbytes = 3; break;
        default: return false;
        }

        const size_t row_size   = uhdr_raw->stride[UHDR_PLANE_PACKED] * nbytes;
        unsigned char* top_left = static_cast<unsigned char*>(
            uhdr_raw->planes[UHDR_PLANE_PACKED]);
        unsigned char* row_data_start = top_left + row_size * ybegin;
        memcpy(data.data(), row_data_start, row_size * (yend - ybegin));

        return true;
    }
#endif

    // Set up our custom error handler
    if (setjmp(m_jerr.setjmp_buffer)) {
        // Jump to here if there's a libjpeg internal error
        return false;
    }

    int64_t nscanlines = yend - ybegin;
    size_t sl_bytes    = m_spec.scanline_bytes(true /*native*/);
    JSAMPLE** readdata = OIIO_ALLOCA(JSAMPLE*, nscanlines);
    for (int64_t i = 0; i < nscanlines; ++i)
        readdata[i] = reinterpret_cast<JSAMPLE*>(&data[i * sl_bytes]);

    if (m_cmyk) {
        // If the file's data is CMYK, read into a 4-channel buffer, then
        // we'll have to convert.
        m_cmyk_buf.resize(m_spec.width * 4 * nscanlines);
        for (int64_t i = 0; i < nscanlines; ++i)
            readdata[i] = reinterpret_cast<JSAMPLE*>(m_cmyk_buf.data()
                                                     + i * m_spec.width * 4);
        OIIO_DASSERT(m_spec.nchannels == 3);
    }

    // If we need to skip scanlines to get to the first requested one...
    for (; m_next_scanline < ybegin; ++m_next_scanline) {
        // Keep reading until we've read the scanline we really need
        if (jpeg_read_scanlines(&m_cinfo, readdata, 1) != 1 || m_fatalerr) {
            errorfmt("JPEG failed scanline read (\"{}\")", filename());
            return false;
        }
    }

    for (int y = ybegin; y < yend;) {
        int toread = y - ybegin;
        int r      = jpeg_read_scanlines(&m_cinfo, readdata + toread, yend - y);
        if (r == 0 || m_fatalerr) {
            errorfmt(
                "JPEG failed scanline reading scanlines {}-{} from \"{}\" (returned {})",
                y, yend, filename(), r);
            return false;
        }
        y += r;
    }
    m_next_scanline = yend;

    if (m_cmyk) {
        for (int64_t i = 0; i < nscanlines; ++i)
            cmyk_to_rgb(make_cspan(readdata[i], m_spec.width * 4),
                        span_cast<unsigned char>(data).subspan(
                            m_spec.width * 3 * i, m_spec.width * 3));
    }

    return true;
}



bool
JpgInput::close()
{
    if (ioproxy_opened()) {
        // unnecessary?  jpeg_abort_decompress (&m_cinfo);
        if (m_decomp_create)
            jpeg_destroy_decompress(&m_cinfo);
        m_decomp_create = false;
#if defined(USE_UHDR)
        if (m_is_uhdr)
            uhdr_release_decoder(m_uhdr_dec);
        m_is_uhdr = false;
#endif
        close_file();
    }
    init();  // Reset to initial state
    return true;
}



bool
JpgInput::scan_for_thumbnail(cspan<uint8_t> exif)
{
    if (exif.size() < 2)
        return false;

    // Note: the thumbnail is a self-contained JPEG stream, so its marker
    // segment fields are big endian no matter what byte order the enclosing
    // Exif block uses.

    const uint8_t* soi_ptr = nullptr;
    const uint8_t* eoi_ptr = nullptr;

    size_t i = 0;
    while (i < exif.size() - 1) {
        if (exif[i] == 0xFF && exif[i + 1] == 0xD8) {
            soi_ptr = &exif[i];
            break;
        }
        i++;
    }

    if (!soi_ptr)
        return true;

    // extract image properties along the way
    uint16_t width  = 0;
    uint16_t height = 0;
    int numchan     = 0;

    // Read the length that follows the marker byte at exif[i] and advance i
    // past the segment it describes. The length counts itself, so anything
    // below 2, or a segment whose last byte falls outside the Exif block,
    // means the thumbnail stream is corrupt.
    auto skip_segment = [&]() -> bool {
        if (i + 2 >= exif.size())
            return false;
        size_t length = (exif[i + 1] << 8) + exif[i + 2];
        if (length < 2 || i + length >= exif.size())
            return false;
        i += length - 2;
        return true;
    };

    while (i < exif.size() - 1) {
        if (exif[i++] == 0xFF) {
            const auto marker = exif[i];
            if (marker == 0xD9) {
                eoi_ptr = &exif[i] + 1;  // one past (exclusive)
                break;
            } else if (marker == 0xC0 || marker == 0xC2) {
                if (i + 8 >= exif.size())
                    return false;
                height  = (exif[i + 4] << 8) + exif[i + 5];
                width   = (exif[i + 6] << 8) + exif[i + 7];
                numchan = exif[i + 8];

                if (!skip_segment())
                    return false;
            } else if ((marker >= 0xC0 && marker < 0xD0)
                       || (marker > 0xD9 && marker <= 0xFE)) {
                // Skip ahead for markers that have an associated length
                if (!skip_segment())
                    return false;
            }
        }
    }

    if (eoi_ptr) {
        m_thumbnail_data = cspan<uint8_t>(soi_ptr, eoi_ptr);
        m_spec.attribute("thumbnail_width", width);
        m_spec.attribute("thumbnail_height", height);
        m_spec.attribute("thumbnail_nchannels", numchan);
    }
    return true;
}



bool
JpgInput::get_thumbnail(ImageBuf& thumb, int subimage)
{
    if (!m_decomp_create) {
        errorfmt("ImageInput hasn't been initialized properly");
        return false;
    }

    if (m_thumbnail_data.empty()) {
        errorfmt("No thumbnail found");
        return false;
    }

    auto image_input = OIIO::ImageInput::create("jpeg", false);
    if (image_input == nullptr) {
        errorfmt("OIIO::ImageInput::create(\"jpeg\") error");
        return false;
    }

    Filesystem::IOMemReader proxy(m_thumbnail_data.data(),
                                  m_thumbnail_data.size());
    bool result = image_input->valid_file(&proxy);
    if (!result) {
        errorfmt("the thumbnail is not a valid image of type \"jpeg\"");
        return false;
    }

    ImageSpec temp_spec, image_spec;
    Filesystem::IOProxy* pp = &proxy;
    temp_spec.attribute("oiio:ioproxy", TypeDesc::PTR, &pp);

    result = image_input->open("", image_spec, temp_spec);
    if (!result) {
        errorfmt("{}", image_input->geterror());
        return false;
    }

    thumb.reset(image_spec);

    result = image_input->read_image(0, 0, 0, image_spec.nchannels,
                                     image_spec.format, thumb.localpixels());

    if (!result) {
        errorfmt("{}", image_input->geterror());
        image_input->close();
        return false;
    }

    image_input->close();
    return true;
}


OIIO_PLUGIN_NAMESPACE_END
