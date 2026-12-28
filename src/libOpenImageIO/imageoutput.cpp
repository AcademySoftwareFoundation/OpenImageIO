// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>

#include <tsl/robin_map.h>

#include <OpenImageIO/dassert.h>
#include <OpenImageIO/deepdata.h>
#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/fmath.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/plugin.h>
#include <OpenImageIO/strutil.h>
#include <OpenImageIO/thread.h>
#include <OpenImageIO/typedesc.h>

#include "imageio_abi.h"
#include "imageio_pvt.h"



// This file implements v3_3::ImageOutput. It is also compiled by
// imageoutput_v3_1.cpp, to implement v3_1::ImageOutput.
OIIO_NAMESPACE_ABI_BEGIN

static_assert(std::is_same_v<ImageOutput::ImageInput, OIIO_ABI_NS::ImageInput>,
              "ImageOutput must use the ImageInput of its own ABI version");


// How many scanlines does this file want to be written at a time? Formats
// that store scanlines in indivisible groups say so in "oiio:RowsPerChunk"
// when they open the file for writing. If the format doesn't say, pick 64.
static int
safe_rows_per_chunk(const ImageSpec& spec)
{
    int rpc = spec.get_int_attribute("oiio:RowsPerChunk", 0);
    return rpc > 0 ? rpc : 64;
}


using namespace pvt;
using namespace OIIO::pvt;


// Store an error message per thread, for a specific ImageOutput (keyed by
// the ImageOutput's unique id). Wrapped in a small struct carrying an "alive"
// flag set false by its own destructor, so that an ImageOutput destroyed
// during thread/program teardown -- after this thread_local has already been
// destroyed (the static destruction order fiasco) -- can detect that and skip
// touching the dead map.
namespace {
struct OutputErrorMessages {
    tsl::robin_map<uint64_t, std::string> map;
    bool alive = true;
    ~OutputErrorMessages() { alive = false; }
};
}  // namespace
OIIO_TLS_OBJECT(output_error_messages, OutputErrorMessages)

static std::atomic_int64_t output_next_id(0);


// The v3_1 layout is frozen: a plugin may bring along its own OIIO 3.1 or 3.2
// library, and so hand us an Impl allocated by that library.
class ImageOutput::Impl {
public:
    Impl() : m_id(++output_next_id), m_threads(int(OIIO::pvt::oiio_threads)) {}

    // Unneeded?
    //  // So we can lock this ImageOutput for the thread-safe methods.
    //  std::recursive_mutex m_mutex;

    uint64_t m_id;
    std::atomic<int> m_threads { 0 };

    // The IOProxy object we will use for all I/O operations.
    Filesystem::IOProxy* m_io = nullptr;
    // The "local" proxy that we will create to use if the user didn't
    // supply a proxy for us to use.
    std::unique_ptr<Filesystem::IOProxy> m_io_local;
};



void
ImageOutput::impl_deleter(Impl* impl)
{
    delete impl;
}



void*
ImageOutput::operator new(size_t size)
{
    void* ptr = ::operator new(size);
    return ptr;
}



void
ImageOutput::operator delete(void* ptr)
{
    ImageOutput* in = (ImageOutput*)ptr;
    ::operator delete(in);
}



ImageOutput::ImageOutput() : m_impl(new Impl, impl_deleter)
{
}



ImageOutput::~ImageOutput()
{
    // Erase any leftover error for this ImageOutput so the per-thread map does
    // not grow without bound when many outputs are created. Guard against the
    // static destruction order fiasco: if the thread_local map has already
    // been destroyed, its 'alive' flag is false and we must not touch it.
    // TODO: this only clears the entry if we are destroyed on the same thread
    // that accumulated the error; cross-thread errors still leak.
    if (output_error_messages().alive)
        output_error_messages().map.erase(m_impl->m_id);
}



// Utility: Make sure the provided data span is the right size for the
// image described by spec and datatype. If they don't match, issue an
// error and return false.
static bool
check_span_size(ImageOutput* out, string_view caller, const ImageSpec& spec,
                TypeDesc datatype, imagesize_t npixels,
                const image_span<const std::byte>& data)
{
    // One of two things must be correct: Either format is Unknown and the
    // total byte size needs to match the "native" size, or the format is
    // concrete and the number of value must match (it's ok if the size
    // doesn't match, since a data type conversion will occur).
    if (datatype.is_unknown()) {  // Unknown assumes native chan types
        size_t sz = npixels * spec.pixel_bytes(true);
        if (sz != data.size_bytes()) {
            out->errorfmt(
                "{}: image_span size is incorrect ({} bytes vs {} needed)",
                caller, data.size_bytes(), sz);
            return false;
        }
    } else {  // single concrete type
        size_t nvals = npixels * size_t(spec.nchannels);
        if (nvals != data.nvalues()) {
            out->errorfmt(
                "{}: image_span size is incorrect ({} values vs {} needed)",
                caller, data.nvalues(), nvals);
            return false;
        }
    }
    return true;
}



bool
ImageOutput::write_scanline(int /*y*/, int /*z*/, TypeDesc /*format*/,
                            const void* /*data*/, stride_t /*xstride*/)
{
    // Default implementation: don't know how to write scanlines
    return false;
}



