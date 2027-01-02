// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <OpenImageIO/fmath.h>
#include <OpenImageIO/strutil.h>

#include "fits_pvt.h"

OIIO_PLUGIN_NAMESPACE_BEGIN

using namespace fits_pvt;


// Obligatory material to make this a recognizable imageio plugin
OIIO_PLUGIN_EXPORTS_BEGIN

OIIO_EXPORT ImageOutput*
fits_output_imageio_create()
{
    return new FitsOutput;
}

OIIO_EXPORT const char* fits_output_extensions[] = { "fits", nullptr };

OIIO_PLUGIN_EXPORTS_END



int
FitsOutput::supports(string_view feature) const
{
    return (feature == "multiimage" || feature == "alpha"
            || feature == "nchannels" || feature == "random_access"
            || feature == "noimage" || feature == "arbitrary_metadata"
            || feature == "exif"    // Because of arbitrary_metadata
            || feature == "iptc");  // Because of arbitrary_metadata
}



bool
FitsOutput::open(const std::string& name, const ImageSpec& spec, OpenMode mode)
{
    close();
    if (!check_open(mode, spec, { 0, 1 << 30, 0, 1 << 30, 0, 1, 0, 1 << 10 }))
        return false;

    m_filename = name;

    if (m_spec.format == TypeDesc::UNKNOWN)  // if unknown, default to float
        m_spec.set_format(TypeDesc::FLOAT);
    // FITS only supports signed short and int pixels
    if (m_spec.format == TypeDesc::USHORT)
        m_spec.format = TypeDesc::SHORT;
    else if (m_spec.format == TypeDesc::UINT)
        m_spec.format = TypeDesc::INT;

    // checking if the file exists and can be opened in WRITE mode
    m_fd = Filesystem::fopen(m_filename, mode == AppendSubimage ? "r+b" : "wb");
    if (!m_fd) {
        errorfmt("Could not open \"{}\"", m_filename);
        return false;
    }

    create_fits_header();

    // now we can get the current position in the file
    // we will need it int the write_native_scanline method
    fgetpos(m_fd, &m_filepos);

    // If user asked for tiles -- which this format doesn't support, emulate
    // it by buffering the whole image.
    if (m_spec.tile_width && m_spec.tile_height)
        m_tilebuffer.resize(m_spec.image_bytes());

    return true;
}



bool
FitsOutput::write_scanline(int y, int /*z*/, TypeDesc format, const void* data,
                           stride_t xstride)
{
    if (m_spec.width == 0 && m_spec.height == 0)
        return true;
    if (y < m_spec.y || y >= m_spec.y + m_spec.height) {
        errorfmt("Attempt to write out-of-range scanline {} to {}", y,
                 m_filename);
        return false;
    }
    y -= m_spec.y;

    data = to_native_scanline(format, data, xstride, m_scratch);

    std::vector<unsigned char> data_tmp(m_spec.scanline_bytes(), 0);
    memcpy(&data_tmp[0], data, m_spec.scanline_bytes());

    // in FITS image data is stored in big-endian so we have to switch to
    // big-endian on little-endian machines
    if (littleendian()) {
        if (m_bitpix == 16)
            swap_endian((unsigned short*)&data_tmp[0],
                        data_tmp.size() / sizeof(unsigned short));
        else if (m_bitpix == 32)
            swap_endian((unsigned int*)&data_tmp[0],
                        data_tmp.size() / sizeof(unsigned int));
        else if (m_bitpix == -32)
            swap_endian((float*)&data_tmp[0], data_tmp.size() / sizeof(float));
        else if (m_bitpix == -64)
            swap_endian((double*)&data_tmp[0],
                        data_tmp.size() / sizeof(double));
    }

    if (m_spec.nchannels == 1) {
        // computing scanline offset
        long scanline_off = (m_spec.height - 1 - y) * m_spec.scanline_bytes();
        fseek(m_fd, scanline_off, SEEK_CUR);
        size_t byte_count = fwrite(&data_tmp[0], 1, data_tmp.size(), m_fd);
        fsetpos(m_fd, &m_filepos);
        return byte_count == data_tmp.size();
    }

    // Channels are stored as separate contiguous width x height planes
    // (NAXIS3 = nchannels), the only real-world FITS color-cube convention,
    // so de-interleave this scanline and write each channel's row into its
    // own plane.
    size_t comp_size   = m_spec.format.size();
    size_t row_bytes   = size_t(m_spec.width) * comp_size;
    size_t plane_bytes = row_bytes * size_t(m_spec.height);
    long row_off       = (m_spec.height - 1 - y) * long(row_bytes);
    std::vector<unsigned char> chan_row(row_bytes);
    bool ok = true;
    for (int c = 0; c < m_spec.nchannels; ++c) {
        for (int x = 0; x < m_spec.width; ++x)
            memcpy(&chan_row[size_t(x) * comp_size],
                   &data_tmp[(size_t(x) * m_spec.nchannels + c) * comp_size],
                   comp_size);
        fsetpos(m_fd, &m_filepos);
        fseek(m_fd, long(c * plane_bytes) + row_off, SEEK_CUR);
        size_t byte_count = fwrite(&chan_row[0], 1, row_bytes, m_fd);
        ok &= (byte_count == row_bytes);
    }
    fsetpos(m_fd, &m_filepos);
    return ok;
}



