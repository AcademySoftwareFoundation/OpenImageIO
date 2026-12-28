// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO


/// \file
/// Declarations for things that are used privately by OpenImageIO.


#ifndef OPENIMAGEIO_IMAGEIO_PVT_H
#define OPENIMAGEIO_IMAGEIO_PVT_H

#include <OpenImageIO/imageio.h>
#include <OpenImageIO/thread.h>
#include <OpenImageIO/timer.h>



OIIO_NAMESPACE_BEGIN
// Note: Everything in pvt namespace is expected to be local to the library
// and does not appear in exported headers that client software will see.
// Therefore, it should all stay in the current namespace except where
// specifically noted.

namespace pvt {

// Mutex allowing thread safety of the ImageIO internals below
extern std::recursive_mutex imageio_mutex;

extern atomic_int oiio_threads;
extern atomic_int oiio_read_chunk;
extern atomic_int oiio_try_all_readers;
extern ustring font_searchpath;
extern ustring plugin_searchpath;
extern std::string format_list;
extern std::string input_format_list;
extern std::string output_format_list;
extern std::string extension_list;
extern std::string library_list;
extern OIIO_UTIL_API int oiio_print_debug;
extern OIIO_UTIL_API int oiio_print_uncaught_errors;
extern OIIO_API int oiio_log_times;
extern OIIO_API int openexr_core;
extern int jpeg_com_attributes;
extern int png_linear_premult;
extern int enable_hwy;
extern int limit_channels;
extern int limit_imagesize_MB;
extern int limit_resolution;
extern int imagebuf_print_uncaught_errors;
extern int imagebuf_use_imagecache;
extern int imageinput_strict;
extern atomic_ll IB_local_mem_current;
extern atomic_ll IB_local_mem_peak;
extern std::atomic<float> IB_total_open_time;
extern std::atomic<float> IB_total_image_read_time;

// These live in libOpenImageIO_Util
extern OIIO_UTIL_API int oiio_use_tbb;
extern OIIO_UTIL_API int oiio_ustring_cleanup;

OIIO_API const std::vector<std::string>& font_dirs();
OIIO_API const std::vector<std::string>& font_file_list();
OIIO_API const std::vector<std::string>& font_list();
OIIO_API const std::vector<std::string>& font_family_list();
OIIO_API const std::vector<std::string> font_style_list(string_view family);
OIIO_API const std::string font_filename(string_view family,
                                         string_view style = "");


// Make sure all plugins are inventoried. For internal use only.
void catalog_all_plugins(std::string searchpath);

// Inexpensive check if a file extension or format name corresponds to a
// procedural input plugin.
bool is_procedural_plugin(string_view name);

/// Given the format, set the default quantization range.
void get_default_quantize(TypeDesc format, long long& quant_min,
                          long long& quant_max) noexcept;

/// Turn potentially non-contiguous-stride data (e.g. "RGBxRGBx") into
/// contiguous-stride ("RGBRGB"), for any format or stride values (measured in
/// bytes).  Caller must pass in a dst pointing to enough memory to hold the
/// contiguous rectangle.  Return span where the contiguous data ended up,
/// which is either dst or src (if the strides indicated that data were
/// already contiguous).
OIIO_API span<const std::byte>
contiguize(const image_span<const std::byte>& src, span<std::byte> dst);

/// Turn potentially non-contiguous-stride data (e.g. "RGBxRGBx") into
/// contiguous-stride ("RGBRGB"), for any format or stride values
/// (measured in bytes).  Caller must pass in a dst pointing to enough
/// memory to hold the contiguous rectangle.  Return a ptr to where the
/// contiguous data ended up, which is either dst or src (if the strides
/// indicated that data were already contiguous).
OIIO_API const void* contiguize(const void* src, int nchannels,
                                stride_t xstride, stride_t ystride,
                                stride_t zstride, void* dst, int width,
                                int height, int depth, TypeDesc format);

/// Turn contiguous data from any format into float data.  Return a
/// pointer to the converted data (which may still point to src if no
/// conversion was necessary).
const float* convert_to_float(const void* src, float* dst, int nvals,
                              TypeDesc format);

/// Turn contiguous float data into any format.  Return a pointer to the
/// converted data (which may still point to src if no conversion was
/// necessary).
const void* convert_from_float(const float* src, void* dst, size_t nvals,
                               TypeDesc format);

/// A version of convert_from_float that will break up big jobs with
/// multiple threads.
const void* parallel_convert_from_float(const float* src, void* dst,
                                        size_t nvals, TypeDesc format);

/// Internal utility: Error checking on the spec -- if it contains texture-
/// specific metadata but there are clues it's not actually a texture file
/// written by maketx or `oiiotool -otex`, then assume these metadata are
/// wrong and delete them. Return true if we think it's one of these
/// incorrect files and it was fixed.
OIIO_API bool check_texture_metadata_sanity(ImageSpec& spec);

/// If the spec's metadata specifies a color space with Rec709 primaries and
/// gamma transfer function, return the gamma value. If not, return zero.
OIIO_API float get_colorspace_rec709_gamma(const ImageSpec& spec);

/// Record on a spec just read from a file which file was opened
/// ("oiio:SourcePath") and which file format reader read it
/// ("oiio:SourceFileFormat"), so that the answer travels with the spec after
/// the reader is gone. See stdmetadata.md. Like other "oiio:" attributes,
/// they are hints, so writers do not store them in files.
inline void
set_source_provenance(ImageSpec& spec, string_view format_name,
                      string_view filename)
{
    spec.attribute("oiio:SourceFileFormat", format_name);
    spec.attribute("oiio:SourcePath", filename);
}

/// Set the spec's alpha_channel and z_channel to -1 if they don't refer to
/// an actual channel, since code uses them as pixel indices.
inline void
sanitize_channel_designations(ImageSpec& spec)
{
    if (spec.alpha_channel < 0 || spec.alpha_channel >= spec.nchannels)
        spec.alpha_channel = -1;
    if (spec.z_channel < 0 || spec.z_channel >= spec.nchannels)
        spec.z_channel = -1;
}

/// Get the timing report from log_time entries.
OIIO_API std::string timing_report();

/// An object that, if oiio_log_times is nonzero, logs time until its
/// destruction. If oiio_log_times is 0, it does nothing.
class LoggedTimer {
public:
    LoggedTimer(string_view name) : m_timer(oiio_log_times)
    {
        if (oiio_log_times)
            m_name = name;
    }
    ~LoggedTimer()
    {
        if (oiio_log_times)
            log_time(m_name, m_timer, m_count);
    }
    // Stop the timer. An optional count_offset will be added to the
    // "invocations count" of the underlying timer, if a single invocation
    // does not correctly describe the thing being timed.
    void stop(int count_offset = 0)
    {
        m_timer.stop();
        m_count += count_offset;
    }
    void start() { m_timer.start(); }
    void rename(string_view name) { m_name = name; }

private:
    Timer m_timer;
    std::string m_name;
    int m_count = 1;
};


// Access to an internal periodic blue noise table.
inline constexpr int bntable_res = 256;
extern float bluenoise_table[bntable_res][bntable_res][4];

// 1-channel value lookup of periodic blue noise of a 2D coordinate.
inline float
bluenoise_1chan(int x, int y)
{
    x &= bntable_res - 1;
    y &= bntable_res - 1;
    return bluenoise_table[y][x][0];
}

// 4-channel pointer lookup of periodic blue noise of a 2D coordinate.
inline const float*
bluenoise_4chan_ptr(int x, int y)
{
    x &= bntable_res - 1;
    y &= bntable_res - 1;
    return bluenoise_table[y][x];
}

// 4-channel pointer lookup of periodic blue noise of 3D coordinate + seed +
// channel channel number. The pointer is to the 4 floats of the mod 4 group
// of channels, i.e. if ch=5, the pointer will be to the 4 floats representing
// channels 4..7.
inline const float*
bluenoise_4chan_ptr(int x, int y, int z, int ch = 0, int seed = 0)
{
    if (z | (ch & ~3) | seed) {
        x += bjhash::bjfinal(z, ch, seed);
        y += bjhash::bjfinal(z, ch, seed + 83533);
    }
    x &= bntable_res - 1;
    y &= bntable_res - 1;
    return bluenoise_table[y][x];
}



struct print_info_options {
    bool verbose            = false;
    bool filenameprefix     = false;
    bool sum                = false;
    bool subimages          = false;
    bool compute_sha1       = false;
    bool compute_stats      = false;
    bool dumpdata           = false;
    bool dumpdata_showempty = true;
    bool dumpdata_C         = false;
    bool native             = false;
    std::string dumpdata_C_name;
    std::string metamatch;
    std::string nometamatch;
    std::string infoformat;
    size_t namefieldlength = 20;
    ROI roi;
};

/// Holds a pointer to a function that creates an ImageInput (or ImageOutput)
/// of either ABI version. At most one of them is non-null.
template<class Creator31, class Creator33> struct AnyCreator {
    Creator31 c31 = nullptr;
    Creator33 c33 = nullptr;

    AnyCreator() = default;
    AnyCreator(std::nullptr_t) {}
    AnyCreator(Creator31 c) : c31(c) {}
    AnyCreator(Creator33 c) : c33(c) {}
    explicit operator bool() const { return c31 || c33; }
    bool operator==(const AnyCreator& o) const
    {
        return c31 == o.c31 && c33 == o.c33;
    }
};
using InputCreator
    = AnyCreator<v3_1::ImageInput::Creator, v3_3::ImageInput::Creator>;
using OutputCreator
    = AnyCreator<v3_1::ImageOutput::Creator, v3_3::ImageOutput::Creator>;

/// Call the creator and return the result as an `II` (v3_1::ImageInput or
/// v3_3::ImageInput), wrapped by an adapter only if it's of the other ABI. Upon
/// failure, return an empty pointer and set `error`, but not the global OIIO
/// error, since callers may recover by trying another format.
template<class II>
std::unique_ptr<II> create_input(const InputCreator& creator,
                                 std::string& error);
template<class IO>
std::unique_ptr<IO> create_output(const OutputCreator& creator,
                                  std::string& error);

OIIO_API std::string compute_sha1(ImageInput* input, int subimage, int miplevel,
                                  std::string& err);
OIIO_API bool print_stats(std::ostream& out, string_view indent,
                          const ImageBuf& input, const ImageSpec& spec, ROI roi,
                          std::string& err);



enum class ComputeDevice : int {
    CPU  = 0,
    CUDA = 1,
    // Might expand later...
};

// Which compute device is currently active, and should be used by any
// OIIO facilities that know how to use it.
OIIO_API ComputeDevice compute_device();

#if 0
/// Return true if CUDA is available to OpenImageIO at this time -- support
/// enabled at build time, and has already been turned on with enable_cuda()
/// or with OIIO::attribute("cuda", 1), and hardware is present and was
/// successfully initialized.
OIIO_API bool
openimageio_cuda();
#endif

// Set an attribute related to OIIO's use of GPUs/compute devices. This is a
// strictly internal function. User code should just call OIIO::attribute()
// and GPU-related attributes will be directed here automatically.
OIIO_API bool gpu_attribute(string_view name, TypeDesc type, const void* val);

// Retrieve an attribute related to OIIO's use of GPUs/compute devices. This
// is a strictly internal function. User code should just call
// OIIO::getattribute() and GPU-related attributes will be directed here
// automatically.
OIIO_API bool gpu_getattribute(string_view name, TypeDesc type, void* val);


/// Allocate compute device memory
OIIO_API void* device_malloc(size_t size);

/// Allocate unified compute device memory -- visible on both CPU & GPU
OIIO_API void* device_unified_malloc(size_t size);

/// Free compute device memory
OIIO_API void device_free(void* mem);

}  // namespace pvt