bool
ImageOutput::write_scanline(int y, TypeDesc format,
                            const image_span<const std::byte>& data)
{
    if (y < m_spec.y || y >= (m_spec.y + m_spec.height)) {
        errorfmt("write_scanlines: Invalid scanline index {}", y);
        return false;
    }
    if (!check_span_size(this, "write_scanline", m_spec, format, m_spec.width,
                         data))
        return false;

    // Default implementation (for now): call the old pointer+stride
    return write_scanline(y, 0, format, data.data(), data.xstride());
}



bool
ImageOutput::write_scanlines(int ybegin, int yend, int z, TypeDesc format,
                             const void* data, stride_t xstride,
                             stride_t ystride)
{
    if (ybegin < m_spec.y || yend > (m_spec.y + m_spec.height)
        || ybegin >= yend) {
        errorfmt("write_scanlines: Invalid scanline range {}-{}", ybegin, yend);
        return false;
    }
    // Default implementation: write each scanline individually
    stride_t native_pixel_bytes = (stride_t)m_spec.pixel_bytes(true);
    if (format == TypeDesc::UNKNOWN && xstride == AutoStride)
        xstride = native_pixel_bytes;
    stride_t zstride = AutoStride;
    m_spec.auto_stride(xstride, ystride, zstride, format, m_spec.nchannels,
                       m_spec.width, yend - ybegin);
    bool ok = true;
    for (int y = ybegin; ok && y < yend; ++y) {
        ok &= write_scanline(y, z, format, data, xstride);
        data = (char*)data + ystride;
    }
    return ok;
}



bool
ImageOutput::write_scanlines(int ybegin, int yend, TypeDesc format,
                             const image_span<const std::byte>& data)
{
    if (ybegin < m_spec.y || yend > (m_spec.y + m_spec.height)
        || ybegin >= yend) {
        errorfmt("write_scanlines: Invalid scanline range {}-{}", ybegin, yend);
        return false;
    }
    if (!check_span_size(this, "write_scanlines", m_spec, format,
                         m_spec.width * size_t(yend - ybegin), data))
        return false;

    // Default implementation (for now): call the old pointer+stride
    return write_scanlines(ybegin, yend, 0, format, data.data(), data.xstride(),
                           data.ystride());
}



bool
ImageOutput::write_tile(int /*x*/, int /*y*/, int /*z*/, TypeDesc /*format*/,
                        const void* /*data*/, stride_t /*xstride*/,
                        stride_t /*ystride*/, stride_t /*zstride*/)
{
    // Default implementation: don't know how to write tiles
    return false;
}



bool
ImageOutput::write_tile(int x, int y, int z, TypeDesc format,
                        const image_span<const std::byte>& data)
{
    if (!check_span_size(this, "write_tile", m_spec, format,
                         m_spec.tile_pixels(), data))
        return false;

    // Default implementation (for now): call the old pointer+stride
    return write_tile(x, y, z, format, data.data(), data.xstride(),
                      data.ystride(), data.zstride());
}



bool
ImageOutput::write_tiles(int xbegin, int xend, int ybegin, int yend, int zbegin,
                         int zend, TypeDesc format, const void* data,
                         stride_t xstride, stride_t ystride, stride_t zstride)
{
    if (!m_spec.valid_tile_range(xbegin, xend, ybegin, yend, zbegin, zend))
        return false;

    // Default implementation: write each tile individually
    stride_t native_pixel_bytes = (stride_t)m_spec.pixel_bytes(true);
    if (format == TypeDesc::UNKNOWN && xstride == AutoStride)
        xstride = native_pixel_bytes;
    m_spec.auto_stride(xstride, ystride, zstride, format, m_spec.nchannels,
                       xend - xbegin, yend - ybegin);

    bool ok            = true;
    stride_t pixelsize = format.size() * m_spec.nchannels;
    std::unique_ptr<char[]> buf;
    for (int z = zbegin; z < zend; z += std::max(1, m_spec.tile_depth)) {
        int zd = std::min(zend - z, m_spec.tile_depth);
        for (int y = ybegin; y < yend; y += m_spec.tile_height) {
            char* tilestart = ((char*)data + (z - zbegin) * zstride
                               + (y - ybegin) * ystride);
            int yh          = std::min(yend - y, m_spec.tile_height);
            for (int x = xbegin; ok && x < xend; x += m_spec.tile_width) {
                int xw = std::min(xend - x, m_spec.tile_width);
                // Full tiles are written directly into the user buffer, but
                // Partial tiles (such as at the image edge) are copied into
                // a padded buffer to stage them.
                if (xw == m_spec.tile_width && yh == m_spec.tile_height
                    && zd == m_spec.tile_depth) {
                    ok &= write_tile(x, y, z, format, tilestart, xstride,
                                     ystride, zstride);
                } else {
                    if (!buf.get()) {
                        const size_t sz = pixelsize * m_spec.tile_pixels();
                        buf.reset(new char[sz]);
                        // Not all pixels will be initialized, so we set them to zero here.
                        // This will avoid generation of NaN, FPEs and valgrind errors.
                        memset(buf.get(), 0, sz);
                    }
                    OIIO::copy_image(m_spec.nchannels, xw, yh, zd, tilestart,
                                     pixelsize, xstride, ystride, zstride,
                                     &buf[0], pixelsize,
                                     pixelsize * m_spec.tile_width,
                                     pixelsize * m_spec.tile_pixels());
                    ok &= write_tile(x, y, z, format, &buf[0], pixelsize,
                                     pixelsize * m_spec.tile_width,
                                     pixelsize * m_spec.tile_pixels());
                }
                tilestart += m_spec.tile_width * xstride;
            }
        }
    }
    return ok;
}



