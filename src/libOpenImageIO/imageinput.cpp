// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <memory>
#include <vector>

#include <tsl/robin_map.h>

#include <OpenImageIO/dassert.h>
#include <OpenImageIO/deepdata.h>
#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/fmath.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/parallel.h>
#include <OpenImageIO/strutil.h>
#include <OpenImageIO/thread.h>
#include <OpenImageIO/typedesc.h>

#include "imageio_abi.h"
#include "imageio_pvt.h"


// This file implements v3_3::ImageInput. It is also compiled by
// imageinput_v3_1.cpp, to implement v3_1::ImageInput.
OIIO_NAMESPACE_ABI_BEGIN
using namespace pvt;
using namespace OIIO::pvt;


// Store an error message per thread, for a specific ImageInput (keyed by
// the ImageInput's unique id). Wrapped in a small struct carrying an "alive"
// flag set false by its own destructor, so that an ImageInput destroyed
// during thread/program teardown -- after this thread_local has already been
// destroyed (the static destruction order fiasco) -- can detect that and skip
// touching the dead map.
namespace {
struct InputErrorMessages {
    tsl::robin_map<uint64_t, std::string> map;
    bool alive = true;
    ~InputErrorMessages() { alive = false; }
};
}  // namespace
OIIO_TLS_OBJECT(input_error_messages, InputErrorMessages)

static std::atomic_int64_t input_next_id(0);


// How many scanlines does this file want to be read at a time? Formats that
// store scanlines in indivisible groups -- TIFF strips, OpenEXR compressed
// chunks -- say so in "oiio:RowsPerChunk". Reading in whole multiples of
// that keeps us from decompressing the same group more than once. Formats
// that don't say don't care, so pick 64 and move on.
static int
safe_rows_per_chunk(const ImageSpec& spec)
{
    int rpc = spec.get_int_attribute("oiio:RowsPerChunk", 0);
    return rpc > 0 ? std::min(rpc, std::max(1, spec.height)) : 64;
}


// How many scanlines to read per chunk when we can't hand the whole range
// to the reader at once: around 64 MB or oiio_read_chunk, whichever is
// bigger, rounded up to a multiple of rps, but never more than the image
// height. Done in 64 bits so huge scanlines or rps can't overflow.
static int
scanline_read_chunk(const ImageSpec& spec, int rps)
{
    imagesize_t sbytes = std::max<imagesize_t>(1, spec.scanline_bytes(true));
    int64_t chunk = std::max<int64_t>(1,
                                      int64_t((imagesize_t(1) << 26) / sbytes));
    chunk         = std::max<int64_t>(chunk, int(oiio_read_chunk));
    chunk         = round_to_multiple(chunk, std::max(1, rps));
    return int(std::min<int64_t>(chunk, std::max(1, spec.height)));
}


// The v3_1 layout is frozen: a plugin may bring along its own OIIO 3.1 or 3.2
// library, and so hand us an Impl allocated by that library.
class ImageInput::Impl {
public:
    Impl() : m_id(++input_next_id), m_threads(int(OIIO::pvt::oiio_threads)) {}

    // So we can lock this ImageInput for the thread-safe methods.
    std::recursive_mutex m_mutex;
    uint64_t m_id;
    std::atomic<int> m_threads { 0 };

    // The IOProxy object we will use for all I/O operations.
    Filesystem::IOProxy* m_io = nullptr;
    // The "local" proxy that we will create to use if the user didn't
    // supply a proxy for us to use.
    std::unique_ptr<Filesystem::IOProxy> m_io_local;

    // What lock() locks: m_mutex, unless ImageInput_abi_wrapper changed it.
    // This is not part of the frozen v3_1 layout, so don't use it (or call
    // lock()) on an object that a plugin created.
    std::recursive_mutex* m_lock_mutex = &m_mutex;
};



void
ImageInput::impl_deleter(Impl* impl)
{
    delete impl;
}



void*
ImageInput::operator new(size_t size)
{
    return ::operator new(size);
    // Note: if we ever need to guarantee alignment, we can change to:
    // return aligned_malloc (size, alignment);
}



void
ImageInput::operator delete(void* ptr)
{
    ImageInput* in = (ImageInput*)ptr;
    ::operator delete(in);
    // Note: if we ever need to guarantee alignment, we can change to:
    // aligned_free (ptr);
}



ImageInput::ImageInput() : m_impl(new Impl, impl_deleter)
{
}



ImageInput::~ImageInput()
{
    // Erase any leftover error for this ImageInput so the per-thread map does
    // not grow without bound when many inputs are opened (e.g. a process that
    // opens lots of files without checking errors, or a fuzzer). Guard against
    // the static destruction order fiasco: if the thread_local map has already
    // been destroyed, its 'alive' flag is false and we must not touch it.
    // TODO: this only clears the entry if we are destroyed on the same thread
    // that accumulated the error; cross-thread errors still leak.
    if (input_error_messages().alive)
        input_error_messages().map.erase(m_impl->m_id);
}



// Default implementation of valid_file: try to do a full open.  If it
// succeeds, it's the right kind of file.  We assume that most plugins
// will override this with something smarter and much less expensive,
// like reading just the first few bytes of the file to check for magic
// numbers.
bool
ImageInput::valid_file(const std::string& filename) const
{
    ImageInput* self = const_cast<ImageInput*>(this);

    if (self->supports("ioproxy")) {
        Filesystem::IOFile io(filename, Filesystem::IOProxy::Read);
        return valid_file(&io);
    } else {
        ImageSpec tmpspec;
        bool ok = self->open(filename, tmpspec);
        if (ok)
            self->close();
        (void)geterror();  // Clear any errors
        return ok;
    }
}



bool
ImageInput::valid_file(Filesystem::IOProxy* ioproxy) const
{
    ImageInput* self = const_cast<ImageInput*>(this);

    /* Open using the ioproxy if possible. */
    if (!self->set_ioproxy(ioproxy))
        return false;

    ImageSpec config, tmpspec;
    bool ok = self->open("", tmpspec, config);
    if (ok) {
        self->close();
    }
    self->ioproxy_clear();

    (void)geterror();  // Clear any errors
    return ok;
}



std::unique_ptr<ImageInput>
ImageInput::open(const std::string& filename, const ImageSpec* config,
                 Filesystem::IOProxy* ioproxy)
{
    if (!config) {
        // Without config, this is really just a call to create-with-open.
        return ImageInput::create(filename, true, nullptr, ioproxy);
    }

    // With config, create without open, then try to open with config.
    auto in = ImageInput::create(filename, false, config, ioproxy);
    if (!in)
        return in;  // create() failed, return the empty ptr
    ImageSpec newspec;
    if (!in->open(filename, newspec, *config)) {
        // The open failed.  Transfer the error from 'in' to the global OIIO
        // error, delete the ImageInput we allocated, and return NULL.
        std::string err = in->geterror();
        if (err.size())
            OIIO::errorfmt("{}", err);
        in.reset();
    }

    return in;
}



ImageSpec
ImageInput::spec(int subimage, int miplevel)
{
    // This default base class implementation just locks, calls
    // seek_subimage, then copies the spec. But ImageInput subclass
    // implementations are free to do something more efficient, e.g. if they
    // already internally cache all of the subimage specs and thus don't
    // need a seek.
    ImageSpec ret;
    lock_guard lock(*this);
    if (seek_subimage(subimage, miplevel))
        ret = m_spec;
    return ret;
    // N.B. single return of named value should guaranteed copy elision.
}



ImageSpec
ImageInput::spec_dimensions(int subimage, int miplevel)
{
    // This default base class implementation just locks, calls
    // seek_subimage, then copies the spec. But ImageInput subclass
    // implementations are free to do something more efficient, e.g. if they
    // already internally cache all of the subimage specs and thus don't
    // need a seek.
    ImageSpec ret;
    lock_guard lock(*this);
    if (seek_subimage(subimage, miplevel))
        ret.copy_dimensions(m_spec);
    return ret;
    // N.B. single return of named value should guaranteed copy elision.
}



// Utility: Make sure the provided data span is the right size for the
// image described by spec and datatype. If they don't match, issue an
// error and return false.
static bool
check_span_size(ImageInput* in, string_view caller, const ImageSpec& spec,
                TypeDesc datatype, imagesize_t npixels, int chbegin, int chend,
                const image_span<std::byte>& data)
{
    // One of two things must be correct: Either format is Unknown and the
    // total byte size needs to match the "native" size, or the format is
    // concrete and the number of value must match (it's ok if the size
    // doesn't match, since a data type conversion will occur).
    if (datatype.is_unknown()) {  // Unknown assumes native chan types
        size_t sz = npixels * spec.pixel_bytes(chbegin, chend, true);
        if (sz != data.size_bytes()) {
            in->errorfmt(
                "{}: image_span size is incorrect ({} bytes vs {} needed)",
                caller, data.size_bytes(), sz);
            return false;
        }
    } else {  // single concrete type
        size_t nvals = npixels * size_t(chend - chbegin);
        if (nvals != data.nvalues()) {
            in->errorfmt(
                "{}: image_span size is incorrect ({} values vs {} needed)",
                caller, data.nvalues(), nvals);
            return false;
        }
    }
    return true;
}



static bool
reject_deep(ImageInput& in, string_view caller, const ImageSpec& spec)
{
    if (!spec.deep)
        return false;
    in.errorfmt("{}: deep image, use read_native_deep_image()", caller);
    return true;
}