OIIO_NAMESPACE_END


OIIO_NAMESPACE_3_1_BEGIN
namespace pvt {
/// Lets an ABI adapter share the mutex of the ImageInput that it wraps.
struct ImageInputAccess {
    /// The mutex that belongs to `in`.
    static std::recursive_mutex* mutex(const v3_1::ImageInput& in);
    static std::recursive_mutex* mutex(const v3_3::ImageInput& in);
    /// Make `in.lock()` (and unlock, try_lock) use `mutex`, which must outlive
    /// all such calls. `in` must have been constructed by this library.
    static void set_lock_mutex(v3_1::ImageInput& in,
                               std::recursive_mutex* mutex);
    static void set_lock_mutex(v3_3::ImageInput& in,
                               std::recursive_mutex* mutex);
};

/// Test harness for reading an image, analogous to calling
/// ImageInput::read_image(), but it doesn't return pixels and does as little
/// extraneous allocation as possible. What is this good for? (1) Benchmarking
/// just the read itself; (2) Fuzz testing; (3) Debugging the code path where
/// fuzz testing revealed a specific error.
OIIO_API bool test_read_image(ImageInput& inp, int subimage, int miplevel,
                              TypeDesc format = TypeUInt8);

OIIO_API bool test_read_image(v3_3::ImageInput& inp, int subimage, int miplevel,
                              TypeDesc format = TypeUInt8);

/// Read all subimage and MIP levels of the open file.
OIIO_API bool test_read_all_images(ImageInput& inp,
                                   TypeDesc format = TypeUInt8);
OIIO_API bool test_read_all_images(v3_3::ImageInput& inp,
                                   TypeDesc format = TypeUInt8);

/// Return the sorted, unique, non-NaN set of all depths in `z` and `zback`,
/// i.e., every depth at which a deep pixel with those samples must be split.
std::vector<float> deep_split_depths(cspan<float> z, cspan<float> zback);

/// For each of the sorted `depths` (as returned by deep_split_depths), return
/// the index of the first depth that can split what remains behind a split at
/// that depth. That is usually just the next one, but may skip some if storing
/// the remainder's front in a Z channel of type `ztype` rounds it up.
std::vector<size_t> deep_split_next(cspan<float> depths, TypeDesc ztype);

/// Return the number of samples that a deep pixel with the given sample
/// `z` and `zback` values will have after splitting at the `depths`, where
/// `next` is as returned by deep_split_next. Counting may stop early once the
/// total exceeds `maxsamples`.
int64_t deep_split_count(cspan<float> depths, cspan<size_t> next,
                         cspan<float> z, cspan<float> zback,
                         int64_t maxsamples);

/// Maximum number of samples, each of `samplesize` bytes, that splitting may
/// produce in one deep pixel.
int64_t deep_split_limit(size_t samplesize);
}  // namespace pvt
OIIO_NAMESPACE_3_1_END

OIIO_NAMESPACE_BEGIN
namespace pvt {
using v3_1::pvt::test_read_all_images;
using v3_1::pvt::test_read_image;
}  // namespace pvt
OIIO_NAMESPACE_END


#endif  // OPENIMAGEIO_IMAGEIO_PVT_H