bool
ImageOutput::write_tiles(int xbegin, int xend, int ybegin, int yend, int zbegin,
                         int zend, TypeDesc format,
                         const image_span<const std::byte>& data)
{
    // Default implementation (for now): call the old pointer+stride
    return write_tiles(xbegin, xend, ybegin, yend, zbegin, zend, format,
                       data.data(), data.xstride(), data.ystride(),
                       data.zstride());
}



bool
ImageOutput::write_rectangle(int /*xbegin*/, int /*xend*/, int /*ybegin*/,
                             int /*yend*/, int /*zbegin*/, int /*zend*/,
                             TypeDesc /*format*/, const void* /*data*/,
                             stride_t /*xstride*/, stride_t /*ystride*/,
                             stride_t /*zstride*/)
{
    return false;
}



bool
ImageOutput::write_rectangle(int /*xbegin*/, int /*xend*/, int /*ybegin*/,
                             int /*yend*/, int /*zbegin*/, int /*zend*/,
                             TypeDesc /*format*/,
                             const image_span<const std::byte>& /*data*/)
{
    return false;
}



bool
ImageOutput::write_deep_scanlines(int /*ybegin*/, int /*yend*/, int /*z*/,
                                  const DeepData& /*deepdata*/)
{
    return false;  // default: doesn't support deep images
}



bool
ImageOutput::write_deep_tiles(int /*xbegin*/, int /*xend*/, int /*ybegin*/,
                              int /*yend*/, int /*zbegin*/, int /*zend*/,
                              const DeepData& /*deepdata*/)
{
    return false;  // default: doesn't support deep images
}



bool
ImageOutput::write_deep_image(const DeepData& deepdata)
{
    if (m_spec.depth > 1) {
        errorfmt("write_deep_image is not supported for volume (3D) images.");
        return false;
        // FIXME? - not implementing 3D deep images for now.  The only
        // format that supports deep images at this time is OpenEXR, and
        // it doesn't support volumes.
    }
    if (m_spec.tile_width) {
        // Tiled image
        return write_deep_tiles(m_spec.x, m_spec.x + m_spec.width, m_spec.y,
                                m_spec.y + m_spec.height, m_spec.z,
                                m_spec.z + m_spec.depth, deepdata);
    } else {
        // Scanline image
        return write_deep_scanlines(m_spec.y, m_spec.y + m_spec.height, 0,
                                    deepdata);
    }
}



int
ImageOutput::send_to_output(const char* /*format*/, ...)
{
    // FIXME -- I can't remember how this is supposed to work
    return 0;
}



int
ImageOutput::send_to_client(const char* /*format*/, ...)
{
    // FIXME -- I can't remember how this is supposed to work
    return 0;
}



void
ImageOutput::append_error(string_view message) const
{
    if (message.size() && message.back() == '\n')
        message.remove_suffix(1);
    std::string& err_str = output_error_messages().map[m_impl->m_id];
    OIIO_DASSERT(
        err_str.size() < 1024 * 1024 * 16
        && "Accumulated error messages > 16MB. Try checking return codes!");
    if (err_str.size() && err_str.back() != '\n')
        err_str += '\n';
    err_str.append(message.begin(), message.end());
}



const void*
ImageOutput::to_native_scanline(TypeDesc format, const void* data,
                                stride_t xstride,
                                std::vector<unsigned char>& scratch,
                                unsigned int dither, int yorigin, int zorigin)
{
    return to_native_rectangle(0, m_spec.width, 0, 1, 0, 1, format, data,
                               xstride, 0, 0, scratch, dither, m_spec.x,
                               yorigin, zorigin);
}



const void*
ImageOutput::to_native_tile(TypeDesc format, const void* data, stride_t xstride,
                            stride_t ystride, stride_t zstride,
                            std::vector<unsigned char>& scratch,
                            unsigned int dither, int xorigin, int yorigin,
                            int zorigin)
{
    return to_native_rectangle(0, m_spec.tile_width, 0, m_spec.tile_height, 0,
                               std::max(1, m_spec.tile_depth), format, data,
                               xstride, ystride, zstride, scratch, dither,
                               xorigin, yorigin, zorigin);
}