bool
ImageInput::read_scanline(int y, int z, TypeDesc format, void* data,
                          stride_t xstride)
{
    lock_guard lock(*this);
    if (reject_deep(*this, "read_scanline", m_spec))
        return false;
    if (y < m_spec.y || y >= m_spec.y + m_spec.height) {
        errorfmt("read_scanline: invalid scanline {}", y);
        return false;
    }

    // native_pixel_bytes is the size of a pixel in the FILE, including
    // the per-channel format.
    stride_t native_pixel_bytes = (stride_t)m_spec.pixel_bytes(true);
    // perchanfile is true if the file has different per-channel formats
    bool perchanfile = m_spec.channelformats.size();
    // native_data is true if the user asking for data in the native format
    bool native_data = (format == TypeDesc::UNKNOWN
                        || (format == m_spec.format && !perchanfile));
    // buffer_pixel_bytes is the size in the buffer
    stride_t buffer_pixel_bytes = native_data
                                      ? native_pixel_bytes
                                      : format.size() * m_spec.nchannels;
    if (native_data && xstride == AutoStride)
        xstride = native_pixel_bytes;
    else
        m_spec.auto_stride(xstride, format, m_spec.nchannels);
    // Do the strides indicate that the data area is contiguous?
    bool contiguous = (xstride == buffer_pixel_bytes);
    // Bytes a scanline takes in native formats
    size_t native_sl_bytes = m_spec.scanline_bytes(true);

    // If user's format and strides are set up to accept the native data
    // layout, read the scanline directly into the user's buffer.
    if (native_data && contiguous)
        return read_native_scanlines(current_subimage(), current_miplevel(), y,
                                     y + 1,
                                     as_writable_bytes(data, native_sl_bytes));

    // Complex case -- either changing data type or stride
    int scanline_values = m_spec.width * m_spec.nchannels;

    unsigned char* buf;
    OIIO_ALLOCATE_STACK_OR_HEAP(buf, unsigned char, native_sl_bytes);

    bool ok = read_native_scanlines(current_subimage(), current_miplevel(), y,
                                    y + 1,
                                    as_writable_bytes(buf, native_sl_bytes));
    if (!ok)
        return false;
    if (m_spec.channelformats.empty()) {
        // No per-channel formats -- do the conversion in one shot
        ok = contiguous ? convert_pixel_values(m_spec.format, buf, format, data,
                                               scanline_values)
                        : convert_image(m_spec.nchannels, m_spec.width, 1, 1,
                                        buf, m_spec.format, AutoStride,
                                        AutoStride, AutoStride, data, format,
                                        xstride, AutoStride, AutoStride);
    } else {
        // Per-channel formats -- have to convert/copy channels individually
        OIIO_DASSERT(m_spec.channelformats.size() == (size_t)m_spec.nchannels);
        size_t offset = 0;
        for (int c = 0; ok && c < m_spec.nchannels; ++c) {
            TypeDesc chanformat = m_spec.channelformats[c];
            ok = convert_image(1 /* channels */, m_spec.width, 1, 1,
                               buf + offset, chanformat, native_pixel_bytes,
                               AutoStride, AutoStride,
                               (char*)data + c * format.size(), format, xstride,
                               AutoStride, AutoStride);
            offset += chanformat.size();
        }
    }

    if (!ok)
        errorfmt("ImageInput::read_scanline : no support for format {}",
                 m_spec.format);
    return ok;
}



bool
ImageInput::read_scanlines(int subimage, int miplevel, int ybegin, int yend,
                           int chbegin, int chend, TypeDesc format,
                           const image_span<std::byte>& data)
{
    ImageSpec spec = spec_dimensions(subimage, miplevel);
    if (chend < 0 || chend > spec.nchannels)
        chend = spec.nchannels;
    if (chbegin < 0 || chbegin >= chend) {
        errorfmt("read_scanlines: invalid channel range [{},{})", chbegin,
                 chend);
        return false;
    }
    if (ybegin < spec.y || ybegin > yend) {
        errorfmt("read_scanlines: invalid scanline range [{},{})", ybegin,
                 yend);
        return false;
    }
    if (!check_span_size(this, "read_scanlines", spec, format,
                         spec.width * size_t(int64_t(yend) - ybegin), chbegin,
                         chend, data))
        return false;

    // Default implementation (for now): call the old pointer+stride
    return read_scanlines(subimage, miplevel, ybegin, yend, 0, chbegin, chend,
                          format, data.data(), data.xstride(), data.ystride());
}



bool
ImageInput::read_scanlines(int subimage, int miplevel, int ybegin, int yend,
                           int z, int chbegin, int chend, TypeDesc format,
                           void* data, stride_t xstride, stride_t ystride)
{
    OIIO::pvt::LoggedTimer logtime("II::read_scanlines");
    ImageSpec spec;
    int rps = 0;
    {
        // We need to lock briefly to retrieve rps from the spec
        lock_guard lock(*this);
        if (!seek_subimage(subimage, miplevel))
            return false;
        // Copying the dimensions of the designated subimage/miplevel to a
        // local `spec` means that we can release the lock!  (Calls to
        // read_native_* will internally lock again if necessary.)
        spec.copy_dimensions(m_spec);
        // For scanline files, we also need one piece of metadata
        if (!spec.tile_width)
            rps = safe_rows_per_chunk(m_spec);
        // FIXME: does the above search of metadata have a significant cost?
    }
    if (spec.image_bytes() < 1) {
        errorfmt("Invalid image size {} x {} ({} chans)", m_spec.width,
                 m_spec.height, m_spec.nchannels);
        return false;
    }
    if (reject_deep(*this, "read_scanlines", spec))
        return false;

    chend      = clamp(chend, chbegin + 1, spec.nchannels);
    int nchans = chend - chbegin;
    if (ybegin < spec.y || ybegin > yend
        || (ybegin < yend && ybegin >= spec.y + spec.height)) {
        errorfmt("read_scanlines: invalid scanline range [{},{})", ybegin,
                 yend);
        return false;
    }
    yend                      = std::min(yend, spec.y + spec.height);
    size_t native_pixel_bytes = spec.pixel_bytes(chbegin, chend, true);
    imagesize_t native_scanline_bytes
        = clamped_mult64((imagesize_t)spec.width,
                         (imagesize_t)native_pixel_bytes);
    bool native        = (format == TypeDesc::UNKNOWN);
    size_t pixel_bytes = native ? native_pixel_bytes : format.size() * nchans;
    if (native && xstride == AutoStride)
        xstride = pixel_bytes;
    stride_t zstride = AutoStride;
    spec.auto_stride(xstride, ystride, zstride, format, nchans, spec.width,
                     spec.height);
    stride_t buffer_pixel_bytes    = native ? native_pixel_bytes
                                            : format.size() * nchans;
    stride_t buffer_scanline_bytes = native ? native_scanline_bytes
                                            : buffer_pixel_bytes * spec.width;
    bool contiguous = (xstride == (stride_t)buffer_pixel_bytes
                       && ystride == (stride_t)buffer_scanline_bytes);

    auto dataspan = make_span(static_cast<std::byte*>(data),
                              buffer_scanline_bytes * size_t(yend - ybegin));

    // no_type_convert is true if asking for data in the native format
    bool no_type_convert = (format == spec.format
                            && spec.channelformats.empty());
    if ((native || no_type_convert) && contiguous) {
        if (chbegin == 0 && chend == spec.nchannels)
            return read_native_scanlines(subimage, miplevel, ybegin, yend,
                                         dataspan);
        else
            return read_native_scanlines(subimage, miplevel, ybegin, yend,
                                         chbegin, chend, dataspan);
    }

    // No such luck.  Read scanlines in chunks.

    int chunk = scanline_read_chunk(spec, rps);
    std::unique_ptr<std::byte[]> buf(
        new std::byte[chunk * native_scanline_bytes]);
    auto bufspan = make_span(buf.get(), chunk * native_scanline_bytes);

    bool ok                     = true;
    imagesize_t scanline_values = imagesize_t(spec.width) * nchans;
    for (int nscanlines = 0; ok && ybegin < yend; ybegin += nscanlines) {
        nscanlines = std::min(chunk, yend - ybegin);
        int y1     = ybegin + nscanlines;
        ok &= read_native_scanlines(subimage, miplevel, ybegin, y1, chbegin,
                                    chend, bufspan);
        if (!ok)
            break;

        imagesize_t chunkvalues = scanline_values * nscanlines;
        if (spec.channelformats.empty()) {
            // No per-channel formats -- do the conversion in one shot
            if (contiguous
                && chunkvalues
                       <= imagesize_t(std::numeric_limits<int>::max())) {
                ok = convert_pixel_values(spec.format, buf.get(), format, data,
                                          int(chunkvalues));
            } else {
                ok = parallel_convert_image(nchans, spec.width, nscanlines, 1,
                                            buf.get(), spec.format, AutoStride,
                                            AutoStride, AutoStride, data,
                                            format, xstride, ystride, zstride,
                                            threads());
            }
        } else {
            // Per-channel formats -- have to convert/copy channels individually
            size_t offset = 0;
            int n         = 1;
            for (int c = 0; ok && c < nchans; c += n) {
                TypeDesc chanformat = spec.channelformats[c + chbegin];
                // Try to do more than one channel at a time to improve
                // memory coherence, if there are groups of adjacent
                // channels needing the same data conversion.
                for (n = 1; c + n < nchans; ++n)
                    if (spec.channelformats[c + chbegin + n] != chanformat)
                        break;
                ok = parallel_convert_image(n /* channels */, spec.width,
                                            nscanlines, 1, &buf[offset],
                                            chanformat, native_pixel_bytes,
                                            AutoStride, AutoStride,
                                            (char*)data + c * format.size(),
                                            format, xstride, ystride, zstride,
                                            threads());
                offset += n * chanformat.size();
            }
        }
        if (!ok)
            errorfmt("ImageInput::read_scanlines : no support for format {}",
                     spec.format);
        data = (char*)data + ystride * nscanlines;
    }
    return ok;
}