bool
FitsOutput::write_tile(int x, int y, int z, TypeDesc format, const void* data,
                       stride_t xstride, stride_t ystride, stride_t zstride)
{
    // Emulate tiles by buffering the whole image
    return copy_tile_to_image_buffer(x, y, z, format, data, xstride, ystride,
                                     zstride, &m_tilebuffer[0]);
}



bool
FitsOutput::close(void)
{
    if (!m_fd) {  // already closed
        init();
        return true;
    }

    bool ok = true;
    if (m_spec.tile_width) {
        // Handle tile emulation -- output the buffered pixels
        OIIO_ASSERT(m_tilebuffer.size());
        ok &= write_scanlines(m_spec.y, m_spec.y + m_spec.height, 0,
                              m_spec.format, &m_tilebuffer[0]);
        std::vector<unsigned char>().swap(m_tilebuffer);
    }

    // FITS requires the data to be zero-padded to a whole block
    if (Filesystem::fseek(m_fd, 0, SEEK_END) == 0) {
        size_t pad = (HEADER_SIZE - Filesystem::ftell(m_fd) % HEADER_SIZE)
                     % HEADER_SIZE;
        std::vector<char> zeros(pad, 0);
        ok &= (fwrite(zeros.data(), 1, pad, m_fd) == pad);
    }

    fclose(m_fd);
    init();
    return ok;
}