const void*
ImageOutput::to_native_rectangle(int xbegin, int xend, int ybegin, int yend,
                                 int zbegin, int zend, TypeDesc format,
                                 const void* data, stride_t xstride,
                                 stride_t ystride, stride_t zstride,
                                 std::vector<unsigned char>& scratch,
                                 unsigned int dither, int xorigin, int yorigin,
                                 int zorigin)
{
    // native_pixel_bytes is the size of a pixel in the FILE, including
    // the per-channel format, if specified when the file was opened.
    stride_t native_pixel_bytes = (stride_t)m_spec.pixel_bytes(true);
    // perchanfile is true if the spec has different per-channel data types
    // and the file format supports that feature.
    bool perchanfile = m_spec.channelformats.size()
                       && supports("channelformats");
    // native_data is true if the user is passing data in the native format
    bool native_data           = (format == TypeDesc::UNKNOWN
                                  || (format == m_spec.format && !perchanfile));
    stride_t input_pixel_bytes = native_data ? native_pixel_bytes
                                             : stride_t(format.size()
                                                        * m_spec.nchannels);
    // If user is passing native data and it's all one type, go ahead and
    // set format correctly.
    if (format == TypeDesc::UNKNOWN && !perchanfile)
        format = m_spec.format;
    // If the user is passing native data and they've left xstride set
    // to Auto, then we know it's the native pixel size.
    if (native_data && xstride == AutoStride)
        xstride = native_pixel_bytes;
    // Fill in the rest of the strides that haven't been set.
    m_spec.auto_stride(xstride, ystride, zstride, format, m_spec.nchannels,
                       xend - xbegin, yend - ybegin);

    // Compute width and height from the rectangle extents
    int width  = xend - xbegin;
    int height = yend - ybegin;
    int depth  = zend - zbegin;

    // Do the strides indicate that the data area is contiguous?
    bool contiguous;
    if (native_data) {
        // If it's native data, it had better be contiguous by the
        // file's definition.
        contiguous = (xstride == (stride_t)(m_spec.pixel_bytes(native_data)));
    } else {
        // If it's not native data, we only care if the user's buffer
        // is contiguous.
        contiguous = (xstride == (stride_t)(format.size() * m_spec.nchannels));
    }
    contiguous &= ((ystride == xstride * width || height == 1)
                   && (zstride == ystride * height || depth == 1));

    if (native_data && contiguous) {
        // Data are already in the native format and contiguous
        // just return a ptr to the original data.
        return data;
    }

    imagesize_t rectangle_pixels = stride_t(width) * stride_t(height) * depth;
    imagesize_t rectangle_values = rectangle_pixels * m_spec.nchannels;
    imagesize_t native_rectangle_bytes = rectangle_pixels * native_pixel_bytes;

    // Cases to handle:
    // 1. File has per-channel data, user passes native data -- this has
    //    already returned above, since the data didn't need munging.
    // 2. File has per-channel data, user passes some other data type
    // 3. File has uniform data, user passes some other data type
    // 4. File has uniform data, user passes the right data -- note that
    //    this case already returned if the user data was contiguous

    // Handle the per-channel format case (#2) where the user is passing
    // a non-native buffer.
    if (perchanfile) {
        OIIO_DASSERT(
            (contiguous || !native_data)
            && "Per-channel native output requires contiguous strides");
        OIIO_DASSERT(format != TypeDesc::UNKNOWN);
        OIIO_DASSERT(m_spec.channelformats.size() == (size_t)m_spec.nchannels);
        scratch.resize(native_rectangle_bytes);
        size_t offset = 0;
        for (int c = 0; c < m_spec.nchannels; ++c) {
            TypeDesc chanformat = m_spec.channelformats[c];
            convert_image(1 /* channels */, width, height, depth,
                          (char*)data + c * format.size(), format, xstride,
                          ystride, zstride, &scratch[offset], chanformat,
                          native_pixel_bytes, AutoStride, AutoStride);
            offset += chanformat.size();
        }
        return &scratch[0];
    }

    // The remaining code is where all channels in the file have the
    // same data type, which may or may not be what the user passed in
    // (cases #3 and #4 above).
    imagesize_t contiguoussize = contiguous
                                     ? 0
                                     : rectangle_pixels * input_pixel_bytes;
    contiguoussize             = (contiguoussize + 3)
                                 & (~3);  // Round up to 4-byte boundary
    OIIO_DASSERT((contiguoussize & 3) == 0);
    imagesize_t floatsize = rectangle_values * sizeof(float);
    bool do_dither        = (dither && format.size() > 1
                             && m_spec.format.basetype == TypeDesc::UINT8);
    scratch.resize(contiguoussize + floatsize + native_rectangle_bytes);

    // Force contiguity if not already present
    if (!contiguous) {
        data = contiguize(data, m_spec.nchannels, xstride, ystride, zstride,
                          (void*)&scratch[0], width, height, depth, format);
    }

    // If the only reason we got this far was because the data was not
    // contiguous, but it was in the correct native data format all along,
    // we can return the contiguized data without needing unnecessary
    // conversion into float and back.
    if (native_data) {
        return data;
    }

    // Rather than implement the entire cross-product of possible
    // conversions, use float as an intermediate format, which generally
    // will always preserve enough precision.
    const float* buf;
    if (format == TypeDesc::FLOAT) {
        if (!do_dither) {
            // Already in float format and no dither -- leave it as-is.
            buf = (float*)data;
        } else {
            // Need to make a copy, even though it's already float, so the
            // dither doesn't overwrite the caller's data.
            buf = (float*)&scratch[contiguoussize];
            memcpy((float*)buf, data, floatsize);
        }
    } else {
        // Convert from 'format' to float.
        buf = convert_to_float(data, (float*)&scratch[contiguoussize],
                               (int)rectangle_values, format);
    }

    if (do_dither) {
        // Note: We only dither if the intent is to convert from a floating
        // point data type to uint8 or less.
        stride_t pixelsize = m_spec.nchannels * sizeof(float);
        int bps            = m_spec["oiio:BitsPerSample"].get<int>(8);
        int ditheramp      = 1 << (8 - bps);
        OIIO::add_dither(m_spec.nchannels, width, height, depth, (float*)buf,
                         pixelsize, pixelsize * stride_t(width),
                         pixelsize * stride_t(width) * stride_t(height),
                         float(ditheramp) / 255.0f, m_spec.alpha_channel,
                         m_spec.z_channel, dither, 0, xorigin, yorigin,
                         zorigin);
    }

    // Convert from float to native format.
    return parallel_convert_from_float(buf,
                                       &scratch[contiguoussize + floatsize],
                                       rectangle_values, m_spec.format);
}