bool
ImageInput::read_native_scanlines(int subimage, int miplevel, int ybegin,
                                  int yend, int z, void* data)
{
    // Base class implementation of read_native_scanlines just repeatedly
    // calls read_native_scanline, which is supplied by every plugin.
    // Only the hardcore ones will overload read_native_scanlines with
    // their own implementation.
    lock_guard lock(*this);
    if (!seek_subimage(subimage, miplevel))
        return false;
    if (ybegin == yend)
        return true;
    if (ybegin < m_spec.y || ybegin >= m_spec.y + m_spec.height
        || ybegin > yend) {
        errorfmt("Invalid scanline range requested: {}-{}", ybegin, yend);
        return false;
    }
    size_t ystride = m_spec.scanline_bytes(true);
    yend           = std::min(yend, m_spec.y + m_spec.height);
    for (int y = ybegin; y < yend; ++y) {
        bool ok = read_native_scanline(subimage, miplevel, y, z, data);
        if (!ok)
            return false;
        data = (char*)data + ystride;
    }
    return true;
}



bool
ImageInput::read_native_scanlines(int subimage, int miplevel, int ybegin,
                                  int yend, int z, int chbegin, int chend,
                                  void* data)
{
    ImageSpec spec = spec_dimensions(subimage, miplevel);  // thread-safe
    if (spec.undefined())
        return false;

    // All-channel case just reduces to the simpler read_native_scanlines.
    if (chbegin == 0 && chend >= spec.nchannels)
        return read_native_scanlines(subimage, miplevel, ybegin, yend, z, data);

    // Base class implementation of read_native_scanlines (with channel
    // subset) just calls read_native_scanlines (all channels), and
    // copies the appropriate subset.
    size_t prefix_bytes   = spec.pixel_bytes(0, chbegin, true);
    size_t subset_bytes   = spec.pixel_bytes(chbegin, chend, true);
    size_t subset_ystride = size_t(spec.width) * subset_bytes;

    // Read all channels of the scanlines into a temp buffer.
    size_t native_pixel_bytes = spec.pixel_bytes(true);
    size_t native_ystride     = size_t(spec.width) * native_pixel_bytes;
    std::unique_ptr<char[]> buf(new char[native_ystride * (yend - ybegin)]);
    yend    = std::min(yend, spec.y + spec.height);
    bool ok = read_native_scanlines(subimage, miplevel, ybegin, yend, z,
                                    buf.get());
    if (!ok)
        return false;

    // Now copy out the subset of channels we want. We can do this in
    // parallel.
    // clang-format off
    parallel_for (0, yend-ybegin,
                  [&,subset_bytes,prefix_bytes,native_pixel_bytes](int64_t y){
        char *b = buf.get() + native_ystride * y;
        char *d = (char *)data + subset_ystride * y;
        for (int x = 0;  x < spec.width;  ++x)
            memcpy (d + subset_bytes*x,
                    &b[prefix_bytes+native_pixel_bytes*x], subset_bytes);
    });
    // clang-format on
    return true;
}



bool
ImageInput::read_native_scanlines(int subimage, int miplevel, int ybegin,
                                  int yend, span<std::byte> data)
{
    if (OIIO::pvt::oiio_print_debug
#ifndef NDEBUG
        || true
#endif
    ) {
        // Only for debug builds or if OIIO "debug" is enabled at runtime,
        // validate that the span size.
        ImageSpec s = spec_dimensions(subimage, miplevel);
        if (!valid_raw_span_size(data, s, s.x, s.x + s.width, ybegin, yend))
            return false;
    }

    // Default implementation (for now): call the old pointer based flavor
    return read_native_scanlines(subimage, miplevel, ybegin, yend, 0,
                                 data.data());
}



bool
ImageInput::read_native_scanlines(int subimage, int miplevel, int ybegin,
                                  int yend, int chbegin, int chend,
                                  span<std::byte> data)
{
    if (OIIO::pvt::oiio_print_debug
#ifndef NDEBUG
        || true
#endif
    ) {
        // Only for debug builds or if OIIO "debug" is enabled at runtime,
        // validate that the span size.
        ImageSpec s = spec_dimensions(subimage, miplevel);
        if (!valid_raw_span_size(data, s, s.x, s.x + s.width, ybegin, yend, 0,
                                 1, chbegin, chend))
            return false;
    }

    // Default implementation (for now): call the old pointer based flavor
    return read_native_scanlines(subimage, miplevel, ybegin, yend, 0, chbegin,
                                 chend, data.data());
}



bool
ImageInput::read_tile(int x, int y, int z, TypeDesc format, void* data,
                      stride_t xstride, stride_t ystride, stride_t zstride)
{
    lock_guard lock(*this);
    if (reject_deep(*this, "read_tile", m_spec))
        return false;
    if (!m_spec.tile_width || ((x - m_spec.x) % m_spec.tile_width) != 0
        || ((y - m_spec.y) % m_spec.tile_height) != 0
        || ((z - m_spec.z) % m_spec.tile_depth) != 0)
        return false;  // coordinates are not a tile corner

    // native_pixel_bytes is the size of a pixel in the FILE, including
    // the per-channel format.
    stride_t native_pixel_bytes = (stride_t)m_spec.pixel_bytes(true);
    // perchanfile is true if the file has different per-channel formats
    bool perchanfile = m_spec.channelformats.size();
    // native_data is true if the user asking for data in the native format
    bool native_data = (format == TypeDesc::UNKNOWN
                        || (format == m_spec.format && !perchanfile));
    if (format == TypeDesc::UNKNOWN && xstride == AutoStride)
        xstride = native_pixel_bytes;
    m_spec.auto_stride(xstride, ystride, zstride, format, m_spec.nchannels,
                       m_spec.tile_width, m_spec.tile_height);
    stride_t buffer_pixel_bytes = native_data
                                      ? native_pixel_bytes
                                      : format.size() * m_spec.nchannels;
    // Do the strides indicate that the data area is contiguous?
    bool contiguous = xstride == buffer_pixel_bytes
                      && (ystride == xstride * m_spec.tile_width
                          && (zstride == ystride * m_spec.tile_height
                              || zstride == 0));

    // If user's format and strides are set up to accept the native data
    // layout, read the tile directly into the user's buffer.
    if (native_data && contiguous)
        return read_native_tile(current_subimage(), current_miplevel(), x, y, z,
                                data);  // Simple case

    // Complex case -- either changing data type or stride
    size_t tile_values = (size_t)m_spec.tile_pixels() * m_spec.nchannels;

    std::unique_ptr<char[]> buf(new char[m_spec.tile_bytes(true)]);
    bool ok = read_native_tile(current_subimage(), current_miplevel(), x, y, z,
                               &buf[0]);
    if (!ok)
        return false;
    if (m_spec.channelformats.empty()) {
        // No per-channel formats -- do the conversion in one shot
        ok = contiguous ? convert_pixel_values(m_spec.format, &buf[0], format,
                                               data, tile_values)
                        : convert_image(m_spec.nchannels, m_spec.tile_width,
                                        m_spec.tile_height, m_spec.tile_depth,
                                        &buf[0], m_spec.format, AutoStride,
                                        AutoStride, AutoStride, data, format,
                                        xstride, ystride, zstride);
    } else {
        // Per-channel formats -- have to convert/copy channels individually
        OIIO_DASSERT(m_spec.channelformats.size() == (size_t)m_spec.nchannels);
        size_t offset = 0;
        for (int c = 0; c < m_spec.nchannels; ++c) {
            TypeDesc chanformat = m_spec.channelformats[c];
            ok = convert_image(1 /* channels */, m_spec.tile_width,
                               m_spec.tile_height, m_spec.tile_depth,
                               &buf[offset], chanformat, native_pixel_bytes,
                               AutoStride, AutoStride,
                               (char*)data + c * format.size(), format, xstride,
                               AutoStride, AutoStride);
            offset += chanformat.size();
        }
    }

    if (!ok)
        errorfmt("ImageInput::read_tile : no support for format {}",
                 m_spec.format);
    return ok;
}



bool
ImageInput::read_tiles(int subimage, int miplevel, int xbegin, int xend,
                       int ybegin, int yend, int zbegin, int zend, int chbegin,
                       int chend, TypeDesc format,
                       const image_span<std::byte>& data)
{
    ImageSpec spec = spec_dimensions(subimage, miplevel);
    if (chend < 0 || chend > spec.nchannels)
        chend = spec.nchannels;
    if (chbegin < 0 || chbegin >= chend) {
        errorfmt("read_tiles: invalid channel range [{},{})", chbegin, chend);
        return false;
    }
    if (!spec.valid_tile_range(xbegin, xend, ybegin, yend, zbegin, zend)) {
        errorfmt("read_tiles: invalid tile range [{},{})x[{},{})x[{},{})",
                 xbegin, xend, ybegin, yend, zbegin, zend);
        return false;
    }
    if (!check_span_size(this, "read_tiles", spec, format,
                         size_t(int64_t(xend) - xbegin)
                             * size_t(int64_t(yend) - ybegin)
                             * size_t(int64_t(zend) - zbegin),
                         chbegin, chend, data))
        return false;

    // Default implementation (for now): call the old pointer+stride
    return read_tiles(subimage, miplevel, xbegin, xend, ybegin, yend, zbegin,
                      zend, chbegin, chend, format, data.data(), data.xstride(),
                      data.ystride(), data.zstride());
}