void
FitsOutput::create_fits_header(void)
{
    std::string header;
    create_basic_header(header);

    //we add all keywords stored in ImageSpec to the FITS file
    for (size_t i = 0; i < m_spec.extra_attribs.size(); ++i) {
        std::string keyname = m_spec.extra_attribs[i].name().string();

        // "oiio:" attributes, and ones prefixed with the name of another
        // format, are hints rather than metadata to store.
        if (Strutil::istarts_with(keyname, "oiio:"))
            continue;
        if (size_t colon = keyname.find(':'); colon != std::string::npos) {
            std::string prefix = Strutil::lower(keyname.substr(0, colon));
            if (prefix != format_name() && is_imageio_format_name(prefix))
                continue;
        }

        std::string value;
        TypeDesc attr_format = m_spec.extra_attribs[i].type();
        if (attr_format == TypeDesc::STRING) {
            value = *(const char**)m_spec.extra_attribs[i].data();
        } else if (attr_format == TypeDesc::INT) {
            int val = (*(int*)m_spec.extra_attribs[i].data());
            value   = num2str((float)val);
        } else if (attr_format == TypeDesc::FLOAT) {
            float val = (*(float*)m_spec.extra_attribs[i].data());
            value     = num2str(val);
        }

        // Comment, History and Hierarch attributes contains multiple line of
        // COMMENT, HISTORY and HIERARCH keywords, so we have to split them before
        // adding to the file
        std::vector<std::string> values;
        if (keyname == "Comment" || keyname == "History"
            || keyname == "Hierarch") {
            Strutil::split(value, values, m_sep);
            for (const auto& value : values)
                header += create_card(keyname, value);
            continue;
        }

        // FITS use Date keyword for dates so we convert our DateTime attribute
        // to Date format before adding it to the FITS file
        if (keyname == "DateTime") {
            string_view d(value);
            if (d.size() < 10)
                continue;  // Not enough for even YYYY:MM:DD
            auto field = [&](size_t pos) {
                return Strutil::stoi(d.substr(pos));
            };
            std::string fdate = Strutil::format("{:04}-{:02}-{:02}", field(0),
                                                field(5), field(8));
            if (d.size() >= 19)
                fdate += Strutil::format("T{:02}:{:02}:{:02}", field(11),
                                         field(14), field(17));
            keyname = "Date";
            value   = fdate;
        }

        header += create_card(keyname, value);
    }

    header += "END";
    // header size must be multiple of HEADER_SIZE
    const int hsize = HEADER_SIZE - header.size() % HEADER_SIZE;
    if (hsize)
        header.resize(header.size() + hsize, ' ');

    size_t byte_count = fwrite(&header[0], 1, header.size(), m_fd);
    if (byte_count != header.size()) {
        // FIXME Bad Write
        errorfmt("Bad header write (err {})", byte_count);
    }
}



void
FitsOutput::create_basic_header(std::string& header)
{
    // the first word in the header is SIMPLE, that informs if given
    // file is standard FITS file (T) or isn't (F)
    // we always set this value for T
    std::string key;
    if (m_simple) {
        header += create_card("SIMPLE", "T");
        m_simple = false;
    } else
        header += create_card("XTENSION", "IMAGE   ");

    // next, we add BITPIX value that represent how many bpp we need
    switch (m_spec.format.basetype) {
    case TypeDesc::CHAR:
    case TypeDesc::UCHAR: m_bitpix = 8; break;
    case TypeDesc::SHORT:
    case TypeDesc::USHORT: m_bitpix = 16; break;
    case TypeDesc::INT:
    case TypeDesc::UINT: m_bitpix = 32; break;
    case TypeDesc::HALF:
    case TypeDesc::FLOAT: m_bitpix = -32; break;
    case TypeDesc::DOUBLE: m_bitpix = -64; break;
    default:
        m_bitpix = -32;  // punt: default to 32 bit float
        break;
    }
    header += create_card("BITPIX", num2str(m_bitpix));

    // NAXIS inform how many dimension have the image.
    // we deal only with 2D images so this value is always set to 2.
    // But we make a multi-channel FITS look like 3 axes and hope it's
    // not confused with a volume.
    int axes = 0;
    if (m_spec.width != 0 || m_spec.height != 0)
        axes = 2;
    if (m_spec.nchannels > 1)
        axes += 1;
    header += create_card("NAXIS", num2str(axes));

    // now we save NAXIS1, NAXIS2 (and NAXIS3 for multi-channel images)
    if (m_spec.nchannels == 1) {
        header += create_card("NAXIS1", num2str(m_spec.width));
        header += create_card("NAXIS2", num2str(m_spec.height));
    } else {
        // One full-resolution plane per channel (NAXIS3 = nchannels), the
        // only real-world FITS color-cube convention.
        header += create_card("NAXIS1", num2str(m_spec.width));
        header += create_card("NAXIS2", num2str(m_spec.height));
        header += create_card("NAXIS3", num2str(m_spec.nchannels));
    }
}

OIIO_PLUGIN_NAMESPACE_END