cspan<std::byte>
ImageOutput::to_native(int xbegin, int xend, int ybegin, int yend, int zbegin,
                       int zend, TypeDesc format,
                       const image_span<const std::byte>& data,
                       std::vector<unsigned char>& scratch, unsigned int dither,
                       int xorigin, int yorigin, int zorigin)
{
    // Eventually, we will make a fully safe, span-native implementation of
    // this function. For now, we will just call the old version for the
    // heavy lifting.
    auto ptr = ImageOutput::to_native_rectangle(xbegin, xend, ybegin, yend,
                                                zbegin, zend, format,
                                                data.data(), data.xstride(),
                                                data.ystride(), data.zstride(),
                                                scratch, dither, xorigin,
                                                yorigin, zorigin);
    return cspan<std::byte>(reinterpret_cast<const std::byte*>(ptr),
                            m_spec.pixel_bytes(true) * data.npixels());
}



bool
ImageOutput::write_image(TypeDesc format, const void* data, stride_t xstride,
                         stride_t ystride, stride_t zstride,
                         ProgressCallback progress_callback,
                         void* progress_callback_data)
{
    OIIO::pvt::LoggedTimer logtime("ImageOutput::write image");
    bool native          = (format == TypeDesc::UNKNOWN);
    stride_t pixel_bytes = native ? (stride_t)m_spec.pixel_bytes(native)
                                  : format.size() * m_spec.nchannels;
    if (xstride == AutoStride)
        xstride = pixel_bytes;
    m_spec.auto_stride(xstride, ystride, zstride, format, m_spec.nchannels,
                       m_spec.width, m_spec.height);

    if (supports("rectangles")) {
        // Use a rectangle if we can
        return write_rectangle(0, m_spec.width, 0, m_spec.height, 0,
                               m_spec.depth, format, data, xstride, ystride,
                               zstride);
    }

    bool ok = true;
    if (progress_callback && progress_callback(progress_callback_data, 0.0f))
        return ok;
    if (m_spec.tile_width && supports("tiles")) {  // Tiled image
        // Write chunks of a whole row of tiles at once. If tiles are
        // 64x64, a 2k image has 32 tiles across. That's fine for now (for
        // parallelization purposes), but as typical core counts increase,
        // we may someday want to revisit this to batch multiple rows.
        for (int z = 0; z < m_spec.depth; z += m_spec.tile_depth) {
            int zend = std::min(z + m_spec.z + m_spec.tile_depth,
                                m_spec.z + m_spec.depth);
            for (int y = 0; y < m_spec.height; y += m_spec.tile_height) {
                int yend      = std::min(y + m_spec.y + m_spec.tile_height,
                                         m_spec.y + m_spec.height);
                const char* d = (const char*)data + z * zstride + y * ystride;
                ok &= write_tiles(m_spec.x, m_spec.x + m_spec.width,
                                  y + m_spec.y, yend, z + m_spec.z, zend,
                                  format, d, xstride, ystride, zstride);
                if (progress_callback
                    && progress_callback(progress_callback_data,
                                         (float)(z * m_spec.height + y)
                                             / (m_spec.height * m_spec.depth)))
                    return ok;
            }
        }
    } else {  // Scanline image
        // Split into reasonable chunks -- try to use around 64 MB, but
        // round up to a multiple of the file's rows per chunk (or 64).
        int rps   = safe_rows_per_chunk(m_spec);
        int chunk = std::max(1, (1 << 26) / int(m_spec.scanline_bytes(true)));
        chunk     = round_to_multiple(chunk, rps);

        // Special handling for flipped vertical scanline order. Right now, OpenEXR
        // is the only format that allows it, so we special case it by name. For
        // just one format, trying to be more general just seems even more awkward.
        const bool isDecreasingY = !strcmp(format_name(), "openexr")
                                   && m_spec.get_string_attribute(
                                          "openexr:lineOrder")
                                          == "decreasingY";
        const int numChunks      = m_spec.height > 0
                                       ? 1 + ((m_spec.height - 1) / chunk)
                                       : 0;
        const int yLoopStart     = isDecreasingY ? (numChunks - 1) * chunk : 0;
        const int yDelta         = isDecreasingY ? -chunk : chunk;
        const int yLoopEnd       = yLoopStart + numChunks * yDelta;

        for (int z = 0; z < m_spec.depth; ++z)
            for (int y = yLoopStart; y != yLoopEnd && ok; y += yDelta) {
                int yend      = std::min(y + m_spec.y + chunk,
                                         m_spec.y + m_spec.height);
                const char* d = (const char*)data + z * zstride + y * ystride;
                ok &= write_scanlines(y + m_spec.y, yend, z + m_spec.z, format,
                                      d, xstride, ystride);
                if (progress_callback
                    && progress_callback(
                        progress_callback_data,
                        (float)(z * m_spec.height
                                + (isDecreasingY ? (m_spec.height - 1 - y) : y))
                            / (m_spec.height * m_spec.depth)))
                    return ok;
            }
    }
    if (progress_callback)
        progress_callback(progress_callback_data, 1.0f);

    return ok;
}



bool
ImageOutput::write_image(TypeDesc format,
                         const image_span<const std::byte>& data)
{
    if (!check_span_size(this, "write_image", m_spec, format,
                         m_spec.image_pixels(), data))
        return false;

    // Default implementation (for now): call the old pointer+stride
    return write_image(format, data.data(), data.xstride(), data.ystride(),
                       data.zstride());
}