bool
ImageInput::read_tiles(int subimage, int miplevel, int xbegin, int xend,
                       int ybegin, int yend, int zbegin, int zend, int chbegin,
                       int chend, TypeDesc format, void* data, stride_t xstride,
                       stride_t ystride, stride_t zstride)
{
    ImageSpec spec = spec_dimensions(subimage, miplevel);  // thread-safe
    if (spec.undefined())
        return false;
    if (reject_deep(*this, "read_tiles", spec))
        return false;

    chend = clamp(chend, chbegin + 1, spec.nchannels);
    if (!spec.valid_tile_range(xbegin, xend, ybegin, yend, zbegin, zend))
        return false;

    int nchans = chend - chbegin;
    // native_pixel_bytes is the size of a pixel in the FILE, including
    // the per-channel format.
    stride_t native_pixel_bytes = (stride_t)spec.pixel_bytes(chbegin, chend,
                                                             true);
    // perchanfile is true if the file has different per-channel formats
    bool perchanfile = spec.channelformats.size();
    // native_data is true if the user asking for data in the native format
    bool native_data = (format == TypeDesc::UNKNOWN
                        || (format == spec.format && !perchanfile));
    if (format == TypeDesc::UNKNOWN && xstride == AutoStride)
        xstride = native_pixel_bytes;
    spec.auto_stride(xstride, ystride, zstride, format, nchans, xend - xbegin,
                     yend - ybegin);
    // Do the strides indicate that the data area is contiguous?
    bool contiguous = (native_data && xstride == native_pixel_bytes)
                      || (!native_data
                          && xstride == (stride_t)spec.pixel_bytes(false));
    contiguous &= (ystride == xstride * (xend - xbegin)
                   && (zstride == ystride * (yend - ybegin)
                       || (zend - zbegin) <= 1));

    int nxtiles = (xend - xbegin + spec.tile_width - 1) / spec.tile_width;
    int nytiles = (yend - ybegin + spec.tile_height - 1) / spec.tile_height;
    int nztiles = (zend - zbegin + spec.tile_depth - 1) / spec.tile_depth;

    // If user's format and strides are set up to accept the native data
    // layout, and we're asking for a whole number of tiles (no partial
    // tiles at the edges), then read the tile directly into the user's
    // buffer.
    if (native_data && contiguous
        && (xend - xbegin) == nxtiles * spec.tile_width
        && (yend - ybegin) == nytiles * spec.tile_height
        && (zend - zbegin) == nztiles * spec.tile_depth) {
        if (chbegin == 0 && chend == spec.nchannels)
            return read_native_tiles(subimage, miplevel, xbegin, xend, ybegin,
                                     yend, zbegin, zend,
                                     data);  // Simple case
        else
            return read_native_tiles(subimage, miplevel, xbegin, xend, ybegin,
                                     yend, zbegin, zend, chbegin, chend, data);
    }

    // No such luck.  Just punt and read tiles individually.
    bool ok                   = true;
    stride_t pixelsize        = native_data ? native_pixel_bytes
                                            : (format.size() * nchans);
    stride_t native_pixelsize = spec.pixel_bytes(true);
    stride_t full_pixelsize   = native_data ? native_pixelsize
                                            : (format.size() * spec.nchannels);
    stride_t full_tilewidthbytes   = full_pixelsize * spec.tile_width;
    stride_t full_tilewhbytes      = full_tilewidthbytes * spec.tile_height;
    stride_t full_tilebytes        = full_tilewhbytes * spec.tile_depth;
    stride_t full_native_tilebytes = spec.tile_bytes(true);
    size_t prefix_bytes = native_data ? spec.pixel_bytes(0, chbegin, true)
                                      : format.size() * chbegin;
    bool allchans       = (chbegin == 0 && chend == spec.nchannels);
    std::vector<char> buf;
    // Step by the clamped extent, not the full tile size, so that the
    // coordinates never overflow when the data window ends near INT_MAX.
    for (int z = zbegin, zd = 0; z < zend; z += zd) {
        zd          = std::min(zend - z, std::max(1, spec.tile_depth));
        bool full_z = (zd == spec.tile_depth);
        for (int y = ybegin, yh = 0; ok && y < yend; y += yh) {
            char* tilestart = ((char*)data + (z - zbegin) * zstride
                               + (y - ybegin) * ystride);
            yh              = std::min(yend - y, spec.tile_height);
            bool full_y     = (yh == spec.tile_height);
            int x           = xbegin;
            // If we're reading full y and z tiles and not doing any funny
            // business with channels, try to read as many complete x tiles
            // as we can in this row.
            int x_full_tiles = (xend - xbegin) / spec.tile_width;
            if (full_z && full_y && allchans && !perchanfile
                && x_full_tiles >= 1) {
                int x_full_tile_end = xbegin + x_full_tiles * spec.tile_width;
                if (buf.size() < size_t(full_native_tilebytes * x_full_tiles))
                    buf.resize(full_native_tilebytes * x_full_tiles);
                ok &= read_native_tiles(subimage, miplevel, xbegin,
                                        x_full_tile_end, y, y + yh, z, z + zd,
                                        chbegin, chend, &buf[0]);
                if (ok)
                    convert_image(nchans, x_full_tiles * spec.tile_width, yh,
                                  zd, &buf[0], spec.format, native_pixelsize,
                                  native_pixelsize * x_full_tiles
                                      * spec.tile_width,
                                  native_pixelsize * x_full_tiles
                                      * spec.tile_width * spec.tile_height,
                                  tilestart, format, xstride, ystride, zstride);
                tilestart += x_full_tiles * spec.tile_width * xstride;
                x += x_full_tiles * spec.tile_width;
            }

            // Now get the rest in the row, anything that is only a
            // partial tile, which needs extra care.
            // Since we are here relying on the non-thread-safe read_tile()
            // call, we re-establish the lock and make sure we're on the
            // right subimage/miplevel.
            for (int xw = 0; ok && x < xend; x += xw) {
                xw          = std::min(xend - x, spec.tile_width);
                bool full_x = (xw == spec.tile_width);
                // Full tiles are read directly into the user buffer,
                // but partial tiles (such as at the image edge) or
                // partial channel subsets are read into a buffer and
                // then copied.
                if (full_x && full_y && full_z && allchans && !perchanfile) {
                    // Full tile, either native data or not needing
                    // per-tile data format conversion.
                    lock_guard lock(*this);
                    if (!seek_subimage(subimage, miplevel))
                        return false;
                    ok &= read_tile(x, y, z, format, tilestart, xstride,
                                    ystride, zstride);
                    if (!ok)
                        return false;
                } else {
                    if (buf.size() < size_t(full_tilebytes))
                        buf.resize(full_tilebytes);
                    {
                        lock_guard lock(*this);
                        if (!seek_subimage(subimage, miplevel))
                            return false;
                        ok &= read_tile(x, y, z, format, &buf[0],
                                        full_pixelsize, full_tilewidthbytes,
                                        full_tilewhbytes);
                    }
                    if (ok)
                        copy_image(nchans, xw, yh, zd, &buf[prefix_bytes],
                                   pixelsize, full_pixelsize,
                                   full_tilewidthbytes, full_tilewhbytes,
                                   tilestart, xstride, ystride, zstride);
                    // N.B. It looks like read_tiles doesn't handle the
                    // per-channel data types case fully, but it does!
                    // The call to read_tile() above handles the case of
                    // per-channel data types, converting to to desired
                    // format, so all we have to do on our own is the
                    // copy_image.
                }
                tilestart += spec.tile_width * xstride;
            }
            if (!ok)
                break;
        }
    }

    return ok;
}



bool
ImageInput::read_native_tile(int /*subimage*/, int /*miplevel*/, int /*x*/,
                             int /*y*/, int /*z*/, void* /*data*/)
{
    // The base class read_native_tile fails. A format reader that supports
    // tiles MUST overload this virtual method that reads a single tile
    // (all channels).
    errorfmt("ImageInput::read_native_tile call unimplemented for {}",
             format_name());
    return false;
}