bool
ImageOutput::copy_image(ImageInput* in)
{
    if (!in) {
        errorfmt("copy_image: no input supplied");
        return false;
    }

    // Make sure the images are compatible in size
    const ImageSpec& inspec(in->spec());
    if (inspec.width != spec().width || inspec.height != spec().height
        || inspec.depth != spec().depth
        || inspec.nchannels != spec().nchannels) {
        errorfmt("Could not copy {} x {} x {} channels to {} x {} x {} channels",
                 inspec.width, inspec.height, inspec.nchannels, spec().width,
                 spec().height, spec().nchannels);
        return false;
    }

    // in most cases plugins don't allow to copy 0x0 images
    // but there are some exceptions (like in FITS plugin)
    // when we want to do this. Because 0x0 means there is no image
    // data in the file, we simply return true so the application thought
    // that everything went right.
    if (!spec().image_bytes())
        return true;

    if (spec().deep) {
        // Special case for ''deep'' images
        DeepData deepdata;
        bool ok = in->read_native_deep_image(in->current_subimage(),
                                             in->current_miplevel(), deepdata);
        if (ok)
            ok = write_deep_image(deepdata);
        else
            errorfmt("{}", in->geterror());  // copy err from in to out
        return ok;
    }

    // Naive implementation -- read the whole image and write it back out.
    // FIXME -- a smarter implementation would read scanlines or tiles at
    // a time, to minimize mem footprint.
    bool native = supports("channelformats") && inspec.channelformats.size();
    // The native (per-channel, no-conversion) copy is only valid if this
    // output actually stores each channel in the same format the input
    // supplies. If the output remaps any channel (e.g. OpenEXR promoting
    // uint16 to half), a raw native copy would reinterpret the bytes rather
    // than convert them, so fall back to the converting path in that case.
    if (native) {
        const ImageSpec& outspec(spec());
        for (int c = 0; c < inspec.nchannels; ++c)
            if (inspec.channelformat(c) != outspec.channelformat(c)) {
                native = false;
                break;
            }
    }
    TypeDesc format = native ? TypeDesc::UNKNOWN : inspec.format;
    std::unique_ptr<char[]> pixels(new char[inspec.image_bytes(native)]);
    bool ok = in->read_image(in->current_subimage(), in->current_miplevel(), 0,
                             inspec.nchannels, format, &pixels[0]);
    if (ok)
        ok = write_image(format, &pixels[0]);
    else
        errorfmt("{}", in->geterror());  // copy err from in to out
    return ok;
}



bool
ImageOutput::copy_to_image_buffer(int xbegin, int xend, int ybegin, int yend,
                                  int zbegin, int zend, TypeDesc format,
                                  const void* data, stride_t xstride,
                                  stride_t ystride, stride_t zstride,
                                  void* image_buffer, TypeDesc buf_format)
{
    const ImageSpec& spec(this->spec());
    if (buf_format == TypeDesc::UNKNOWN)
        buf_format = spec.format;
    spec.auto_stride(xstride, ystride, zstride, format, spec.nchannels,
                     spec.width, spec.height);
    stride_t buf_xstride = spec.nchannels * buf_format.size();
    stride_t buf_ystride = buf_xstride * spec.width;
    stride_t buf_zstride = buf_ystride * spec.height;
    stride_t offset      = (xbegin - spec.x) * buf_xstride
                           + (ybegin - spec.y) * buf_ystride
                           + (zbegin - spec.z) * buf_zstride;
    int width = xend - xbegin, height = yend - ybegin, depth = zend - zbegin;
    imagesize_t npixels = imagesize_t(width) * imagesize_t(height)
                          * imagesize_t(depth);

    // Add dither if requested -- requires making a temporary staging area
    std::unique_ptr<float[]> ditherarea;
    unsigned int dither = spec.get_int_attribute("oiio:dither", 0);
    if (dither && format.is_floating_point()
        && buf_format.basetype == TypeDesc::UINT8) {
        stride_t pixelsize = spec.nchannels * sizeof(float);
        ditherarea.reset(new float[pixelsize * npixels]);
        OIIO::convert_image(spec.nchannels, width, height, depth, data, format,
                            xstride, ystride, zstride, ditherarea.get(),
                            TypeDesc::FLOAT, pixelsize, pixelsize * width,
                            pixelsize * stride_t(width) * stride_t(height));
        data            = ditherarea.get();
        format          = TypeDesc::FLOAT;
        xstride         = pixelsize;
        ystride         = xstride * width;
        zstride         = ystride * height;
        float ditheramp = spec.get_float_attribute("oiio:ditheramplitude",
                                                   1.0f / 255.0f);
        OIIO::add_dither(spec.nchannels, width, height, depth, (float*)data,
                         pixelsize, pixelsize * stride_t(width),
                         pixelsize * stride_t(width) * stride_t(height),
                         ditheramp, spec.alpha_channel, spec.z_channel, dither,
                         0, xbegin, ybegin, zbegin);
    }

    return OIIO::convert_image(spec.nchannels, width, height, depth, data,
                               format, xstride, ystride, zstride,
                               (char*)image_buffer + offset, buf_format,
                               buf_xstride, buf_ystride, buf_zstride);
}