bool
ImageInput::read_native_tiles(int subimage, int miplevel, int xbegin, int xend,
                              int ybegin, int yend, int zbegin, int zend,
                              void* data)
{
    // A format reader that supports reading multiple tiles at once (in
    // a way that's more efficient than reading the tiles one at a time)
    // is advised (but not required) to overload this virtual method.
    // If an ImageInput subclass does not overload this, the default
    // implementation here is simply to loop over the tiles, calling the
    // single-tile read_native_tile() for each one.
    ImageSpec spec = spec_dimensions(subimage, miplevel);  // thread-safe
    if (spec.undefined())
        return false;
    if (!spec.valid_tile_range(xbegin, xend, ybegin, yend, zbegin, zend))
        return false;

    // Base class implementation of read_native_tiles just repeatedly
    // calls read_native_tile, which is supplied by every plugin that
    // supports tiles.  Only the hardcore ones will overload
    // read_native_tiles with their own implementation.
    stride_t pixel_bytes = (stride_t)spec.pixel_bytes(true);
    stride_t tileystride = pixel_bytes * spec.tile_width;
    stride_t tilezstride = tileystride * spec.tile_height;
    stride_t ystride     = (xend - xbegin) * pixel_bytes;
    stride_t zstride     = (yend - ybegin) * ystride;
    std::unique_ptr<char[]> pels(new char[spec.tile_bytes(true)]);
    // Step by the clamped extent so coordinates can't overflow near INT_MAX.
    for (int z = zbegin, zd = 0; z < zend; z += zd) {
        zd = std::min(zend - z, std::max(1, spec.tile_depth));
        for (int y = ybegin, yh = 0; y < yend; y += yh) {
            yh = std::min(yend - y, spec.tile_height);
            for (int x = xbegin, xw = 0; x < xend; x += xw) {
                xw      = std::min(xend - x, spec.tile_width);
                bool ok = read_native_tile(subimage, miplevel, x, y, z,
                                           &pels[0]);
                if (!ok)
                    return false;
                copy_image(spec.nchannels, xw, yh, zd, &pels[0],
                           size_t(pixel_bytes), pixel_bytes, tileystride,
                           tilezstride,
                           (char*)data + (z - zbegin) * zstride
                               + (y - ybegin) * ystride
                               + (x - xbegin) * pixel_bytes,
                           pixel_bytes, ystride, zstride);
            }
        }
    }
    return true;
}



bool
ImageInput::read_native_tiles(int subimage, int miplevel, int xbegin, int xend,
                              int ybegin, int yend, int zbegin, int zend,
                              int chbegin, int chend, void* data)
{
    // A format reader that supports reading multiple tiles at once, and can
    // handle a channel subset while doing so, is advised (but not required)
    // to overload this virtual method. If an ImageInput subclass does not
    // overload this, the default implementation here is simply to loop over
    // the tiles, calling the single-tile read_native_tile() for each one
    // (and copying carefully to handle the channel subset issues).
    ImageSpec spec = spec_dimensions(subimage, miplevel);  // thread-safe
    if (spec.undefined())
        return false;

    chend = clamp(chend, chbegin + 1, spec.nchannels);
    // All-channel case just reduces to the simpler version of
    // read_native_tiles.
    if (chbegin == 0 && chend >= spec.nchannels)
        return read_native_tiles(subimage, miplevel, xbegin, xend, ybegin, yend,
                                 zbegin, zend, data);
    // More complicated cases follow.

    if (!spec.valid_tile_range(xbegin, xend, ybegin, yend, zbegin, zend))
        return false;

    // Base class implementation of read_native_tiles just repeatedly
    // calls read_native_tile, which is supplied by every plugin that
    // supports tiles.  Only the hardcore ones will overload
    // read_native_tiles with their own implementation.

    int nchans                  = chend - chbegin;
    stride_t native_pixel_bytes = (stride_t)spec.pixel_bytes(true);
    stride_t native_tileystride = native_pixel_bytes * spec.tile_width;
    stride_t native_tilezstride = native_tileystride * spec.tile_height;

    size_t prefix_bytes     = spec.pixel_bytes(0, chbegin, true);
    size_t subset_bytes     = spec.pixel_bytes(chbegin, chend, true);
    stride_t subset_ystride = (xend - xbegin) * subset_bytes;
    stride_t subset_zstride = (yend - ybegin) * subset_ystride;

    std::unique_ptr<char[]> pels(new char[spec.tile_bytes(true)]);
    for (int z = zbegin, zd = 0; z < zend; z += zd) {
        zd = std::min(zend - z, std::max(1, spec.tile_depth));
        for (int y = ybegin, yh = 0; y < yend; y += yh) {
            yh = std::min(yend - y, spec.tile_height);
            for (int x = xbegin, xw = 0; x < xend; x += xw) {
                xw      = std::min(xend - x, spec.tile_width);
                bool ok = read_native_tile(subimage, miplevel, x, y, z,
                                           &pels[0]);
                if (!ok)
                    return false;
                copy_image(nchans, xw, yh, zd, &pels[prefix_bytes],
                           subset_bytes, native_pixel_bytes, native_tileystride,
                           native_tilezstride,
                           (char*)data + (z - zbegin) * subset_zstride
                               + (y - ybegin) * subset_ystride
                               + (x - xbegin) * subset_bytes,
                           subset_bytes, subset_ystride, subset_zstride);
            }
        }
    }
    return true;
}



bool
ImageInput::read_native_tiles(int subimage, int miplevel, int xbegin, int xend,
                              int ybegin, int yend, span<std::byte> data)
{
    if (OIIO::pvt::oiio_print_debug
#ifndef NDEBUG
        || true
#endif
    ) {
        // Only for debug builds or if OIIO "debug" is enabled at runtime,
        // validate that the span size.
        ImageSpec s = spec_dimensions(subimage, miplevel);
        if (!valid_raw_span_size(data, s, xbegin, xend, ybegin, yend))
            return false;
    }

    // Default implementation (for now): call the old pointer based flavor
    return read_native_tiles(subimage, miplevel, xbegin, xend, ybegin, yend, 0,
                             1, data.data());
}



bool
ImageInput::read_native_tiles(int subimage, int miplevel, int xbegin, int xend,
                              int ybegin, int yend, int chbegin, int chend,
                              span<std::byte> data)
{
    if (OIIO::pvt::oiio_print_debug
#ifndef NDEBUG
        || true
#endif
    ) {
        // Only for debug builds or if OIIO "debug" is enabled at runtime,
        // validate that the span size is correct.
        ImageSpec s = spec_dimensions(subimage, miplevel);
        if (!valid_raw_span_size(data, s, xbegin, xend, ybegin, yend, 0, 1,
                                 chbegin, chend))
            return false;
    }

    // Default implementation (for now): call the old pointer based flavor
    return read_native_tiles(subimage, miplevel, xbegin, xend, ybegin, yend, 0,
                             1, chbegin, chend, data.data());
}



bool
ImageInput::read_native_volumetric_tiles(int subimage, int miplevel, int xbegin,
                                         int xend, int ybegin, int yend,
                                         int zbegin, int zend,
                                         span<std::byte> data)
{
    if (OIIO::pvt::oiio_print_debug
#ifndef NDEBUG
        || true
#endif
    ) {
        // Only for debug builds or if OIIO "debug" is enabled at runtime,
        // validate that the span size.
        ImageSpec s = spec_dimensions(subimage, miplevel);
        if (!valid_raw_span_size(data, s, xbegin, xend, ybegin, yend, zbegin,
                                 zend))
            return false;
    }

    // Default implementation (for now): call the old pointer based flavor
    return read_native_tiles(subimage, miplevel, xbegin, xend, ybegin, yend,
                             zbegin, zend, data.data());
}



bool
ImageInput::read_native_volumetric_tiles(int subimage, int miplevel, int xbegin,
                                         int xend, int ybegin, int yend,
                                         int zbegin, int zend, int chbegin,
                                         int chend, span<std::byte> data)
{
    if (OIIO::pvt::oiio_print_debug
#ifndef NDEBUG
        || true
#endif
    ) {
        // Only for debug builds or if OIIO "debug" is enabled at runtime,
        // validate that the span size.
        ImageSpec s = spec_dimensions(subimage, miplevel);
        if (!valid_raw_span_size(data, s, xbegin, xend, ybegin, yend, zbegin,
                                 zend, chbegin, chend))
            return false;
    }

    // Default implementation (for now): call the old pointer based flavor
    return read_native_tiles(subimage, miplevel, xbegin, xend, ybegin, yend,
                             zbegin, zend, chbegin, chend, data.data());
}