bool
ImageOutput::copy_tile_to_image_buffer(int x, int y, int z, TypeDesc format,
                                       const void* data, stride_t xstride,
                                       stride_t ystride, stride_t zstride,
                                       void* image_buffer, TypeDesc buf_format)
{
    if (!m_spec.tile_width || !m_spec.tile_height) {
        errorfmt("Called write_tile for non-tiled image.");
        return false;
    }
    const ImageSpec& spec(this->spec());
    spec.auto_stride(xstride, ystride, zstride, format, spec.nchannels,
                     spec.tile_width, spec.tile_height);
    int xend = std::min(x + spec.tile_width, spec.x + spec.width);
    int yend = std::min(y + spec.tile_height, spec.y + spec.height);
    int zend = std::min(z + spec.tile_depth, spec.z + spec.depth);
    return copy_to_image_buffer(x, xend, y, yend, z, zend, format, data,
                                xstride, ystride, zstride, image_buffer,
                                buf_format);
}



bool
ImageOutput::has_error() const
{
    auto iter = output_error_messages().map.find(m_impl->m_id);
    if (iter == output_error_messages().map.end())
        return false;
    return iter.value().size() > 0;
}



std::string
ImageOutput::geterror(bool clear) const
{
    std::string e;
    auto iter = output_error_messages().map.find(m_impl->m_id);
    if (iter != output_error_messages().map.end()) {
        e = iter.value();
        if (clear)
            output_error_messages().map.erase(iter);
    }
    return e;
}



void
ImageOutput::threads(int n)
{
    m_impl->m_threads = n;
}



int
ImageOutput::threads() const
{
    return m_impl->m_threads;
}



Filesystem::IOProxy*
ImageOutput::ioproxy()
{
    return m_impl->m_io;
}



bool
ImageOutput::set_ioproxy(Filesystem::IOProxy* ioproxy)
{
    m_impl->m_io = ioproxy;
    return (ioproxy == nullptr || supports("ioproxy"));
}



bool
ImageOutput::ioproxy_opened() const
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    return m_io != nullptr && m_io->mode() == Filesystem::IOProxy::Write;
}



void
ImageOutput::ioproxy_clear()
{
    m_impl->m_io = nullptr;
    m_impl->m_io_local.reset();
}



void
ImageOutput::ioproxy_retrieve_from_config(const ImageSpec& config)
{
    if (auto p = config.find_attribute("oiio:ioproxy", TypeDesc::PTR))
        set_ioproxy(p->get<Filesystem::IOProxy*>());
}



bool
ImageOutput::ioproxy_use_or_open(string_view name)
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    if (!m_io) {
        // If no proxy was supplied, create an IOFile
        m_io = new Filesystem::IOFile(name, Filesystem::IOProxy::Mode::Write);
        m_impl->m_io_local.reset(m_io);
    }
    if (!m_io || m_io->mode() != Filesystem::IOProxy::Mode::Write) {
        errorfmt("Could not open file \"{}\"", name);
        ioproxy_clear();
        return false;
    }
    return true;
}



bool
ImageOutput::iowrite(const void* buf, size_t itemsize, size_t nitems)
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    size_t size = itemsize * nitems;
    size_t n    = m_io->write(buf, size);
    if (n != size)
        ImageOutput::errorfmt(
            "Write error at position {}, could only write {}/{} bytes {}",
            m_io->tell() - n, n, size, m_io->error());
    return n == size;
}



bool
ImageOutput::ioseek(int64_t pos, int origin)
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    if (!m_io->seek(pos, origin)) {
        errorfmt("Seek error, could not seek from {} to {} (total size {}) {}",
                 m_io->tell(),
                 origin == SEEK_SET ? pos
                                    : (origin == SEEK_CUR ? pos + m_io->tell()
                                                          : pos + m_io->size()),
                 m_io->size(), m_io->error());
        return false;
    }
    return true;
}



int64_t
ImageOutput::iotell() const
{
    return m_impl->m_io->tell();
}



bool
ImageOutput::check_open(OpenMode mode, const ImageSpec& userspec, ROI range,
                        uint64_t flags)
{
    // Make sure this format supports the open mode requested
    if (mode == AppendSubimage && !supports("multiimage")) {
        errorfmt("{} does not support subimages", format_name());
        return false;
    }
    if (mode == AppendMIPLevel && !supports("mipmap")) {
        errorfmt("{} does not support MIP-mapping", format_name());
        return false;
    }
    if (mode != Create && mode != AppendSubimage && mode != AppendMIPLevel) {
        errorfmt("Unknown open mode {}", int(mode));
        return false;
    }

    // Note: we only overwrite m_spec if the requested mode was valid.
    m_spec = userspec;

    // Check for sensible resolutions, etc.
    if (m_spec.width > range.width() || m_spec.height > range.height()) {
        errorfmt("{} image resolution may not exceed {}x{}, you asked for {}x{}",
                 format_name(), range.width(), range.height(), m_spec.width,
                 m_spec.height);
        return false;
    }
    if (m_spec.width <= 0 || m_spec.height <= 0) {
        if (m_spec.width == 0 && m_spec.height == 0 && supports("noimage")) {
            // ok
        } else {
            errorfmt(
                "{} image resolution must be at least 1x1, you asked for {}x{}",
                format_name(), m_spec.width, m_spec.height);
            return false;
        }
    }
    if (m_spec.depth > 1 && !supports("volumes")) {
        errorfmt("{} does not support volume images (depth > 1)",
                 format_name());
        return false;
    }
    if (m_spec.depth > range.depth()) {
        errorfmt(
            "{} volumetric slices may not exceed {}, you asked for {}x{}x{}",
            format_name(), range.depth(), m_spec.width, m_spec.height,
            m_spec.depth);
        return false;
    }
    if (m_spec.depth < 1)
        m_spec.depth = 1;

    if (m_spec.nchannels < 0 || m_spec.nchannels > range.nchannels()
        || (m_spec.nchannels == 1
            && (flags & uint64_t(OpenChecks::Disallow1Channel)))
        || (m_spec.nchannels == 2
            && (flags & uint64_t(OpenChecks::Disallow2Channel)))
        || (m_spec.nchannels == 0
            && !(m_spec.width == 0 && m_spec.height == 0
                 && supports("noimage")))) {
        errorfmt("{} does not support {}-channel images", format_name(),
                 m_spec.nchannels);
        return false;
    }
    OIIO::pvt::sanitize_channel_designations(m_spec);
    // Nix unsupported per-channel formats
    if (m_spec.channelformats.size()) {
        if (std::all_of(m_spec.channelformats.begin(),
                        m_spec.channelformats.end(), [&](const auto& val) {
                            return val == m_spec.format;
                        })) {
            m_spec.channelformats.clear();
        } else if (!supports("channelformats")) {
            errorfmt("{} does not support per-channel data formats",
                     format_name());
            return false;
        }
    }

    // If any full_size are < 0, just set full (displaywindow) to res (pixel
    // data window).
    if (m_spec.full_width <= 0) {
        m_spec.full_width = m_spec.width;
        m_spec.full_x     = m_spec.x;
    }
    if (m_spec.full_height <= 0) {
        m_spec.full_height = m_spec.height;
        m_spec.full_y      = m_spec.y;
    }
    if (m_spec.full_depth <= 0) {
        m_spec.full_depth = m_spec.depth;
        m_spec.full_z     = m_spec.z;
    }
    // Skip these checks -- displaywindow is just metadata.
    // if (!supports("displaywindow")
    //     && (m_spec.full_width != m_spec.width || m_spec.full_height != m_spec.height
    //         || m_spec.full_depth != m_spec.depth || m_spec.full_x != m_spec.x
    //         || m_spec.full_y != m_spec.y || m_spec.full_z != m_spec.z)) {
    //     errorfmt(
    //         "{} does not support a display/full window different from the pixel/data window",
    //         format_name());
    //     return false;
    // }

    if (m_spec.deep && !supports("deepdata")) {
        errorfmt("{} does not support 'deep' images", format_name());
        return false;
    }

    if (m_spec.tile_width || m_spec.tile_height) {
        if (!supports("tiles")) {
            errorfmt("{} does not support tiled images", format_name());
            return false;
        }
        if (m_spec.tile_width < 1 || m_spec.tile_height < 1
            || m_spec.tile_depth < 1) {
            errorfmt("{} does not support tiles of size {}x{}x{}",
                     format_name(), m_spec.tile_width, m_spec.tile_height,
                     m_spec.tile_depth);
            return false;
        }
    }

    if (m_spec.x || m_spec.y || m_spec.z) {
        if (!supports("origin")) {
            if (flags & uint64_t(OpenChecks::Strict)) {
                errorfmt("{} does not support non-zero image origin",
                         format_name());
                return false;
            } else {
                m_spec.x = 0;
                m_spec.y = 0;
                m_spec.z = 0;
            }
        }
        if ((m_spec.x < 0 || m_spec.y < 0 || m_spec.z < 0)
            && !supports("negativeorigin")) {
            if (flags & uint64_t(OpenChecks::Strict)) {
                errorfmt("{} does not support negative image origin",
                         format_name());
                return false;
            } else {
                m_spec.x = 0;
                m_spec.y = 0;
                m_spec.z = 0;
            }
        }
    }

    if (m_spec.extra_attribs.contains("ioproxy") && !supports("ioproxy")) {
        errorfmt("{} does not support the IOProxy", format_name());
        return false;
    }

    // Don't write thumbnail_* metadata to a format that can't embed a
    // thumbnail, where they'd describe one that isn't there.
    if (!supports("thumbnail")) {
        m_spec.erase_attribute("thumbnail_width");
        m_spec.erase_attribute("thumbnail_height");
        m_spec.erase_attribute("thumbnail_nchannels");
        m_spec.erase_attribute("thumbnail_image");
    }

    return true;  // all is ok
}



size_t
ImageOutput::heapsize() const
{
    size_t size = OIIO::pvt::heapsize(m_impl);
    size += OIIO::pvt::heapsize(m_spec);
    return size;
}



size_t
ImageOutput::footprint() const
{
    return sizeof(ImageOutput) + heapsize();
}



OIIO_NAMESPACE_ABI_END

// These specialize templates in v3_1::pvt
OIIO_NAMESPACE_3_1_BEGIN

template<>
inline size_t
pvt::heapsize<OIIO_ABI_NS::ImageOutput::Impl>(
    const OIIO_ABI_NS::ImageOutput::Impl& impl)
{
    return impl.m_io_local ? sizeof(Filesystem::IOProxy) : 0;
}



template<>
size_t
pvt::heapsize<OIIO_ABI_NS::ImageOutput>(const OIIO_ABI_NS::ImageOutput& output)
{
    return output.heapsize();
}



template<>
size_t
pvt::footprint<OIIO_ABI_NS::ImageOutput>(const OIIO_ABI_NS::ImageOutput& output)
{
    return output.footprint();
}

OIIO_NAMESPACE_3_1_END