bool
ImageInput::read_image(int subimage, int miplevel, int chbegin, int chend,
                       TypeDesc format, void* data, stride_t xstride,
                       stride_t ystride, stride_t zstride,
                       ProgressCallback progress_callback,
                       void* progress_callback_data)
{
    OIIO::pvt::LoggedTimer logtime("II::read_image");
    ImageSpec spec;
    int rps = 0;
    {
        // We need to lock briefly to retrieve rps from the spec
        lock_guard lock(*this);
        if (!seek_subimage(subimage, miplevel))
            return false;
        // Copying the dimensions of the designated subimage/miplevel to a
        // local `spec` means that we can release the lock!  (Calls to
        // read_native_* will internally lock again if necessary.)
        spec.copy_dimensions(m_spec);
        // For scanline files, we also need one piece of metadata
        if (!spec.tile_width)
            rps = safe_rows_per_chunk(m_spec);
    }
    if (spec.image_bytes() < 1) {
        errorfmt("Invalid image size {} x {} ({} chans)", m_spec.width,
                 m_spec.height, m_spec.nchannels);
        return false;
    }
    if (reject_deep(*this, "read_image", spec))
        return false;

    if (chend < 0)
        chend = spec.nchannels;
    chend                = clamp(chend, chbegin + 1, spec.nchannels);
    int nchans           = chend - chbegin;
    bool native          = (format == TypeDesc::UNKNOWN);
    stride_t pixel_bytes = native ? (stride_t)spec.pixel_bytes(chbegin, chend,
                                                               native)
                                  : (stride_t)(format.size() * nchans);
    if (native && xstride == AutoStride)
        xstride = pixel_bytes;
    spec.auto_stride(xstride, ystride, zstride, format, nchans, spec.width,
                     spec.height);
    bool ok = true;
    if (progress_callback)
        if (progress_callback(progress_callback_data, 0.0f))
            return ok;
    if (spec.tile_width) {  // Tiled image -- rely on read_tiles
        // Read in chunks of a whole row of tiles at once. If tiles are
        // 64x64, a 2k image has 32 tiles across. That's fine for now (for
        // parallelization purposes), but as typical core counts increase,
        // we may someday want to revisit this to batch multiple rows.
        // Loop over 64-bit offsets from the origin so that stepping can't
        // overflow when the data window ends near INT_MAX.
        const int th = std::max(1, spec.tile_height);
        const int td = std::max(1, spec.tile_depth);
        for (int64_t z = 0; z < spec.depth; z += td) {
            const int zbegin = spec.z + int(z);
            const int zend   = zbegin
                               + int(std::min<int64_t>(td, spec.depth - z));
            for (int64_t y = 0; y < spec.height && ok; y += th) {
                const int ybegin = spec.y + int(y);
                const int yend = ybegin
                                 + int(std::min<int64_t>(th, spec.height - y));
                ok &= read_tiles(subimage, miplevel, spec.x,
                                 spec.x + spec.width, ybegin, yend, zbegin,
                                 zend, chbegin, chend, format,
                                 (char*)data + z * zstride + y * ystride,
                                 xstride, ystride, zstride);
                if (progress_callback
                    && progress_callback(progress_callback_data,
                                         (float)y / spec.height))
                    return ok;
            }
        }
    } else {  // Scanline image -- rely on read_scanlines.
        int chunk = scanline_read_chunk(spec, rps);
        for (int z = 0; z < spec.depth; ++z) {
            for (int64_t y = 0; y < spec.height && ok; y += chunk) {
                const int ybegin = spec.y + int(y);
                const int yend
                    = ybegin + int(std::min<int64_t>(chunk, spec.height - y));
                ok &= read_scanlines(subimage, miplevel, ybegin, yend,
                                     z + spec.z, chbegin, chend, format,
                                     (char*)data + z * zstride + y * ystride,
                                     xstride, ystride);
                if (progress_callback)
                    if (progress_callback(progress_callback_data,
                                          (float)y / spec.height))
                        return ok;
            }
        }
    }
    if (progress_callback)
        progress_callback(progress_callback_data, 1.0f);
    return ok;
}



bool
ImageInput::read_image(int subimage, int miplevel, int chbegin, int chend,
                       TypeDesc format, const image_span<std::byte>& data)
{
    OIIO::pvt::LoggedTimer logtime("II::read_image");
    ImageSpec spec;
    int rps = 0;
    {
        // We need to lock briefly to retrieve rps from the spec
        lock_guard lock(*this);
        if (!seek_subimage(subimage, miplevel))
            return false;
        // Copying the dimensions of the designated subimage/miplevel to a
        // local `spec` means that we can release the lock!  (Calls to
        // read_native_* will internally lock again if necessary.)
        spec.copy_dimensions(m_spec);
        // For scanline files, we also need one piece of metadata
        if (!spec.tile_width)
            rps = safe_rows_per_chunk(m_spec);
    }
    if (spec.image_bytes() < 1) {
        errorfmt("Invalid image size {} x {} ({} chans)", m_spec.width,
                 m_spec.height, m_spec.nchannels);
        return false;
    }
    if (reject_deep(*this, "read_image", spec))
        return false;

    if (chend < 0 || chend > spec.nchannels)
        chend = spec.nchannels;
    if (chbegin < 0 || chbegin >= chend) {
        errorfmt("read_image: invalid channel range [{},{})", chbegin, chend);
        return false;
    }
    if (!check_span_size(this, "read_image", m_spec, format,
                         spec.image_pixels(), chbegin, chend, data))
        return false;

    bool ok = true;
    if (spec.tile_width) {  // Tiled image -- rely on read_tiles
        // Read in chunks of a whole row of tiles at once. If tiles are
        // 64x64, a 2k image has 32 tiles across. That's fine for now (for
        // parallelization purposes), but as typical core counts increase,
        // we may someday want to revisit this to batch multiple rows.
        // Loop over 64-bit offsets from the origin so that stepping can't
        // overflow when the data window ends near INT_MAX.
        const int th = std::max(1, spec.tile_height);
        const int td = std::max(1, spec.tile_depth);
        for (int64_t z = 0; z < spec.depth; z += td) {
            const int zbegin = spec.z + int(z);
            const int zend   = zbegin
                               + int(std::min<int64_t>(td, spec.depth - z));
            for (int64_t y = 0; y < spec.height && ok; y += th) {
                const int ybegin = spec.y + int(y);
                const int yend = ybegin
                                 + int(std::min<int64_t>(th, spec.height - y));
                ok &= read_tiles(subimage, miplevel, spec.x,
                                 spec.x + spec.width, ybegin, yend, zbegin,
                                 zend, chbegin, chend, format,
                                 data.subspan(0, spec.width, uint32_t(y),
                                              uint32_t(yend - spec.y),
                                              uint32_t(z),
                                              uint32_t(zend - spec.z)));
            }
        }
    } else {  // Scanline image -- rely on read_scanlines.
        int chunk = scanline_read_chunk(spec, rps);
        for (int z = 0; z < spec.depth; ++z) {
            for (int64_t y = 0; y < spec.height && ok; y += chunk) {
                const int ybegin = spec.y + int(y);
                const int yend
                    = ybegin + int(std::min<int64_t>(chunk, spec.height - y));
                ok &= read_scanlines(subimage, miplevel, ybegin, yend, chbegin,
                                     chend, format,
                                     data.subspan(0, spec.width, uint32_t(y),
                                                  uint32_t(yend - spec.y)));
            }
        }
    }
    return ok;
}



OIIO_NAMESPACE_ABI_END

// These are declared in v3_1::pvt
OIIO_NAMESPACE_3_1_BEGIN

// Read all pixels of one subimage/miplevel in small chunks, exercising the
// decode path without ever allocating a buffer proportional to the whole
// image. No pixels are returned; this is just meant to fully read the image
// from the file. Tiled images are read one row of tiles at a time; scanline
// images are read 16 rows at a time. This keeps the resident buffer tiny so a
// corrupt-but-large image does not trip the fuzzer's RSS limit with a false
// positive. A read error stops the scan immediately (matching how
// iconvert/oiiotool bail out on the first read failure).
bool
pvt::test_read_image(OIIO_ABI_NS::ImageInput& inp, int subimage, int miplevel,
                     TypeDesc format)
{
    const ImageSpec spec = inp.spec_dimensions(subimage, miplevel);
    if (spec.image_pixels() <= 0 || spec.nchannels <= 0)
        return false;
    const int nch = spec.nchannels;

    bool native = (format == TypeUnknown);
    OIIO_CONTRACT_ASSERT(!native);  // for now
    stride_t channel_bytes = native ? stride_t(spec.format.size())
                                    : stride_t(format.size());
    stride_t pixel_bytes   = native ? stride_t(spec.pixel_bytes(0, nch, true))
                                    : stride_t(format.size() * nch);

    if (spec.tile_width > 0) {
        // Tiled: read a full-width row of tiles (one tile high, one tile
        // deep) per iteration. Tile extents are clamped to the image so a
        // corrupt header claiming a giant tile cannot force a giant buffer;
        // read_tiles accepts the image edge in place of a tile boundary.
        const int th     = std::min(spec.tile_height > 0 ? spec.tile_height : 1,
                                    spec.height);
        const int td     = std::min(spec.tile_depth > 0 ? spec.tile_depth : 1,
                                    spec.depth);
        const int xbegin = spec.x;
        const int xend   = spec.x + spec.width;
        std::vector<std::byte> buf(size_t(spec.width) * th * td * pixel_bytes);
        for (int64_t zo = 0; zo < spec.depth; zo += td) {
            const int z    = int(spec.z + zo);
            const int zend = z + int(std::min<int64_t>(td, spec.depth - zo));
            for (int64_t yo = 0; yo < spec.height; yo += th) {
                const int y    = int(spec.y + yo);
                const int yend = y
                                 + int(std::min<int64_t>(th, spec.height - yo));
                image_span<std::byte> ispan(buf.data(), nch, xend - xbegin,
                                            yend - y, zend - z, AutoStride,
                                            AutoStride, AutoStride, AutoStride,
                                            channel_bytes);
                if (!inp.read_tiles(subimage, miplevel, xbegin, xend, y, yend,
                                    z, zend, 0, nch, format, ispan))
                    return false;
            }
        }
    } else {
        // Scanline: read 16 rows at a time. read_scanlines is 2D-oriented, so
        // depth is treated as 1 (volumetric data is tiled).
        const int chunk = 16;
        std::vector<std::byte> buf(size_t(spec.width) * chunk * pixel_bytes);
        for (int64_t yo = 0; yo < spec.height; yo += chunk) {
            const int y    = int(spec.y + yo);
            const int yend = y
                             + int(std::min<int64_t>(chunk, spec.height - yo));
            image_span<std::byte> ispan(buf.data(), nch, spec.width, yend - y,
                                        1, AutoStride, AutoStride, AutoStride,
                                        AutoStride, channel_bytes);
            if (!inp.read_scanlines(subimage, miplevel, y, yend, 0, nch, format,
                                    ispan))
                return false;
        }
    }
    return true;
}



bool
pvt::test_read_all_images(OIIO_ABI_NS::ImageInput& inp, TypeDesc format)
{
    bool supports_mipmap    = inp.supports("mipmap");
    bool supports_subimages = inp.supports("multiimage");
    bool ok                 = true;
    for (int s = 0; ok; ++s) {
        for (int m = 0; ok; ++m) {
            ok &= test_read_image(inp, s, m, format);
            if (ok) {
                if (!supports_mipmap || !inp.seek_subimage(s, m + 1))
                    break;
            }
        }
        if (ok) {
            if (!supports_subimages || !inp.seek_subimage(s + 1, 0))
                break;
        }
    }
    return ok && !inp.has_error();
}

OIIO_NAMESPACE_3_1_END

OIIO_NAMESPACE_ABI_BEGIN



bool
ImageInput::read_native_deep_scanlines(int /*subimage*/, int /*miplevel*/,
                                       int /*ybegin*/, int /*yend*/, int /*z*/,
                                       int /*chbegin*/, int /*chend*/,
                                       DeepData& /*deepdata*/)
{
    return false;  // default: doesn't support deep images
}



bool
ImageInput::read_native_deep_tiles(int /*subimage*/, int /*miplevel*/,
                                   int /*xbegin*/, int /*xend*/, int /*ybegin*/,
                                   int /*yend*/, int /*zbegin*/, int /*zend*/,
                                   int /*chbegin*/, int /*chend*/,
                                   DeepData& /*deepdata*/)
{
    return false;  // default: doesn't support deep images
}



bool
ImageInput::read_native_deep_image(int subimage, int miplevel,
                                   DeepData& deepdata)
{
    ImageSpec spec = spec_dimensions(subimage, miplevel);  // thread-safe
    if (spec.undefined())
        return false;

    if (spec.depth > 1) {
        errorfmt(
            "read_native_deep_image is not supported for volume (3D) images.");
        return false;
        // FIXME? - not implementing 3D deep images for now.  The only
        // format that supports deep images at this time is OpenEXR, and
        // it doesn't support volumes.
    }
    if (spec.tile_width) {
        // Tiled image
        return read_native_deep_tiles(subimage, miplevel, spec.x,
                                      spec.x + spec.width, spec.y,
                                      spec.y + spec.height, spec.z,
                                      spec.z + spec.depth, 0, spec.nchannels,
                                      deepdata);
    } else {
        // Scanline image
        return read_native_deep_scanlines(subimage, miplevel, spec.y,
                                          spec.y + spec.height, 0, 0,
                                          spec.nchannels, deepdata);
    }
}



int
ImageInput::send_to_input(const char* /*format*/, ...)
{
    // FIXME -- I can't remember how this is supposed to work
    return 0;
}



int
ImageInput::send_to_client(const char* /*format*/, ...)
{
    // FIXME -- I can't remember how this is supposed to work
    return 0;
}



void
ImageInput::append_error(string_view message) const
{
    if (message.size() && message.back() == '\n')
        message.remove_suffix(1);
    std::string& err_str = input_error_messages().map[m_impl->m_id];
    OIIO_DASSERT(
        err_str.size() < 1024 * 1024 * 16
        && "Accumulated error messages > 16MB. Try checking return codes!");
    if (err_str.size() < 1024 * 1024 * 16) {
        if (err_str.size() && err_str.back() != '\n')
            err_str += '\n';
        err_str.append(message.begin(), message.end());
    }
}



bool
ImageInput::has_error() const
{
    auto iter = input_error_messages().map.find(m_impl->m_id);
    if (iter == input_error_messages().map.end())
        return false;
    return iter.value().size() > 0;
}



std::string
ImageInput::geterror(bool clear) const
{
    std::string e;
    auto iter = input_error_messages().map.find(m_impl->m_id);
    if (iter != input_error_messages().map.end()) {
        e = iter.value();
        if (clear)
            input_error_messages().map.erase(iter);
    }
    return e;
}



void
ImageInput::threads(int n)
{
    m_impl->m_threads = n;
}



int
ImageInput::threads() const
{
    return m_impl->m_threads;
}



void
ImageInput::lock() const
{
    m_impl->m_lock_mutex->lock();
}



bool
ImageInput::try_lock() const
{
    return m_impl->m_lock_mutex->try_lock();
}



void
ImageInput::unlock() const
{
    m_impl->m_lock_mutex->unlock();
}


Filesystem::IOProxy*
ImageInput::ioproxy()
{
    return m_impl->m_io;
}



const Filesystem::IOProxy*
ImageInput::ioproxy() const
{
    return m_impl->m_io;
}



bool
ImageInput::set_ioproxy(Filesystem::IOProxy* ioproxy)
{
    m_impl->m_io = ioproxy;
    return (ioproxy == nullptr || supports("ioproxy"));
}



bool
ImageInput::ioproxy_opened() const
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    return m_io != nullptr && m_io->mode() == Filesystem::IOProxy::Read;
}



void
ImageInput::ioproxy_clear()
{
    m_impl->m_io = nullptr;
    m_impl->m_io_local.reset();
}



void
ImageInput::ioproxy_retrieve_from_config(const ImageSpec& config)
{
    if (auto p = config.find_attribute("oiio:ioproxy", TypeDesc::PTR))
        set_ioproxy(p->get<Filesystem::IOProxy*>());
}



bool
ImageInput::ioproxy_use_or_open(string_view name)
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    if (!m_io) {
        // If no proxy was supplied, create an IOFile
        m_io = new Filesystem::IOFile(name, Filesystem::IOProxy::Mode::Read);
        m_impl->m_io_local.reset(m_io);
    }
    if (!m_io || m_io->mode() != Filesystem::IOProxy::Mode::Read) {
        errorfmt("Could not open file \"{}\"", name);
        ioproxy_clear();
        return false;
    }
    return true;
}



bool
ImageInput::ioread(void* buf, size_t itemsize, size_t nitems)
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    size_t size = itemsize * nitems;
    size_t n    = m_io->read(buf, size);
    if (n != size) {
        if (size_t(m_io->tell()) >= m_io->size())
            ImageInput::errorfmt("Read error: hit end of file in {} reader",
                                 format_name());
        else
            ImageInput::errorfmt(
                "Read error at position {}, could only read {}/{} bytes {}",
                m_io->tell() - n, n, size, m_io->error());
    }
    return n == size;
}



bool
ImageInput::ioseek(int64_t pos, int origin)
{
    Filesystem::IOProxy*& m_io(m_impl->m_io);
    if (m_io && !m_io->seek(pos, origin)) {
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
ImageInput::iotell() const
{
    return m_impl->m_io->tell();
}



bool
ImageInput::check_open(const ImageSpec& spec, ROI range, uint64_t /*flags*/)
{
    // Check for sensible resolutions, etc.
    if (spec.width == 0 && spec.height == 0 && spec.nchannels == 0
        && supports("noimage")) {
        // ok!
    } else if (spec.width <= 0 || spec.height <= 0 || spec.depth <= 0
               || spec.nchannels <= 0) {
        errorfmt(
            "{} image resolution must be at least 1x1, but the file specified {}x{}x{}, {} chans. Possible corrupt input?",
            format_name(), spec.width, spec.height, spec.depth, spec.nchannels);
        return false;
    }
    if (spec.width > range.width() || spec.height > range.height()
        || spec.depth > range.depth()) {
        if (spec.depth > 1) {
            errorfmt(
                "{} image resolution may not exceed {}x{}x{}, but the file appears to be {}x{}x{}. Possible corrupt input?",
                format_name(), range.width(), range.height(), range.depth(),
                spec.width, spec.height, spec.depth);
        } else if (spec.width > range.width() || spec.height > range.height()) {
            errorfmt(
                "{} image resolution may not exceed {}x{}, but the file appears to be {}x{}. Possible corrupt input?",
                format_name(), range.width(), range.height(), spec.width,
                spec.height);
        }
        return false;
    }
    if (spec.nchannels > range.nchannels()) {
        errorfmt(
            "{} does not support {}-channel images. Possible corrupt input?",
            format_name(), spec.nchannels);
        return false;
    }
    if (OIIO::pvt::limit_channels
        && spec.nchannels > OIIO::pvt::limit_channels) {
        errorfmt(
            "{} channels exceeds \"limits:channels\" = {}. Possible corrupt input?\nIf you're sure this is a valid file, raise the OIIO global attribute \"limits:channels\".",
            spec.nchannels, OIIO::pvt::limit_channels);
        return false;
    }
    if (OIIO::pvt::limit_resolution
        && (spec.width > OIIO::pvt::limit_resolution
            || spec.height > OIIO::pvt::limit_resolution
            || spec.depth > OIIO::pvt::limit_resolution)) {
        if (spec.depth > 1) {
            errorfmt(
                "{} image dimension {}x{}x{} exceeds \"limits:resolution\" = {} for a single dimension. Possible corrupt input?\nIf you're sure this is a valid file, raise the OIIO global attribute \"limits:resolution\".",
                format_name(), spec.width, spec.height, spec.depth,
                OIIO::pvt::limit_resolution);
        } else {
            errorfmt(
                "{} image dimension {}x{} exceeds \"limits:resolution\" = {} for a single dimension. Possible corrupt input?\nIf you're sure this is a valid file, raise the OIIO global attribute \"limits:resolution\".",
                format_name(), spec.width, spec.height,
                OIIO::pvt::limit_resolution);
        }
        return false;
    }
    if (OIIO::pvt::limit_imagesize_MB
        && spec.image_bytes(true)
               > OIIO::pvt::limit_imagesize_MB * imagesize_t(1024 * 1024)) {
        errorfmt(
            "Uncompressed image size {:.1f} MB exceeds the {} MB limit.\n"
            "Image claimed to be {}x{}, {}-channel {}. Possible corrupt input?\n"
            "If this is a valid file, raise the OIIO attribute \"limits:imagesize_MB\".",
            float(spec.image_bytes(true)) / float(1024 * 1024),
            OIIO::pvt::limit_imagesize_MB, spec.width, spec.height,
            spec.nchannels, spec.format);
        return false;
    }

    // Reject an image origin so large that origin + size overflows the int
    // coordinate system the scanline/tile read APIs use.
    constexpr int64_t intmax = std::numeric_limits<int>::max();
    if (int64_t(spec.x) + spec.width > intmax
        || int64_t(spec.y) + spec.height > intmax
        || int64_t(spec.z) + spec.depth > intmax) {
        errorfmt(
            "{} pixel data window origin+size is out of range: origin ({}, {}, {}), size {}x{}x{}. Possible corrupt input?",
            format_name(), spec.x, spec.y, spec.z, spec.width, spec.height,
            spec.depth);
        return false;
    }

    // Check for sensible tile sizes. A tile_width of 0 means "not tiled",
    // which is always fine; otherwise reject negative or zero tile sizes and
    // tile dimensions that exceed the same per-format ceiling already applied
    // to the image resolution above.
    if (spec.tile_width < 0 || spec.tile_height < 0 || spec.tile_depth < 0) {
        errorfmt(
            "{} tile size may not be negative, but was {}x{}x{}. Possible corrupt input?",
            format_name(), spec.tile_width, spec.tile_height, spec.tile_depth);
        return false;
    }
    // A tiled image needs every tile dimension to be at least 1.
    if (spec.tile_width > 0 && (spec.tile_height < 1 || spec.tile_depth < 1)) {
        errorfmt(
            "{} tile size must be at least 1 in each dimension, but was {}x{}x{}. Possible corrupt input?",
            format_name(), spec.tile_width, spec.tile_height, spec.tile_depth);
        return false;
    }
    if (spec.tile_width > range.width() || spec.tile_height > range.height()
        || spec.tile_depth > range.depth()) {
        errorfmt(
            "{} tile size may not exceed {}x{}x{}, but was {}x{}x{}. Possible corrupt input?",
            format_name(), range.width(), range.height(), range.depth(),
            spec.tile_width, spec.tile_height, spec.tile_depth);
        return false;
    }

    // Also apply the resolution limit to tiles, so a bogus tile size can't
    // trigger a huge allocation for a modest image.
    if (spec.tile_width && OIIO::pvt::limit_resolution
        && (spec.tile_width > OIIO::pvt::limit_resolution
            || spec.tile_height > OIIO::pvt::limit_resolution
            || spec.tile_depth > OIIO::pvt::limit_resolution)) {
        errorfmt(
            "{} tile size {}x{}x{} exceeds \"limits:resolution\" = {} for a single dimension. Possible corrupt input?\nIf you're sure this is a valid file, raise the OIIO global attribute \"limits:resolution\".",
            format_name(), spec.tile_width, spec.tile_height, spec.tile_depth,
            OIIO::pvt::limit_resolution);
        return false;
    }

    // Check for invalid full_* values for sensibility
    if (spec.full_width == 0 && spec.full_height == 0 && spec.full_depth == 0
        && supports("noimage")) {
        // ok!
    } else if (spec.full_width <= 0 || spec.full_height <= 0
               || spec.full_depth <= 0) {
        errorfmt(
            "{} image full/display resolution must be at least 1x1, but the file specified {}x{}x{}. Possible corrupt input?",
            format_name(), spec.full_width, spec.full_height, spec.full_depth);
        return false;
    }
    if (spec.full_width > range.width() || spec.full_height > range.height()
        || spec.full_depth > range.depth()) {
        if (spec.full_depth > 1)
            errorfmt(
                "{} image full/display resolution may not exceed {}x{}x{}, but the file appears to be {}x{}x{}. Possible corrupt input?",
                format_name(), range.width(), range.height(), range.depth(),
                spec.full_width, spec.full_height, spec.full_depth);
        else
            errorfmt(
                "{} image full/display resolution may not exceed {}x{}, but the file appears to be {}x{}. Possible corrupt input?",
                format_name(), range.width(), range.height(), spec.full_width,
                spec.full_height);
        return false;
    }
    if (OIIO::pvt::limit_resolution
        && (spec.full_width > OIIO::pvt::limit_resolution
            || spec.full_height > OIIO::pvt::limit_resolution
            || spec.full_depth > OIIO::pvt::limit_resolution)) {
        errorfmt(
            "{} image full/display resolution {}x{}x{} exceeds \"limits:resolution\" = {} for a single dimension. Possible corrupt input?\nIf you're sure this is a valid file, raise the OIIO global attribute \"limits:resolution\".",
            format_name(), spec.full_width, spec.full_height, spec.full_depth,
            OIIO::pvt::limit_resolution);
        return false;
    }

    // Memory-size checks go last. The default "limits:imagesize_MB" depends
    // on the machine's physical memory, so doing the deterministic checks
    // first ensures a corrupt file fails the same way on every machine.
    if (OIIO::pvt::limit_imagesize_MB
        && spec.image_bytes(true)
               > OIIO::pvt::limit_imagesize_MB * imagesize_t(1024 * 1024)) {
        errorfmt(
            "Uncompressed image size {:.1f} MB exceeds the {} MB limit.\n"
            "Image claimed to be {}x{}, {}-channel {}. Possible corrupt input?\n"
            "If this is a valid file, raise the OIIO attribute \"limits:imagesize_MB\".",
            float(spec.image_bytes(true)) / float(1024 * 1024),
            OIIO::pvt::limit_imagesize_MB, spec.width, spec.height,
            spec.nchannels, spec.format);
        return false;
    }
    if (spec.tile_width && OIIO::pvt::limit_imagesize_MB
        && spec.tile_bytes(true)
               > OIIO::pvt::limit_imagesize_MB * imagesize_t(1024 * 1024)) {
        errorfmt(
            "{} tile size {}x{}x{}x{} exceeds the {} MB limit. Possible corrupt input?\n"
            "If this is a valid file, raise the OIIO attribute \"limits:imagesize_MB\".",
            format_name(), spec.tile_width, spec.tile_height, spec.tile_depth,
            spec.format, OIIO::pvt::limit_imagesize_MB);
        return false;
    }
    return true;  // all is ok
}



bool
ImageInput::check_compression_ratio(imagesize_t declared_bytes,
                                    imagesize_t filesize, imagesize_t max_ratio,
                                    imagesize_t min_declared_bytes)
{
    if (filesize == 0 || declared_bytes < min_declared_bytes)
        return true;
    if (declared_bytes > filesize * max_ratio) {
        errorfmt(
            "{} header claims a {} MB image from a {} byte file; probably a corrupt or malicious header",
            format_name(), declared_bytes >> 20, filesize);
        return false;
    }
    return true;
}



bool
ImageInput::check_compression_ratio(const ImageSpec& spec, imagesize_t filesize,
                                    imagesize_t max_ratio,
                                    imagesize_t min_declared_bytes)
{
    return check_compression_ratio(spec.image_bytes(true), filesize, max_ratio,
                                   min_declared_bytes);
}



bool
ImageInput::valid_raw_span_size(cspan<std::byte> buf, const ImageSpec& spec,
                                int xbegin, int xend, int ybegin, int yend,
                                int zbegin, int zend, int chbegin, int chend)
{
    if (chend < 0 || chend > spec.nchannels)
        chend = spec.nchannels;
    size_t sz = spec.pixel_bytes(chbegin, chend, true /*native*/)
                * size_t(xend - xbegin) * size_t(yend - ybegin)
                * size_t(zend - zbegin);
    if (sz > buf.size()) {
        errorfmt(
            "Buffer span size is inadequate to read the requested {} pixels ({} bytes vs {} needed)",
            format_name(), buf.size(), sz);
        return false;
    }
    return true;
}



size_t
ImageInput::heapsize() const
{
    size_t size = OIIO::pvt::heapsize(m_impl);
    size += OIIO::pvt::heapsize(m_spec);
    return size;
}



size_t
ImageInput::footprint() const
{
    return sizeof(ImageInput) + heapsize();
}



OIIO_NAMESPACE_ABI_END

// These specialize templates in v3_1::pvt
OIIO_NAMESPACE_3_1_BEGIN

template<>
inline size_t
pvt::heapsize<OIIO_ABI_NS::ImageInput::Impl>(
    const OIIO_ABI_NS::ImageInput::Impl& impl)
{
    return impl.m_io_local ? sizeof(Filesystem::IOProxy) : 0;
}



template<>
size_t
pvt::heapsize<OIIO_ABI_NS::ImageInput>(const OIIO_ABI_NS::ImageInput& input)
{
    return input.heapsize();
}



template<>
size_t
pvt::footprint<OIIO_ABI_NS::ImageInput>(const OIIO_ABI_NS::ImageInput& input)
{
    return input.footprint();
}



std::recursive_mutex*
pvt::ImageInputAccess::mutex(const OIIO_ABI_NS::ImageInput& in)
{
    return &in.m_impl->m_mutex;
}



void
pvt::ImageInputAccess::set_lock_mutex(OIIO_ABI_NS::ImageInput& in,
                                      std::recursive_mutex* mutex)
{
    in.m_impl->m_lock_mutex = mutex;
}

OIIO_NAMESPACE_3_1_END
