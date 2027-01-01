Release 3.3 (anticipated Sep/Oct, 2027?) -- compared to 3.2.1.0
---------------------------------------------------------------

**Executive Summary / Highlights**

### New minimum dependencies and compatibility changes:
  - *iv*: OpenGL 2 is now the minimum. Remove the `FORCE_OPENGL_1` build option, which no longer had any effect. [#5776](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5776) (by @lgritz / Larry Gritz)

### ⛰️  New features and public API changes:
* *New image file format support:*
  - *raw*: IOProxy support, so camera raw images can be read from memory or any other IOProxy. [#5745](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5745) (by @servantftransperfect / Fabien Servant) [#5783](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5783) (by @lgritz / Larry Gritz)
* *oiiotool new features and major improvements*:
* *Command line utilities*:
  - *iv*: Add comparison modes (wipe, absolute difference, and FLIP) and a `--compare` command line flag. [#5584](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5584) (by @linsen458-spec / Ethan Lin) (3.3.0.0, 3.2.3.0)
  - *iv*: Add a Help > Image Formats dialog. [#5696](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5696) (by @linsen458-spec / Ethan Lin) (3.3.0.0, 3.2.3.0)
* *ImageBuf/ImageBufAlgo*:
  - ImageSpecs filled by ImageBuf and ImageCache now carry `oiio:SourcePath` and `oiio:SourceFileFormat` provenance hints, retained through spec copies and ImageBufAlgo results (first input wins). Like other `oiio:` hints, writers do not store them in files. [#5511](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5511) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
* *ImageCache/TextureSystem*:
  - *IC*: Add a `string_view` overload for `resolve_filename()`. [#5713](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5713) (by @jinhgkim / Jinnie Kim) (3.3.0.0, 3.2.3.0)
  - *IC*: Add byte-span and typed-span overloads of `get_image_info()`. The span-based `attribute()`/`getattribute()` now likewise accept spans larger than needed, and their errors go to the ImageCache's `geterror()` rather than the global `OIIO::geterror()`. A mismatch between the span element type and the requested type is now a contract violation in all builds, not only debug. [#5716](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5716) (by @jinhgkim / Jinnie Kim) (3.3.0.0, 3.2.4.0)
* New global attribute queries via OIIO::getattribute():
* Miscellaneous API changes:
  - *python*: Add pickle support for ImageSpec and ImageBuf (including pixels or deep data, metadata, and thumbnail). This also enables `copy.copy`, `copy.deepcopy`, and passing them to `multiprocessing` workers. [#5761](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5761) (by @Samyra312007 / Sahil Kumar)
  - *typedesc, paramlist*: Fixes to typed-span `attribute()`, `getattribute()`, and related calls in all classes: spans of `std::string` or `string_view`, which could crash or corrupt the string, are now a compile-time error; mutable `std::byte` spans are accepted; the typed-span `OIIO::getattribute()` now compiles. [#5769](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5769) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *dassert.h*: Rename the `OIIO_HARDENING_ASSERT_*` macros to `OIIO_CONTRACT_ASSERT_*` (the old names still work), document them, and make Debug builds default to the DEBUG hardening level. [#5718](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5718) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *platform.h*: Add `OIIO_ASSUME(x)` optimization hint macro, which promises the compiler that a condition is true. [#5780](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5780) (by @lgritz / Larry Gritz)
  - *imageio.h*: `OIIO::pvt::append_error()` is deprecated (nothing in OIIO calls it any more); it remains exported for ABI compatibility through 3.x and will be removed in 4.0. [#5622](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5622) (by @jinhgkim / Jinnie Kim)
  - *typedesc.h*: Add span-based `convert_type()` and use it in paramlist [#5655](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5655); the typed-span overload asserts that element types match [#5671](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5671) (by @jinhgkim / Jinnie Kim) (3.3.0.0, 3.2.3.0)
  - *platform.h*: Add `OIIO_NOINLINE` macro (complement to `OIIO_FORCEINLINE`). [#5626](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5626) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
* Color management improvements:
  - New `ColorConfig::get_chromaticities()` (a color space's primaries and white point as CIE xy) and `ColorConfig::get_transfer_function_gamma()` (pure-power transfer exponent, 1.0 for linear, 0 if unknown) queries, in C++ and Python. [#5521](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5521) [#5557](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5557) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - `ColorConfig::resolve()` follows the Color Interop ID recommendation for namespaced IDs (`acme:lin_ap1_scene`, `<config>:local:<base>`), so conversions to or from them no longer fail. [#5546](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5546) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - Conversions to and from Color Interop IDs the active config lacks now work, via a small built-in config holding the Color Interop Forum's published IDs and OCIO's `ocio:` IDs. [#5547](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5547) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - Give the linear display identities (`lin_rec709_display`, `lin_p3d65_display`, `lin_rec2020_display`) their CICP codes, so PNG and JPEG XL files written from them round-trip their color encoding. [#5540](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5540) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - Work around OpenColorIO 2.3/2.4 composing adjacent gamma ops in the wrong order, by omitting `OPTIMIZATION_COMP_GAMMA` in CPU processors and `iv`'s GPU processor on those versions. [#5517](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5517) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)

### 🚀  Performance improvements
  - *IBA*: `deep_merge()` (via `DeepData::merge_deep_pixels()`) on overlapping samples was O(N^4), so a deep image of a few KB could take minutes; it now splits each sample in a single pass. Pixels whose split result would exceed `limits:imagesize_MB` are rejected, and `DeepData::sort()` no longer can overflow the stack for pixels with many samples. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-984v-h3xp-jfg2) [#5701](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5701) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *jpegxl*: Decode pixels on first read rather than in `open()`, so header-only queries (iinfo, ImageCache spec lookups) no longer pay for a full decode; libjxl's working memory is now bounded relative to `limits:imagesize_MB`. [#5712](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5712) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *IC*: Reduce cache-line contention in ImageCache lookups, which made texture lookups scale badly when multiple threads sampled the same file. [#5565](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5565) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *thread.h*: Faster `spin_mutex` under contention via better pause/backoff, and fix `pause()` being an empty loop on arm64. [#5564](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5564) [#5583](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5583) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *color*: Load the color config on first use, not on construction, so opening a tagged image no longer builds the full OCIO config. [#5507](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5507) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - *color*: Resolve the color interop ID table's names once per config. [#5545](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5545) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)

### 🐛  Fixes and feature enhancements
  - *ImageInput*: `check_open()` now applies `limits:resolution` to the display window and tile sizes, and `limits:imagesize_MB` to a single tile, so tiny corrupt files can no longer trigger enormous allocations. Failed ImageBuf allocations are now handled gracefully by ImageBuf, IBA, and maketx. [#5519](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5519) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *ImageInput*: Prevent integer overflow in the generic read paths for files with very large data window origins, and copy only the in-range part of partial edge tiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-w6rq-j323-vmjm) [#5494](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5494) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *ImageInput*: Reading a deep image through the flat pixel API (`read_scanline(s)`, `read_tile(s)`, `read_image`) is now an error instead of overrunning the caller's buffer. ImageCache tile reads of deep files fail cleanly, and iconvert always converts deep inputs via the deep API. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-xvhw-cg57-wvf9) [#5676](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5676) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *ImageInput*: `read_native_scanlines()` with an explicit subimage now seeks before reading, fixing wrong-stride reads and buffer overruns when positioned on a different subimage or MIP level (including concurrent reads). Affects OpenEXR and readers relying on the base implementation, such as DDS and ICO. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4q72-ppwm-p2fg) [#5657](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5657) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *ImageInput*: `create()` and `open()` with a config spec ignored the supplied IOProxy, reading from disk instead. [#5770](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5770) (by @kvnloo / Kevin Rajan) (3.3.0.0, 3.2.4.0)
  - *ImageInput/ImageOutput*: All format readers and writers now consistently reject out-of-range scanlines, which could index outside internal buffers or falsely report success. Also fix the fits, gif, sgi, and webp writers for images with a nonzero data window origin. [#5734](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5734) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *imageio*: `copy_image()` gave wrong results or overran for planar, padded, or other non-contiguous layouts. [#5754](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5754) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *plugins*: Make DSO plugin registration order deterministic when plugins are not embedded. [#5720](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5720) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.20.0)
  - *ImageOutput*: `check_open()` resets an output spec's `alpha_channel`/`z_channel` to -1 if it doesn't refer to a real channel, protecting writers that used them as indices. [#5606](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5606) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *ImageOutput*: Reject writing 0-channel images. [#5668](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5668) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IB*: Constructors that wrap user memory described by a span reject spans too small for the image. [#5715](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5715) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IB*: `get_pixels()` with an `UNKNOWN` format is now an error instead of writing past the end of the buffer. The Python binding raises `ValueError` in this case. [#5728](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5728) (by @stevwya77 / Stephanie) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *IB, IBA, IC*: Guard against specs with out-of-range `alpha_channel` or `z_channel`, which could give wrong results or read out of bounds. [#5753](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5753) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *ImageBuf*: `nmiplevels()` returns 0 for non-ImageCache ImageBuf. [#5437](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5437) (by @luna-y-kim / Luna Kim) (3.3.0.0, 3.2.2.0)
  - *IBA*: `max()` clamped its channel range with `std::max` instead of `std::min` (bug since 2.2.6.1). [#5646](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5646) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *IBA*: When dst had more channels than a source, many operations read channels the source lacks, copying wrong values or overrunning its buffer. [#5664](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5664) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IBA*: `make_kernel("binomial")` overran its tap arrays for even or fractional sizes. [#5653](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5653) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IBA*: `paste()` of deep images didn't clip to the destination data window and ignored `chbegin`. [#5652](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5652) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IBA*: `compare()` (and thus idiff) now counts mismatched NaN/Inf values as failures; an image with NaN pixels could previously PASS. [#5675](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5675) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IBA*: `demosaic()` out-of-bounds index for images with a negative data window origin. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-rx95-hrww-cc3q) [#5680](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5680) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *IBA*: `colorconvert()` and related OCIO operations corrupted channels past the fourth instead of copying them unaltered, affecting multi-AOV EXRs (bug since 2.3.7.2). [#5640](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5640) (by @RafatH0ssain / Rafat Hossain) (3.3.0.0, 3.2.3.0)
  - *IBA*: Properly clamp `resample()` channel range and Highway row stride. [#5541](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5541) (by @wingfiring / JacksonSun-adsk) (3.3.0.0, 3.2.2.0)
  - *IBA*: Don't index `channelnames` past its size for images with more channels than `limits:channels` (e.g., from `channel_append`). [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4qvx-v25p-7hp9) [#5607](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5607) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *IBA*: `premult()` rejects `alpha_channel == nchannels`. [#5610](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5610) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *IBA*: `over()` gave wrong results when the destination was not contiguous RGBA float but both inputs were. [#5756](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5756) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *IBA*: `resize()` with non-separable filters ("disk", "radial-lanczos3") shifted the result vertically or read out of bounds when the x and y scale factors differed. [#5757](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5757) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *IBA*: `warp()` overran a buffer when the destination had fewer channels than the source. [#5795](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5795) (by @lgritz / Larry Gritz)
  - *IC*: UDIM patterns whose filenames contain regex metacharacters threw or failed to match their tiles. [#5665](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5665) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IC*: `get_image_info()` on a UDIM pattern with no valid files returned garbage instead of failing. [#5667](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5667) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *IC*: Color-managed tiles of files with more than `max_tile_channels` channels used the wrong channel count, giving wrong colors and writing past the tile. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-q8w7-q5f9-9r23) [#5670](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5670) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *IC*: A tile whose read failed no longer returns uninitialized pixels, or reports success if it is accessed again. [#5764](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5764) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *IC*: Handle textures that mix tiled and untiled MIP levels, which could overflow a tile buffer. [#5741](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5741) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *TS*: `texture3d()` read past the end of the tile for files with more than `max_tile_channels` channels. [#5744](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5744) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *color*: `IsData()` follows OCIO's lookup (names, aliases, roles, any case) and honors its `isdata` flag. [#5539](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5539) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - *color*: Keep the default view transform when copying configs on OCIO < 2.3.2. [#5538](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5538) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - *oiiotool*: Don't read past an empty `--info` result when `--metamatch` matches nothing. [#5537](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5537) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *iconvert*: Use a private ImageCache to gather subimage specs, avoiding a shutdown-time crash from files left open in the shared cache. [#5508](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5508) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *maketx*: `--ignore-unassoc` had no effect when reading from a file, due to a misspelled hint name. [#5639](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5639) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.3.0)
  - *iv*: Fix FLIP difference view for images of differing or non-power-of-two size, and when switching between difference modes. [#5719](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5719) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *python*: Fix overflow in `read_scanlines`/`read_tiles`/`get_pixels`. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-6mhj-qpxc-q6r9) [#5569](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5569) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *exif*: Canon MakerNote decoding could take exponential time on crafted files. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-v6gq-pf2c-3w4x) [#5703](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5703) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *icc*: Bound ICC decoding cost for profiles with many overlapping tags; the jpeg reader tolerates bad profiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-m4j3-vvxr-9jp7) [#5678](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5678) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *iptc*: Fix quadratic time and memory use when a file has many records of a repeatable IPTC tag. JPEG files with IPTC split over several APP13 segments now have it decoded all together. [#5736](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5736) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *bmp*: Decode 32-bit BI_BITFIELDS (V4/V5 header) pixels using the channel masks, including alpha. [#5650](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5650) (by @julianty / Alexander Julian Ty) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *cineon*: Harden reader against malformed files: fail on truncated pixel and user data reads, validate UserSize against the file length, bound header strings, reject mixed bit depths, fix 10-bit filled row size and end-of-line padding offsets, use 64-bit seek offsets. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-8v7h-8vp9-636c) [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-j4rh-x766-3xrf) [#5691](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5691) [#5704](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5704) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *dicom*: A failed `seek_subimage` no longer leaves the reader pointing at a refused subimage, and frames past the first are now reachable. [#5474](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5474) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *dpx*: Reader fixes: detect truncated pixel data instead of returning uninitialized buffer contents, and avoid integer overflow in scanline buffer offsets. [#5554](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5554) [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-mjr4-4wfh-9w9j) [#5568](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5568) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *dpx*: Writer mishandled subimages that differ from the first, which could read past the end of a buffer and copy heap memory into the output file. Subimages of differing resolution are now rejected, and each element's descriptor comes from its own subimage. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-v6vx-fx9v-qjw3) [#5608](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5608) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *dpx*: Harden reader: bound header strings, fix 10-bit filled row size and end-of-line padding for reads not starting at scanline 0, use 64-bit seek offsets. [#5708](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5708) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *dpx*: Avoid type-punned in-place packing for 10/12-bit writes, which would corrupt output on big-endian machines. [#5684](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5684) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *dpx*: Ignore an out-of-range original size in the header (or fail, if `imageinput:strict` is set) rather than using it for the display window. [#5735](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5735) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *exr*: Report true file size to OpenEXRCore size callback. [#5585](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5585) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *exr*: Fix overflows in deep, partial-tile, and chroma-luminance reads [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-qh34-wf5g-cjfp) [#5632](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5632) (3.3.0.0, 3.2.3.0, 3.1.20.0); luminance-chroma channel-subset reads overran the buffer [#5682](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5682) (3.3.0.0, 3.2.3.0) (by @lgritz / Larry Gritz)
  - *fits*: Fix off-by-one scanline offset in reader and writer. [#5555](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5555) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *fits,tiff*: Don't write channel names past the named list for files with more than `limits:channels` channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-r2g2-q534-vhq8) [#5656](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5656) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *gif*: Reject subimages whose resolution differs from the first. [#5609](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5609) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *gif*: Avoid int overflow of the writer's row offset for very large images. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4263-cfpj-85m5) [#5690](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5690) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *gif*: Reader set `alpha_channel` to 4 rather than 3. [#5752](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5752) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *heif*: Don't let libheif exceptions escape `open()` [#5556](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5556), better error message for a codec missing from libheif [#5602](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5602) (3.3.0.0, 3.2.3.0) (by @lgritz / Larry Gritz)
  - *iff*: Safety fixes: offsets in size_t, fix row flip. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-8xp4-cxj7-9547) [#5596](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5596) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *iff*: Writer rejects images with other than 3 or 4 color channels, which could overflow the heap in the RLE encoder. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-h98q-r2gv-55jh) [#5605](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5605) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *iff*: Writer fixes: 16-bit RLE RGBA files had the bytes of alpha swapped on little-endian machines (files already written this way will still read with wrong alpha); don't leave a spurious error pending after a routine conversion to uint16; check bounds of the RLE buffer in all builds. [#5774](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5774) (by @lgritz / Larry Gritz)
  - *jpeg*: Closing a 2-channel output before all scanlines were written padded from an undersized buffer, leaking heap memory into the file. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-r845-rvjx-cm2w) [#5633](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5633) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *jpeg*: Fatal libjpeg errors while writing are now reported as ordinary errors, instead of exiting the application. [#5730](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5730) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *jpeg*: Fix failure of lossless JPEG-to-JPEG `copy_image()`, and thus iconvert, when libjpeg-turbo is built with its default v6.2 API. [#5779](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5779) (by @lgritz / Larry Gritz)
  - *jpeg2000*: Reject HTJ2K tile layouts that bloat OpenJPH memory. [#5589](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5589) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *jpeg2000*: Writer silently dropped tiled output, and overran buffers on the last scanline. [#5611](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5611) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *jpeg2000*: Don't overread in sYCC conversion for images with fewer than 3 channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-f6x5-w777-jf87) [#5634](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5634) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *jpeg2000*: Decode subsampled HTJ2K components correctly; they previously could hang the decoder. [#5643](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5643) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *jpeg2000*: Reject files too small for their declared tile count. Also bump auto-built OpenJPH to 0.33.0 (fixing a heap overflow in 0.32.0's NLT marker parsing) and OpenEXR to 3.5.5. [#5709](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5709) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *jpegxl*: Propagate encoder and write failures at `close()` to callers, reject incomplete pixel buffers before calling libjxl, and clear buffered scanlines when an output is reused. [#5509](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5509) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *openvdb*: Bound header lengths before handing files to OpenVDB, so small corrupt files can't trigger multi-GB allocations or near-endless loops. [#5642](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5642) [#5699](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5699) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *png*: Preserve PNG Third Edition mastering display metadata (mDCV) as ten integer `mdcv_*` attributes on read (PNG and PNG-encoded ICO); written only when the record is complete, valid, and accompanied by cICP. [#5512](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5512) (by @zachlewis / Zach Lewis) (3.3.0.0, 3.2.2.0)
  - *pnm*: Reject out-of-range maxval; avoid int overflow when scaling 16-bit samples. [#5592](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5592) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *pnm*: Fix inconsistent PFM vertical flipping between reader and writer. [#5644](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5644) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *pnm*: Write PFM for half data, rather than a 16-bit PGM/PPM holding raw half bits. [#5677](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5677) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *psd*: Skip empty layers when reading PSD files. [#5562](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5562) (by @jeevan6996 / Jeevan Mohan Pawar) (3.3.0.0, 3.2.2.0)
  - *psd*: Reject layer missing a required channel id [#5599](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5599), bound RLE row lengths by available data [#5591](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5591) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *psd*: Skip the real user mask channel in layer records, which misaligned parsing of the rest of the layer. [#5666](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5666) (by @linsen458-spec / Ethan Lin) (3.3.0.0, 3.2.3.0)
  - *psd*: Fix out-of-bounds read of the background color for composites with more than 4 channels, and clamp out-of-range values when unassociating alpha. [#5723](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5723) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *psd*: RLE decoding gave wrong pixels when reading a 16 or 32 bit subimage of differing width without first seeking to it, and for valid files using the PackBits no-op code. [#5786](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5786) (by @lgritz / Larry Gritz)
  - *r3d*: Check decode status, validate clip geometry, report errors. [#5413](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5413) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *raw*: Include LibRaw error messages within ours [#5573](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5573), apply the compression-ratio check to the output spec [#5618](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5618) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *raw*: Fix Windows build by using `std::generic_category()` instead of POSIX-only `strerror_r`. [#5637](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5637) (by @jinhgkim / Jinnie Kim) (3.3.0.0, 3.2.3.0)
  - *raw*: Make the spec match the size and channel count of the image LibRaw produces (affects half-size, monochrome, and four-color sensor images), and report an error if they disagree instead of reading past the end of the buffer. [#5739](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5739) (by @Zaryob / Suleyman Poyraz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *raw*: Fix undefined behavior from a mismatched LibRaw Exif callback signature, which tripped sanitizers. [#5743](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5743) (by @mkruskal-google / Mike Kruskal) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *rla*: Fixes for reading and writing files with mixed per-channel data types [#5612](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5612) (3.3.0.0, 3.2.3.0, 3.1.20.0); reject channel type 3 instead of asserting [#5722](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5722) (3.3.0.0, 3.2.4.0, 3.1.21.0) (by @lgritz / Larry Gritz)
  - *sgi*: Bounds check the RLE run value byte for 8 bit data. [#5513](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5513) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *softimage*: Check `read_next_scanline` results. [#5590](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5590) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *tiff*: 64-bit size for LONG-typed IPTC data. [#5577](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5577) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *tiff*: Fix premultiply of unassociated alpha in subset and tiled reads. [#5614](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5614) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *tiff*: Int overflow safety in the TIFF writer for very large scanlines or tiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-w59v-h2g4-75rw) [#5613](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5613) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *tiff*: Cap libtiff internal allocations at `limits:imagesize_MB`. [#5616](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5616) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *tiff*: Fix stack overflow reading InkNames of multi-ink files. [#5600](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5600) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *tiff*: `read_native_tiles()` overran the buffer for partial edge tiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-262m-g9q9-59c2) [#5663](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5663) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *tiff*: Fix RGBA fallback over-read for files with more than 4 channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-26jr-532g-cjqh) [#5694](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5694) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *tiff*: Fix int overflow in parallel tile MinIsWhite inversion. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-36m5-fqvv-3xgp) [#5702](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5702) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *tiff*: Preserve `Exif:LensSpecification` on write. Multi-value float TIFF and Exif tags were passed to libtiff as the wrong type. [#5727](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5727) (by @Maxi741cv / Mixie) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *tiff*: Fix buffer over-read when writing IPTC data with libtiff 4.1. [#5737](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5737) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *tiff*: Honor `threads(1)` by not reading strips in parallel. [#5740](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5740) (by @Zaryob / Suleyman Poyraz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *tiff*: On Windows, error messages for files that can't be opened now show the filename correctly. Also bump auto-built libtiff to 4.7.2. [#5773](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5773) (by @lgritz / Larry Gritz)
  - *webp*: Write Exif metadata, including resolution. [#5673](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5673) (by @michalfapso / Michal Fapso) (3.3.0.0, 3.2.3.0)
  - *webp*: Clear the canvas when the first frame of an animation covers only part of it, rather than returning uninitialized pixels. [#5758](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5758) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *webp*: Fixes for animated files: wrong pixels outside an opaque frame after the first when the canvas has alpha, very slow reads of corrupt files with a large canvas, and redundant decoding when frames are read out of order. Also report `supports("multiimage")` and set `oiio:subimages` when there is more than one frame, so that ImageBuf sees them all. [#5796](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5796) (by @lgritz / Larry Gritz)
  - *xml*: Handle rational types in ImageSpec roundtrip. [#5581](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5581) (by @ayushactiveat / Ayush Singh) (3.3.0.0, 3.2.2.0)
  - *imageio*: `convert_pixel_values()` mishandled float types with vector semantics or array length, leaving the output unwritten. [#5700](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5700) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *hash.h*: lookup3 `hashlittle` read up to 3 bytes past the end of the key. [#5685](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5685) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *paramlist*: Check span size in byte-span calls [#5615](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5615) (3.3.0.0, 3.2.2.0), pass through all args in span-based ParamValue calls [#5631](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5631) (3.3.0.0, 3.2.3.0) (by @jinhgkim / Jinnie Kim)
  - *simd.h*: Avoid misaligned typed stores in partial `vint4`/`vfloat4` stores. [#5566](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5566) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *span.h*: Guard `spancpy`/`spanset`/`spanzero` against offset past end. [#5598](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5598) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)

### 🔧  Internals and developer goodies
  - *dassert.h*: Drop the pre-C++17 fallback for `OIIO_STATIC_ASSERT`. [#5672](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5672) (by @jinhgkim / Jinnie Kim)
  - *imageio.h*: Move the ImageInput and ImageOutput class definitions to new headers imageinput.h and imageoutput.h. Applications should continue to include imageio.h, which includes both. [#5777](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5777) (by @lgritz / Larry Gritz)
  - *unittest.h*: Add `OIIO_CHECK_CONTRACT_VIOLATION` macro, to test that code fails a contract assertion. [#5781](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5781) (by @lgritz / Larry Gritz)
  - *iv*: Isolate direct use of Qt behind a generic `Iv*` interface, to allow for other GUI toolkits. Also remove the never-implemented File > Print, and fix an uninitialized variable that could darken semi-transparent images. [#5776](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5776) (by @lgritz / Larry Gritz)
  - *psd*: Make the image resource loader table constant-initialized, using plain member function pointers instead of `std::function`. [#5683](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5683) (by @lgritz / Larry Gritz)
  - *int*: Move `errorfmt` to strutil.h so both libs can use it. [#5620](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5620) (by @jinhgkim / Jinnie Kim) (3.3.0.0, 3.2.2.0)
  - *internals*: Silence false positive warnings about uninitialized variables. [#5767](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5767) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *style*: Adjust .clang-format to more closely match OSL's choices, and reformat. [#5500](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5500) [#5534](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5534) (by @lgritz / Larry Gritz)

### 🏗  Build/test/CI and platform ports
* OIIO's CMake build system and scripts:
  - Default `USE_SIMD` on x86_64 is now `x86-64-v2` (was `sse4.2`); `USE_SIMD` accepts `x86-64-v2/v3/v4`, and bare `avx`/`avx2`/`avx512*` tokens are promoted to the level they guarantee. [#5451](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5451) (by @lgritz / Larry Gritz)
  - Fix libc++ hardening mode never being enabled (it tested the wrong compiler version variables). Release builds with clang >= 18 / Apple clang >= 17 now get `_LIBCPP_HARDENING_MODE_FAST`. [#5523](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5523) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - Dependency list options (`*_REQUIRED_DEPS`, etc.) accept commas as well as semicolons. [#5499](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5499) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - Move `IGNORE_HOMEBREWED_DEPS` logic to dependency_utils.cmake. [#5501](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5501) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - Clear stale dep version before refinding a local build. [#5578](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5578) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - Fix libuhdr auto-build compiler cmake variable name. [#5695](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5695) (by @lji-ilm / LI JI) (3.3.0.0, 3.2.3.0)
  - *build*: Fix `remove_prefixes_from_variable` breaking on CMake lists. [#5717](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5717) (by @DDoS / Aleksi Sapon) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - Keep local OpenEXR builds from finding a stale system OpenJPH. [#5729](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5729) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)
  - *python*: Build python stubs with nanobind stubgen and a pattern file [#5552](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5552), render `ImageSpec.format` as a property and restore `__version__` in the stubs [#5582](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5582) (by @linsen458-spec / Ethan Lin) (3.3.0.0, 3.2.2.0)
  - *python*: Use pybind11 `const_name`, since `_()` is deprecated in pybind11 master. [#5710](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5710) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
* Dependency and platform support:
  - Detect FFmpeg 8.1 and 9.x correctly. [#5535](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5535) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - Don't pass our minimum OpenJPH version to `find_package`. [#5587](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5587) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - Make simd.h and thread.h compile for ARM64EC with clang-cl. [#5635](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5635) (by @ThiagoIze / Thiago Ize) (3.3.0.0, 3.2.3.0)
  - Fix TLS crash on exit when building with /MT on Windows. [#5692](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5692) (by @Len3d / Elvic Liang) (3.3.0.0, 3.2.3.0)
  - *build*: Add support for SunOS/Solaris/Illumos. [#5726](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5726) (by @niclasr / Niclas Rosenvik) (3.3.0.0, 3.2.4.0)
* Testing and Continuous integration (CI) systems:
  - *test*: runtest.py gains `redirect_push()`/`redirect_pop()`, fixing the heif test failing on a second run. [#5476](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5476) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *test*: Fix the missing lock correctness check [#5574](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5574), fix misused lambda in `std::all_of` check [#5575](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5575) (by @jinhgkim / Jinnie Kim) (3.3.0.0, 3.2.2.0)
  - *test*: Fix spurious testsuite/texture-texture3d failures [#5588](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5588), fix texture-device-devicecheck needing fmt headers first [#5542](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5542), set PYTHONPATH to this build's bindings for every test [#5553](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5553) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *test*: Cover out-of-order and post-failure subimage seeks [#5524](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5524), let imageinout_test skip one format [#5603](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5603), lower harness `limits:imagesize_MB` to 512 [#5617](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5617) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *test*: Update reference output for configurations not exercised in GHA CI. [#5551](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5551) (by @lgritz / Larry Gritz)
  - *test*: Compare lossy lj2k output to the source rather than a ref image [#5674](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5674), runtest.py truncates all text outputs before running [#5669](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5669), openexr-bomb ref output for OpenEXR 3.5.5+ [#5705](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5705) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *test*: Make timer_test measure its sleeps instead of assuming they are exact. [#5738](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5738) (by @Len3d / Elvic Liang) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *test*: New jpeg-ultrahdr reference output for a libultrahdr change. [#5750](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5750) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *ci*: Python wheel fixes: upload wheels for 3.2.* [#5572](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5572), Python 3.15 wheels [#5533](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5533), pin Linux wheel job to ubuntu-24.04 [#5621](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5621) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *ci*: Test better span of libuhdr versions, auto-build default 2.0.2. [#5526](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5526) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *ci*: Imath+OpenEXR CI and autobuild improvements [#5529](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5529), adjust dependency pins on oldest, latest, and bleeding [#5543](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5543), adjust freetype in 'latest' and 'oldest' jobs [#5579](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5579) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *ci*: Remove MacOS14 tests, GitHub is retiring the runner. [#5532](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5532) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0, 3.1.19.0)
  - *ci*: Much faster Windows CI: cache the dependencies built from source [#5624](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5624) (3.3.0.0, 3.2.3.0, 3.1.20.0), evaluate unittest.h SIMD check macro arguments only once, which greatly reduced MSVS compile time of simd_test [#5628](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5628) (3.3.0.0, 3.2.3.0), split the ImageBufAlgo Python bindings into parts to tame MSVS compile time [#5629](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5629) (3.3.0.0, 3.2.3.0) (by @lgritz / Larry Gritz)
  - *ci*: For Mac CI, be sure the right numpy is installed. [#5641](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5641) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0, 3.1.20.0)
  - *ci*: Test against OpenJPH 0.33.0 [#5647](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5647), fix SonarCloud analysis [#5679](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5679), GitHub Actions lockfile and dependabot [#5686](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5686) [#5687](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5687) [#5689](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5689) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - *ci*: Update the dependency versions tested by CI, document the latest tested versions in INSTALL.md, and raise the default libjxl for local builds to 0.13.0, which has security fixes. [#5785](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5785) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *ci*: Avoid Homebrew updates and installs on Mac Intel, which now build from source and time out. [#5751](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5751) [#5759](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5759) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *ci*: Build ABI-check jobs with `-Og` to reduce abi-dumper false positives. [#5755](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5755) [#5768](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5768) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0, 3.1.21.0)
  - *ci*: Dependabot updates of GitHub Actions [#5721](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5721) (3.3.0.0, 3.2.4.0), [#5798](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5798).
  - *ci/fuzz*: Coverage-instrument the libraries in fuzz builds. [#5586](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5586) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)

### 📚  Notable documentation changes
  - Clarify `oiiotool --dup` reference semantics and in-place commands. [#5548](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5548) (by @linsen458-spec / Ethan Lin) (3.3.0.0, 3.2.2.0)
  - Document `ImageBufAlgo::normalize()`. [#5625](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5625) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - Bump docs workflow dependency versions (sphinx, breathe, etc). [#5536](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5536) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.2.0)
  - *docs*: Fix `ParamValue` doxygen docs. [#5766](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5766) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.4.0)

### 🏢  Project Administration
  - Amend TSC membership per Oct 5 2026 vote. [#5544](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5544) (by @grdanny / Danny Greenstein)
  - Agent/AI tooling and docs: add the oiio-input-security-audit skill and archive the format audit spec, improve it, add a check-dependency-minmax skill and make it project-neutral, stop AGENTS.md from recommending direct CHANGES.md edits, fix the relative import path in `.claude/CLAUDE.md`. [#5559](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5559) [#5597](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5597) [#5580](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5580) [#5630](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5630) [#5576](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5576) [#5604](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5604), add a commit-message skill [#5654](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5654), have the audit skill tell the user it is in use [#5706](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5706), add a backport-recent-patches skill [#5771](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5771) (3.3.0.0, 3.2.4.0), move the security audit bug catalog and format notes to docs/dev [#5724](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5724) (3.3.0.0, 3.2.4.0) (by @lgritz / Larry Gritz, @jinhgkim / Jinnie Kim)
  - Security policy: only accept vulnerability reports for supported release branches [#5707](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5707); SECURITY.md lists released fixes for pending-CVE advisories [#5711](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5711) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - Switch release-announcements to the linuxfoundation action. [#5697](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5697) (by @lgritz / Larry Gritz) (3.3.0.0, 3.2.3.0)
  - Update list of published advisories in SECURITY.md [#5733](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5733) (3.3.0.0, 3.2.4.0, 3.1.21.0), link to release notes from the Slack release announcement [#5763](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5763) (3.3.0.0, 3.2.4.0) (by @lgritz / Larry Gritz)

### 🤝  Contributors


---
---






















Release 3.2.4.0 (Jan 1, 2027) -- compared to 3.2.3.0
----------------------------------------------------
  - *IC*: Add span-based `get_image_info()` overloads that check the size of the destination. The span versions of `attribute()` and `getattribute()` now accept spans larger than needed, and a mismatch between the span element type and the requested type is now a contract violation in all builds, not only debug. [#5716](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5716) (by @jinhgkim / Jinnie Kim)
  - *typedesc, paramlist*: Fixes to typed-span `attribute()`, `getattribute()`, and related calls in all classes: spans of `std::string` or `string_view`, which could crash or corrupt the string, are now a compile-time error; mutable `std::byte` spans are accepted; the typed-span `OIIO::getattribute()` now compiles. [#5769](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5769) (by @lgritz / Larry Gritz)
  - *ImageInput*: `create()` and `open()` with a config spec ignored the supplied IOProxy, reading from disk instead. [#5770](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5770) (by @kvnloo / Kevin Rajan)
  - *ImageInput/ImageOutput*: All format readers and writers now consistently reject out-of-range scanlines, which could index outside internal buffers or falsely report success. Also fix the fits, gif, sgi, and webp writers for images with a nonzero data window origin. [#5734](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5734) (by @lgritz / Larry Gritz)
  - *ImageInput/ImageOutput*: Make the registration order of non-embedded (DSO) format plugins deterministic. [#5720](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5720) (by @lgritz / Larry Gritz)
  - *imageio*: `copy_image()` gave wrong results or overran for planar, padded, or other non-contiguous layouts. [#5754](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5754) (by @lgritz / Larry Gritz)
  - *IB*: `get_pixels()` with an `UNKNOWN` format is now an error instead of writing past the end of the buffer. The Python binding raises `ValueError` in this case. [#5728](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5728) (by @stevwya77 / Stephanie)
  - *IB, IBA, IC*: Guard against specs with out-of-range `alpha_channel` or `z_channel`, which could give wrong results or read out of bounds. [#5753](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5753) (by @lgritz / Larry Gritz)
  - *IBA*: `deep_merge()` is much faster for pixels with many overlapping samples, which could take minutes for a tiny file. Merges whose result would exceed `limits:imagesize_MB` are now an error. Also fix a possible stack overflow when sorting deep pixels with very many samples. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-984v-h3xp-jfg2) [#5701](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5701) (by @lgritz / Larry Gritz)
  - *IBA*: `over()` gave wrong results when the destination was not contiguous RGBA float but both inputs were. [#5756](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5756) (by @lgritz / Larry Gritz)
  - *IBA*: `resize()` with non-separable filters ("disk", "radial-lanczos3") shifted the result vertically or read out of bounds when the x and y scale factors differed. [#5757](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5757) (by @lgritz / Larry Gritz)
  - *IC*: A tile whose read failed no longer returns uninitialized pixels, or reports success if it is accessed again. [#5764](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5764) (by @lgritz / Larry Gritz)
  - *IC*: Handle textures that mix tiled and untiled MIP levels, which could overflow a tile buffer. [#5741](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5741) (by @lgritz / Larry Gritz)
  - *TS*: `texture3d()` read past the end of the tile for files with more than `max_tile_channels` channels. [#5744](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5744) (by @lgritz / Larry Gritz)
  - *iv*: Fix FLIP difference view for images of differing or non-power-of-two size, and when switching between difference modes. [#5719](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5719) (by @lgritz / Larry Gritz)
  - *iptc*: Fix quadratic time and memory use when a file has many records of a repeatable IPTC tag. JPEG files with IPTC split over several APP13 segments now have it decoded all together. [#5736](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5736) (by @lgritz / Larry Gritz)
  - *dpx*: Ignore an out-of-range original size in the header (or fail, if `imageinput:strict` is set) rather than using it for the display window. [#5735](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5735) (by @lgritz / Larry Gritz)
  - *gif*: Reader set `alpha_channel` to 4 rather than 3. [#5752](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5752) (by @lgritz / Larry Gritz)
  - *jpeg*: Fatal libjpeg errors while writing are now reported as ordinary errors, instead of exiting the application. [#5730](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5730) (by @lgritz / Larry Gritz)
  - *jpeg2000*: Reject corrupt files that are too small for the number of tiles they declare. Local builds of dependencies now default to OpenJPH 0.33.0 (which fixes a buffer overflow) and OpenEXR 3.5.5. [#5709](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5709) [#5729](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5729) (by @lgritz / Larry Gritz)
  - *jpegxl*: `open()` now reads only the header, and pixels are decoded at the first pixel read, so header-only queries are much cheaper. Corrupt pixel data is therefore reported when reading pixels rather than at open. Also bound the working memory used by libjxl, based on `limits:imagesize_MB`. [#5712](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5712) (by @lgritz / Larry Gritz)
  - *psd*: Fix out-of-bounds read of the background color for composites with more than 4 channels, and clamp out-of-range values when unassociating alpha. [#5723](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5723) (by @lgritz / Larry Gritz)
  - *raw*: Make the spec match the size and channel count of the image LibRaw produces (affects half-size, monochrome, and four-color sensor images), and report an error if they disagree instead of reading past the end of the buffer. [#5739](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5739) (by @Zaryob / Suleyman Poyraz)
  - *raw*: Fix undefined behavior from a mismatched LibRaw Exif callback signature, which tripped sanitizers. [#5743](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5743) (by @mkruskal-google / Mike Kruskal)
  - *rla*: Reject files with invalid channel type 3 instead of asserting. [#5722](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5722) (by @lgritz / Larry Gritz)
  - *tiff*: Preserve `Exif:LensSpecification` on write. Multi-value float TIFF and Exif tags were passed to libtiff as the wrong type. [#5727](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5727) (by @Maxi741cv / Mixie)
  - *tiff*: Fix buffer over-read when writing IPTC data with libtiff 4.1. [#5737](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5737) (by @lgritz / Larry Gritz)
  - *tiff*: Honor `threads(1)` by not reading strips in parallel. [#5740](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5740) (by @Zaryob / Suleyman Poyraz)
  - *webp*: Clear the canvas when the first frame of an animation covers only part of it, rather than returning uninitialized pixels. [#5758](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5758) (by @lgritz / Larry Gritz)
  - *build*: Add support for SunOS/Solaris/Illumos. [#5726](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5726) (by @niclasr / Niclas Rosenvik)
  - *build*: Fix `remove_prefixes_from_variable` breaking on CMake lists. [#5717](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5717) (by @DDoS / Aleksi Sapon)
  - *dassert.h*: Rename the `OIIO_HARDENING_ASSERT_*` macros to `OIIO_CONTRACT_ASSERT_*` (the old names still work), document them, and make Debug builds default to the DEBUG hardening level. [#5718](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5718) (by @lgritz / Larry Gritz)
  - *internals*: Silence false positive warnings about uninitialized variables. [#5767](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5767) (by @lgritz / Larry Gritz)
  - *ci*: Update the dependency versions tested by CI, document the latest tested versions in INSTALL.md, and raise the default libjxl for local builds to 0.13.0, which has security fixes. [#5785](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5785) (by @lgritz / Larry Gritz)
  - *ci*: Avoid Homebrew updates and installs on Mac Intel, which now build from source and time out. [#5751](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5751) [#5759](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5759) (by @lgritz / Larry Gritz)
  - *ci*: Build ABI-check jobs with `-Og` to reduce abi-dumper false positives. [#5755](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5755) [#5768](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5768) (by @lgritz / Larry Gritz)
  - *test*: Make timer_test measure its sleeps instead of assuming they are exact. [#5738](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5738) (by @Len3d / Elvic Liang)
  - *test*: New jpeg-ultrahdr reference output for a libultrahdr change. [#5750](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5750) (by @lgritz / Larry Gritz)
  - *docs*: Fix `ParamValue` doxygen docs. [#5766](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5766) (by @lgritz / Larry Gritz)
  - *admin*: Update list of published advisories in SECURITY.md [#5733](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5733), link to release notes from the Slack release announcement [#5763](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5763). (by @lgritz / Larry Gritz)


Release 3.2.3.0 (Dec 1, 2026) -- compared to 3.2.2.0
----------------------------------------------------
  - *iv*: Add comparison modes (wipe, absolute difference, and FLIP) and a `--compare` command line flag. [#5584](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5584) (by @linsen458-spec / Ethan Lin)
  - *iv*: Add a Help > Image Formats dialog. [#5696](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5696) (by @linsen458-spec / Ethan Lin)
  - *IC*: Add a `string_view` overload for `resolve_filename()`. [#5713](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5713) (by @jinhgkim / Jinnie Kim)
  - *typedesc*: Add span-based `convert_type()` and use it in paramlist [#5655](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5655); the typed-span overload asserts that element types match [#5671](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5671) (by @jinhgkim / Jinnie Kim)
  - *ImageInput*: Reading a deep image through the flat pixel API (`read_scanline(s)`, `read_tile(s)`, `read_image`) is now an error instead of overrunning the caller's buffer. ImageCache tile reads of deep files fail cleanly, and iconvert always converts deep inputs via the deep API. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-xvhw-cg57-wvf9) [#5676](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5676) (by @lgritz / Larry Gritz)
  - *ImageInput*: `read_native_scanlines()` with an explicit subimage now seeks before reading, fixing wrong-stride reads and buffer overruns when positioned on a different subimage or MIP level (including concurrent reads). Affects OpenEXR and readers relying on the base implementation, such as DDS and ICO. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4q72-ppwm-p2fg) [#5657](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5657) (by @lgritz / Larry Gritz)
  - *ImageOutput*: `check_open()` resets an out-of-range `alpha_channel` or `z_channel` to -1, so writers never index past the real channels. [#5606](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5606) (by @lgritz / Larry Gritz)
  - *ImageOutput*: Reject writing 0-channel images. [#5668](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5668) (by @lgritz / Larry Gritz)
  - *IB*: Constructors that wrap user memory described by a span reject spans too small for the image. [#5715](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5715) (by @lgritz / Larry Gritz)
  - *IBA*: When dst had more channels than a source, many operations read channels the source lacks, copying wrong values or overrunning its buffer. [#5664](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5664) (by @lgritz / Larry Gritz)
  - *IBA*: `max()` clamped the channel range with `std::max` instead of `std::min`. [#5646](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5646) (by @lgritz / Larry Gritz)
  - *IBA*: `make_kernel("binomial")` overran its tap arrays for even or fractional sizes. [#5653](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5653) (by @lgritz / Larry Gritz)
  - *IBA*: `paste()` of deep images didn't clip to the destination data window and ignored `chbegin`. [#5652](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5652) (by @lgritz / Larry Gritz)
  - *IBA*: `compare()` (and thus idiff) now counts mismatched NaN/Inf values as failures; an image with NaN pixels could previously PASS. [#5675](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5675) (by @lgritz / Larry Gritz)
  - *IBA*: `demosaic()` out-of-bounds index for images with a negative data window origin. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-rx95-hrww-cc3q) [#5680](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5680) (by @lgritz / Larry Gritz)
  - *IC*: UDIM patterns whose filenames contain regex metacharacters threw or failed to match their tiles. [#5665](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5665) (by @lgritz / Larry Gritz)
  - *IC*: `get_image_info()` on a UDIM pattern with no valid files returned garbage instead of failing. [#5667](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5667) (by @lgritz / Larry Gritz)
  - *IC*: Color-managed tiles of files with more than `max_tile_channels` channels used the wrong channel count, giving wrong colors and writing past the tile. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-q8w7-q5f9-9r23) [#5670](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5670) (by @lgritz / Larry Gritz)
  - *maketx*: `--ignore-unassoc` had no effect when reading from a file. [#5639](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5639) (by @zachlewis / Zach Lewis)
  - *color*: `colorconvert()` corrupted channels past the fourth. [#5640](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5640) (by @RafatH0ssain / Rafat Hossain)
  - *exif*: Canon MakerNote decoding could take exponential time on crafted files. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-v6gq-pf2c-3w4x) [#5703](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5703) (by @lgritz / Larry Gritz)
  - *icc*: Bound ICC decoding cost for profiles with many overlapping tags; the jpeg reader tolerates bad profiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-m4j3-vvxr-9jp7) [#5678](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5678) (by @lgritz / Larry Gritz)
  - *bmp*: Decode 32-bit BI_BITFIELDS (V4/V5 header) pixels using the channel masks, including alpha. [#5650](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5650) (by @julianty / Alexander Julian Ty)
  - *cineon*: Harden reader against malformed files: fail on truncated pixel and user data reads, validate UserSize against the file length, bound header strings, reject mixed bit depths, fix 10-bit filled row size and end-of-line padding offsets, use 64-bit seek offsets. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-8v7h-8vp9-636c) [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-j4rh-x766-3xrf) [#5691](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5691) [#5704](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5704) (by @lgritz / Larry Gritz)
  - *dpx*: Harden reader: bound header strings, fix 10-bit filled row size and end-of-line padding for reads not starting at scanline 0, use 64-bit seek offsets. [#5708](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5708) (by @lgritz / Larry Gritz)
  - *dpx*: Avoid type-punned in-place packing for 10/12-bit writes, which would corrupt output on big-endian machines. [#5684](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5684) (by @lgritz / Larry Gritz)
  - *fits,tiff*: Don't write channel names past the named list for files with more than `limits:channels` channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-r2g2-q534-vhq8) [#5656](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5656) (by @lgritz / Larry Gritz)
  - *gif*: Avoid int overflow of the writer's row offset for very large images. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4263-cfpj-85m5) [#5690](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5690) (by @lgritz / Larry Gritz)
  - *heif*: Better error message when libheif lacks the needed codec. [#5602](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5602) (by @lgritz / Larry Gritz)
  - *iff*: Writer rejects images with other than 3 or 4 color channels or an out-of-range `z_channel`, which could overflow the heap in the 16-bit RLE encoder. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-h98q-r2gv-55jh) [#5605](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5605) (by @lgritz / Larry Gritz)
  - *jpeg*: Closing a 2-channel output before all scanlines were written padded from an undersized buffer, leaking heap memory into the file. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-r845-rvjx-cm2w) [#5633](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5633) (by @lgritz / Larry Gritz)
  - *jpeg2000*: Writer dropped tiled output, leaving an empty or truncated file, and overran on the last scanline. [#5611](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5611) (by @lgritz / Larry Gritz)
  - *jpeg2000*: Don't overread in sYCC conversion for images with fewer than 3 channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-f6x5-w777-jf87) [#5634](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5634) (by @lgritz / Larry Gritz)
  - *jpeg2000*: Decode subsampled HTJ2K components correctly; they previously could hang the decoder. [#5643](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5643) (by @lgritz / Larry Gritz)
  - *openexr*: Fix overflows in deep, partial-tile, and chroma-luminance reads. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-qh34-wf5g-cjfp) [#5632](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5632) [#5682](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5682) (by @lgritz / Larry Gritz)
  - *openvdb*: Bound header lengths before handing files to OpenVDB, so small corrupt files can't trigger multi-GB allocations or near-endless loops. [#5642](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5642) [#5699](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5699) (by @lgritz / Larry Gritz)
  - *pnm*: Fix inconsistent PFM vertical flipping between reader and writer. [#5644](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5644) (by @lgritz / Larry Gritz)
  - *pnm*: Write PFM for half data, rather than a 16-bit PGM/PPM holding raw half bits. [#5677](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5677) (by @lgritz / Larry Gritz)
  - *psd*: Skip the real user mask channel in layer records, which misaligned parsing of the rest of the layer. [#5666](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5666) (by @linsen458-spec / Ethan Lin)
  - *rla*: Fixes for reading and writing files with mixed per-channel data types. [#5612](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5612) (by @lgritz / Larry Gritz)
  - *tiff*: `read_native_tiles()` overran the buffer for partial edge tiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-262m-g9q9-59c2) [#5663](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5663) (by @lgritz / Larry Gritz)
  - *tiff*: Fix RGBA fallback over-read for files with more than 4 channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-26jr-532g-cjqh) [#5694](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5694) (by @lgritz / Larry Gritz)
  - *tiff*: Fix int overflow in parallel tile MinIsWhite inversion. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-36m5-fqvv-3xgp) [#5702](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5702) (by @lgritz / Larry Gritz)
  - *webp*: Write Exif metadata, including resolution. [#5673](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5673) (by @michalfapso / Michal Fapso)
  - *internals*: `convert_pixel_values()` mishandled float types with vector semantics or array length, leaving the output unwritten. [#5700](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5700) (by @lgritz / Larry Gritz)
  - *paramlist.h*: Pass through all args in span-based ParamValue calls. [#5631](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5631) (by @jinhgkim / Jinnie Kim)
  - *hash.h*: lookup3 `hashlittle` read up to 3 bytes past the end of the key. [#5685](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5685) (by @lgritz / Larry Gritz)
  - *build*: Use pybind11 `const_name`, since `_()` is deprecated in pybind11 master. [#5710](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5710) (by @lgritz / Larry Gritz)
  - *build*: Fix raw plugin build on Windows by not using POSIX-only `strerror_r`. [#5637](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5637) (by @jinhgkim / Jinnie Kim)
  - *build*: Fix libuhdr auto-build compiler cmake variable name. [#5695](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5695) (by @lji-ilm / LI JI)
  - *build*: Speed up compiling the Python bindings by splitting the ImageBufAlgo bindings into parts. [#5629](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5629) (by @lgritz / Larry Gritz)
  - *platform*: Fix TLS crash on exit when building with /MT on Windows. [#5692](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5692) (by @Len3d / Elvic Liang)
  - *platform*: Make simd.h and thread.h compile for ARM64EC with clang-cl. [#5635](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5635) (by @ThiagoIze / Thiago Ize)
  - *ci*: Cache the dependencies that Windows CI builds from source [#5624](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5624), ensure the right numpy for Mac CI [#5641](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5641), test against OpenJPH 0.33.0 [#5647](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5647), fix SonarCloud analysis [#5679](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5679), GitHub Actions lockfile and dependabot [#5686](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5686) [#5687](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5687) [#5689](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5689). (by @lgritz / Larry Gritz)
  - *unittest.h*: `OIIO_CHECK_*` macros evaluate their arguments only once, greatly speeding up the simd_test build. [#5628](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5628) (by @lgritz / Larry Gritz)
  - *test*: Compare lossy lj2k output to the source rather than a ref image [#5674](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5674), runtest.py truncates all text outputs before running [#5669](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5669), openexr-bomb ref output for OpenEXR 3.5.5+ [#5705](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5705). (by @lgritz / Larry Gritz)
  - *docs*: Document `ImageBufAlgo::normalize()`. [#5625](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5625) (by @lgritz / Larry Gritz)
  - *admin*: Security policy: only accept vulnerability reports for supported release branches [#5707](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5707); SECURITY.md lists released fixes for pending-CVE advisories [#5711](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5711). (by @lgritz / Larry Gritz)
  - *admin*: Switch release-announcements to the linuxfoundation action. [#5697](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5697) (by @lgritz / Larry Gritz)

Release 3.2.2.0 (Oct 28, 2026) -- compared to 3.2.1.3
----------------------------------------------------
  - *color*: Give the linear display identities their CICP codes. [#5540](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5540) (by @zachlewis / Zach Lewis)
  - *color*: Add chromaticities and transfer gamma queries to ColorConfig. [#5521](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5521) [#5557](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5557) (by @zachlewis / Zach Lewis)
  - *color*: Resolve namespaced Color Interop IDs. [#5546](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5546) (by @zachlewis / Zach Lewis)
  - *color*: Convert to and from Color Interop IDs the config lacks. [#5547](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5547) (by @zachlewis / Zach Lewis)
  - *color*: Preserve gamma conversion order with OCIO 2.3 and 2.4. [#5517](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5517) (by @zachlewis / Zach Lewis)
  - *color*: `IsData()` follows OCIO's lookup and its isdata flag. [#5539](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5539) (by @zachlewis / Zach Lewis)
  - *color*: Keep the default view transform when copying configs on OCIO < 2.3.2. [#5538](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5538) (by @zachlewis / Zach Lewis)
  - *color*: Load the color config on first use, not on construction. [#5507](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5507) (by @zachlewis / Zach Lewis)
  - *ImageSpec*: Carry source provenance on higher-level image specs. [#5511](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5511) (by @zachlewis / Zach Lewis)
  - *oiiotool*: Don't read past an empty `--info` result. [#5537](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5537) (by @zachlewis / Zach Lewis)
  - *perf*: Resolve the color interop ID table's names once per config. [#5545](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5545) (by @zachlewis / Zach Lewis)
  - *perf*: Reduce cache-line contention in ImageCache lookups. [#5565](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5565) (by @lgritz / Larry Gritz)
  - *perf*: Faster `spin_mutex` under contention; fix arm64 pause. [#5564](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5564) [#5583](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5583) (by @lgritz / Larry Gritz)
  - *IBA*: Properly clamp `resample()` channel range and Highway row stride. [#5541](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5541) (by @wingfiring / JacksonSun-adsk)
  - *IBA*: Don't index channelnames past its size. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4qvx-v25p-7hp9) [#5607](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5607) (by @lgritz / Larry Gritz)
  - *IBA*: `premult()` rejects `alpha_channel == nchannels`. [#5610](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5610) (by @lgritz / Larry Gritz)
  - *ImageBuf*: `nmiplevels()` returns 0 for non-ImageCache ImageBuf. [#5437](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5437) (by @luna-y-kim / Luna Kim)
  - *ImageInput*: Reject absurd tile/display sizes, and related fixes. [#5519](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5519) (by @lgritz / Larry Gritz)
  - *ImageInput*: Prevent integer overflow with large data window origins. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-w6rq-j323-vmjm) [#5494](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5494) (by @lgritz / Larry Gritz)
  - *dicom*: Fix rejected subimages, and reaching every frame. [#5474](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5474) (by @lgritz / Larry Gritz)
  - *dpx*: Better handling of truncated pixel data. [#5554](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5554) (by @lgritz / Larry Gritz)
  - *dpx*: Fix integer overflow in scanline buffer offset. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-mjr4-4wfh-9w9j) [#5568](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5568) (by @lgritz / Larry Gritz)
  - *dpx*: Writer mishandled subimages that differ from the first. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-v6vx-fx9v-qjw3) [#5608](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5608) (by @lgritz / Larry Gritz)
  - *exr*: Report true file size to OpenEXRCore size callback. [#5585](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5585) (by @lgritz / Larry Gritz)
  - *fits*: Fix off-by-one scanline offset in reader and writer. [#5555](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5555) (by @lgritz / Larry Gritz)
  - *gif*: Reject subimages whose resolution differs from the first. [#5609](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5609) (by @lgritz / Larry Gritz)
  - *heif*: Don't let libheif exceptions escape `open()`. [#5556](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5556) (by @lgritz / Larry Gritz)
  - *iconvert*: Use a private ImageCache to gather subimage specs. [#5508](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5508) (by @zachlewis / Zach Lewis)
  - *iff*: Safety fixes: offsets in size_t, fix row flip. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-8xp4-cxj7-9547) [#5596](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5596) (by @lgritz / Larry Gritz)
  - *jpeg2000*: Reject HTJ2K tile layouts that bloat OpenJPH memory. [#5589](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5589) (by @lgritz / Larry Gritz)
  - *jpegxl*: Propagate close-time encoder and write failures. [#5509](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5509) (by @zachlewis / Zach Lewis)
  - *paramlist*: Check span size in byte-span calls. [#5615](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5615) (by @jinhgkim / Jinnie Kim)
  - *png*: Preserve mastering display metadata (mDCV). [#5512](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5512) (by @zachlewis / Zach Lewis)
  - *pnm*: Reject out-of-range maxval; avoid int overflow when scaling. [#5592](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5592) (by @lgritz / Larry Gritz)
  - *psd*: Skip empty layers when reading PSD files. [#5562](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5562) (by @jeevan6996 / Jeevan Mohan Pawar)
  - *psd*: Reject layer missing a required channel id [#5599](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5599), bound RLE row lengths by available data [#5591](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5591) (by @lgritz / Larry Gritz)
  - *r3d*: Check decode status, validate clip geometry, report errors. [#5413](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5413) (by @lgritz / Larry Gritz)
  - *raw*: Include LibRaw error messages within ours [#5573](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5573), apply the compression-ratio check to the output spec [#5618](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5618) (by @lgritz / Larry Gritz)
  - *sgi*: Bounds check RLE run value byte for 8 bit data. [#5513](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5513) (by @lgritz / Larry Gritz)
  - *softimage*: Check `read_next_scanline` results. [#5590](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5590) (by @lgritz / Larry Gritz)
  - *tiff*: 64-bit size for LONG-typed IPTC data. [#5577](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5577) (by @lgritz / Larry Gritz)
  - *tiff*: Fix premultiply of unassociated alpha in subset and tiled reads. [#5614](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5614) (by @lgritz / Larry Gritz)
  - *tiff*: Integer overflow safety in TIFF writer. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-w59v-h2g4-75rw) [#5613](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5613) (by @lgritz / Larry Gritz)
  - *tiff*: Cap libtiff internal allocations at `limits:imagesize_MB`. [#5616](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5616) (by @lgritz / Larry Gritz)
  - *tiff*: Fix stack overflow reading InkNames of multi-ink files. [#5600](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5600) (by @lgritz / Larry Gritz)
  - *xml*: Handle rational types in ImageSpec roundtrip. [#5581](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5581) (by @ayushactiveat / Ayush Singh)
  - *python*: Render `ImageSpec.format` as a property and restore `__version__` in the python stubs. [#5582](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5582) (by @linsen458-spec / Ethan Lin)
  - *python*: Fix overflow in `read_scanlines`/`read_tiles`/`get_pixels`. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-6mhj-qpxc-q6r9) [#5569](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5569) (by @lgritz / Larry Gritz)
  - *python*: Build python stubs with nanobind stubgen and a pattern file. [#5552](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5552) (by @linsen458-spec / Ethan Lin)
  - *int*: Move `errorfmt` to strutil.h so both libs can use it. [#5620](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5620) (by @jinhgkim / Jinnie Kim)
  - *int*: Move IGNORE_HOMEBREWED_DEPS logic to dependency_utils.cmake. [#5501](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5501) (by @lgritz / Larry Gritz)
  - *platform.h*: Add `OIIO_NOINLINE`. [#5626](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5626) (by @lgritz / Larry Gritz)
  - *simd.h*: Avoid misaligned typed stores in partial `vint4`/`vfloat4` stores. [#5566](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5566) (by @lgritz / Larry Gritz)
  - *span.h*: Guard `spancpy`/`spanset`/`spanzero` against offset past end. [#5598](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5598) (by @lgritz / Larry Gritz)
  - *test*: Fix the missing lock correctness check [#5574](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5574), fix misused lambda in `std::all_of` check [#5575](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5575) (by @jinhgkim / Jinnie Kim)
  - *test*: Fix spurious testsuite/texture-texture3d failures [#5588](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5588), fix texture-device-devicecheck needing fmt headers first [#5542](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5542), set PYTHONPATH to this build's bindings for every test [#5553](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5553) (by @lgritz / Larry Gritz)
  - *test*: Cover out-of-order and post-failure subimage seeks [#5524](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5524), runtest.py `redirect_push()`/`redirect_pop()` [#5476](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5476), let imageinout_test skip one format [#5603](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5603), lower harness `limits:imagesize_MB` to 512 [#5617](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5617) (by @lgritz / Larry Gritz)
  - *build*: Clear stale dep version before refinding a local build. [#5578](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5578) (by @lgritz / Larry Gritz)
  - *build*: Accept commas in dependency list options. [#5499](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5499) (by @lgritz / Larry Gritz)
  - *build*: Fix libc++ hardening mode never being enabled. [#5523](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5523) (by @lgritz / Larry Gritz)
  - *build*: Detect FFmpeg 8.1 and 9.x correctly. [#5535](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5535) (by @lgritz / Larry Gritz)
  - *build*: Don't pass our minimum OpenJPH version to `find_package`. [#5587](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5587) (by @lgritz / Larry Gritz)
  - *build*: Python wheel fixes: upload wheels for 3.2.* [#5572](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5572), Python 3.15 wheels [#5533](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5533), pin Linux wheel job to ubuntu-24.04 [#5621](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5621) (by @lgritz / Larry Gritz)
  - *ci*: Test better span of libuhdr versions, auto-build default 2.0.2. [#5526](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5526) (by @lgritz / Larry Gritz)
  - *ci*: Imath+OpenEXR CI and autobuild improvements [#5529](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5529), adjust dependency pins on oldest, latest, and bleeding [#5543](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5543), adjust freetype in 'latest' and 'oldest' jobs [#5579](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5579) (by @lgritz / Larry Gritz)
  - *ci*: Remove MacOS14 tests, GitHub is retiring the runner. [#5532](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5532) (by @lgritz / Larry Gritz)
  - *ci/fuzz*: Coverage-instrument the libraries in fuzz builds. [#5586](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5586) (by @lgritz / Larry Gritz)
  - *docs*: Clarify `oiiotool --dup` reference semantics and in-place commands. [#5548](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5548) (by @linsen458-spec / Ethan Lin)
  - *docs*: Bump docs workflow dependency versions (sphinx, breathe, etc). [#5536](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5536) (by @lgritz / Larry Gritz)
  - *admin*: Agent/AI tooling and docs: add the oiio-input-security-audit skill and archive the format audit spec, improve it, add a check-dependency-minmax skill, stop AGENTS.md from recommending direct CHANGES.md edits, fix the relative import path in `.claude/CLAUDE.md`. [#5559](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5559) [#5597](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5597) [#5580](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5580) [#5576](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5576) [#5604](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5604) (by @lgritz / Larry Gritz, @jinhgkim / Jinnie Kim)


Release 3.2.1.3 (Oct 15, 2026) -- compared to 3.2.1.2
-----------------------------------------------------
Another no-change release tag to force a Python 3.15 wheel publish.
Sorry.


Release 3.2.1.2 (Oct 14, 2026) -- compared to 3.2.1.1
-----------------------------------------------------
No code changes, this is just a new release tag to force a Python 3.15 wheel
build.


Release 3.2.1.1 (Oct 2, 2026) -- compared to 3.2.1.0
----------------------------------------------------
  - *fix(ImageInput/Output)*: Honor the data window origin in the `image_span` read/write methods. [#5531](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5531)
  - *fix(docs)*: Fix oiiotool man page generation errors with gawk. [#5528](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5528)



Release 3.2 (Oct 1, 2026) -- compared to 3.1
-------------------------------------------------------
- Beta 1 (3.2.0.3-beta1): Sep 1, 2026
- Beta 2 (3.2.0.4-beta2): Sep 15, 2026
- Release Candidate 1 (3.2.0.5-RC1): Sep 27, 2026
- v3.2.1.0 supported release: Oct 1, 2026

**Executive Summary / Highlights**
  - JPEG support for writing Ultra-HDR images.
  - FLIP perceptual image comparison via `ImageBufAlgo::flip_diff()` and
    `oiiotool --flipdiff`.
  - Many color management improvements: use of Color Interop Forum (CIF)
    staandardized names throughout, support for CICF codes in file formats
    that allow them, better ICC profile R/W support.
  - Improved "thumbnail image" support by several image file formats, and via
    new oiiotool commands for adding and extracting thumbnails.
  - Dozens and dozens of security/bug improvements to harden the various file
    format readers against corrupted or malicious image file input.
  - Switch Python bindings to [nanobind](https://github.com/wjakob/nanobind)
    by defalt.
  - New ABI version namespacing scheme makes 3.2 fully API, ABI, and link
    compatible with OpenImageIO 3.1.

### ABI backwards-compatibility -- NO CHANGE

Unlike previous yearly releases. OpenImageIO 3.2 is 100% backward compatible
with 3.1 releases in its API and also ABI / link compatibility. There may be
new functionality added, but any API call supported by 3.1 still exists and is
link compatible.

This means, for example, that if you are making a large appication that
currently embeds OpenImageIO 3.1 and exposes its APIs to user-written dynamic
plugins/modules (so that they can make calls to the built-in OIIO), your app
can upgrade to OpenImageIO 3.2 without losing compatibility with those plugins
-- all the link symbols that existed before continue to exist with the same
call signatures.

### New minimum dependencies and compatibility changes:
  - The deprecated **icc compiler** is no longer supported. (3.2.0.0)
  - **CMake**: Minimum 3.18 -> 3.23. [#5394](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5394) (3.2.0.3)
  - **fmt**: Minimum 7.0 -> 9.0.
  - **libjpeg**: Minimum 8 -> 9. Note that libjpeg-turbo 2.1+ still satisfies this. [#5432](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5432) (3.2.0.3)
  - **LibRaw**: Minimum 0.20.0 -> 0.21.0
  - **libtiff**: Minimum 4.0 -> 4.1. [#5414](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5414) (3.2.0.3)
  - **DCMTK** (optional, DICOM support): Minimum 3.6.1 -> 3.6.2. [#5438](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5438) (3.2.0.3)
  - **SIMD baseline**: Builds targeting x86-64 now default to an SSE4.2 instruction baseline (`USE_SIMD=sse4.2`) instead of inheriting the compiler default (often plain SSE2), so OIIO's SSE4 fast paths are used out of the box. Every x86-64 CPU since 2008 has SSE4.2. Use `USE_SIMD=0` to disable SIMD or `USE_SIMD=sse2` for the old behavior. `USE_SIMD` is also now architecture-aware, so x86 tokens no longer leak into ARM builds. [#5411](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5411) (3.2.0.3)
  - **Python bindings**: The default binding backend is now nanobind rather than pybind11; configure with `-DOIIO_PYTHON_BINDINGS_BACKEND=pybind11` to keep the old backend. [#5430](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5430) (3.2.0.3)

### ⛰️  New features and public API changes:
* *New image file format support:*
  - *jpeg*: Support writing Ultra HDR images (previously only reading was supported). [#5335](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5335) (by @mugulmd / Loïc Vital)
  - *openexr*: Add support for the `lj2k` (lossy, JPEG2000-based) and `zstd` OpenEXR compression modes, when OIIO is built with OpenEXR 3.5 or later. [#5495](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5495) (by @QuantaDude / Abhirup Bhattacharyya) (3.2.0.5) [#5520](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5520) (3.2.1.0)
* *oiiotool new features and major improvements*:
  - `--flipdiff` computes the FLIP perceptual difference between two images,
    prints statistics, and leaves the error map on the image stack for further
    processing or saving. [#5154](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5154) [#5171](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5171) (by @lgritz / Larry Gritz) (3.2.0.1)
  - `--nchannels` specifies the number of output channels, for parity with maketx. [#5198](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5198) (by @grdanny / Danny Greenstein) (3.2.0.3, 3.1.14.0)
  - oiiotool commands taking offsets or geometry arguments now accept commas as alternative separators (e.g., `X,Y` or `WxH,X,Y` in addition to the X11-style `+X+Y` form). This affects `--create`, `--crop`, `--cut`, `--fit`, `--fullsize`, `--origin`, `--originoffset`, `--paste`, `--pattern`, `--printstats`, `--resize`. [#5209](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5209) (3.2.0.3, 3.1.14.0)
  - `oiiotool --decorrstretch` applies a decorrelation stretch (see the explanation of `IBA::decorr_stretch()`). [#5478](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5478) (3.2.0.5) (@lgritz / Larry Gritz)
  - `--experimental` enables opt-in trial features not yet part of the stable API, signaling that such behaviors may change between releases. [#5147](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5147) (3.2.0.1, 3.1.13.0)
  - Expressions gain a string-formatting operator: `format('{}...', val, ...)` applies standard `std::format`/Python-style replacement fields (e.g. `{}`, `{:+}`, `{:04d}`, `{:.2f}`) to the values that follow, so e.g. `format('{:+}{:+}', 3, -4)` returns `"+3-4"`. [#5481](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5481) (by @nafisab / Nafisa Baker) [#5486](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5486) (3.2.0.5)
* *Command line utilities*:
  - *iv*: Flip, rotate and save image [#5003](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5003) (by @vangeliq / Valery Angelique) (3.2.0.0, 3.1.11.0)
  - *iv*: Image wipe compare, to interactively reveal one image over another. Use the `w` hotkey! [#5480](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5480) (by @nshelton / Nick Shelton) (3.2.0.5)
  - *iv*: Tolerate partially-written EXR files -- display, with a note about missing data on the status line. `iv --missing-pixels {tolerate,strict}` selects the behavior from the command line. [#5463](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5463) (by @linsen458-spec / Ethan Lin) (3.2.0.5)
  - *iv*: "Save window" now saves only the visible region instead of the whole image. [#5479](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5479) (by @orelsin / Aurele Boquet) (3.2.0.5)
  - *iconvert*: Allow `-o outfile` for output file designation, for parity with oiiotool syntax. [#5173](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5173) (3.2.0.3, 3.1.14.0)
* *ImageBuf/ImageBufAlgo*:
  - `ImageBufAlgo::FLIP_diff()` computes the FLIP (perceptual Image
    difference Predictor) metric between two LDR or HDR images. The result is
    a single-channel float image with per-pixel FLIP error in [0,1]. A
    `FLIPResults` struct returns mean error, max error, and location. The
    optional `colormap` kwarg applies a false-color map to the result.
    `FLIP_ppd()` helper computes pixels-per-degree for a given display setup.
    Python bindings and `oiiotool --flipdiff` are also provided.
    [#5154](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5154) [#5171](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5171) [#5331](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5331) (3.2.0.1)
  - `ImageBuf::localpixels_as_[writable_]byte_image_span` [#5011](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5011) (3.2.0.0, 3.1.10.0)
  - `IBA::decorr_stretch()` applies a decorrelation stretch, which exaggerates subtle color variation in images whose channels are highly correlated (hazy aerial photographs, rock faces, faded pigments), with optional percentile-based contrast stretch and a choice of covariance or correlation matrix mode. [#5478](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5478) (3.2.0.5) (@lgritz / Larry Gritz)
* *ImageCache/TextureSystem*:
  - *texture*: Experimental GPU texture system prototype, implemented as a standalone testsuite executable that doesn't modify the core library. It validates a proposed host/device architecture end to end -- request-driven texture lookup, residency updates, retry flow, filtering, and output generation -- to inform eventual promotion of pieces into library code. See `README.md`/`SPEC.md` in the testsuite entry for design details. [#5228](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5228) (by @aconty / Alejandro Conty) (3.2.0.3, 3.1.16.0)
* New global attribute queries via OIIO::getattribute():
  - `limits:resolution` (default: 1048576) caps the maximum number of pixels along any single image dimension. `ImageInput::check_open` rejects files exceeding it. This complements `limits:imagesize_MB` to catch corrupt headers that are tiny in one dimension but absurdly large in another, which can defeat the total-pixel-memory check. [#5297](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5297) (3.2.0.3, 3.1.16.0)
* Miscellaneous API changes:
  - *api*: Versioned namespace to preserve ABI compatibility between minor releases [#4869](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4869) (3.2.0.0)
  - *ColorConfig*: New `isData()` API method to query if a color space is a data space; fix Python `isColorSpaceLinear()`. [#5191](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5191) (3.2.0.3, 3.1.14.0)
  - *api*: `ImageSpec::size_t_safe()` and `ImageSpec::valid_tile_range()` are now annotated `OIIO_NODISCARD` to warn callers not to ignore their return values. [#5218](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5218) (by @zoomhunter2010 / Hunter) (3.2.0.3)
  - *deepdata*: Widen `merge_deep_pixels()`'s srcpixel parameter to `int64_t`, change its return type, and add `OIIO_NODISCARD_ERROR`. [#5252](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5252) [#5253](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5253) (by @luna-y-kim / Luna Kim) (3.2.0.3, 3.1.15.0)
  - *python*: Add [nanobind](https://github.com/wjakob/nanobind) python bindings and use them as the new default. [#5084](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5084) (by @soswow / Aleksandr Motsjonov) (3.2.0.1) [#5254](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5254) (by @soswow / Aleksandr Motsjonov) (3.2.0.3) [#5310](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5310) (by @soswow / Aleksandr Motsjonov) (3.2.0.3)  [#5346](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5346) [#5430](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5430) (3.2.0.3) 
* Color management improvements:
  - Fix some legacy 'Linear' color references, use CIF names exclusively [#4959](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4959) (3.2.0.0)
  - Auto convert between oiio:ColorSpace and CICP attributes in I/O [#4964](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4964) (by @brechtvl / Brecht Van Lommel) (3.0.14.0, 3.2.0.0)
  - *openexr*: Write OpenEXR colorInteropID metadata based on oiio:ColorSpace [#4967](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4967) (by @brechtvl / Brecht Van Lommel) (3.0.14.0, 3.2.0.0)
  - For OCIO built-in configs, replace the default file rules with more sensible ones that avoid spurious matches (e.g., no longer assumes all `.exr` files use ACES2065-1 primaries). [#5194](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5194) (3.2.0.3, 3.1.14.0)
  - Add `g24_rec709_scene` interop ID (from the CIF texture color space recommendation 1.1) to PNG write, TGA, and RLA for consistency with PNG read and DPX; also fix TGA/RLA writing `g22_rec709`/`g18_rec709` without the `_scene` suffix. [#5391](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5391) (by @brechtvl / Brecht Van Lommel)
  - Include inactive color spaces (e.g. the display spaces in older ACES configs bundled with OCIO 2.3) when looking up or converting to a named color space; add `ColorConfig::isColorSpaceActive()` to test activity. Inactive spaces remain hidden from `iv`'s UI. [#5387](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5387) (by @brechtvl / Brecht Van Lommel)
  - `srgb_rec709_display` is now a built-in color space alongside `srgb_rec709_scene`, so ite's available even with an OCIO config that doesn't define it; the built-in `sRGB` name remains an alias of `srgb_rec709_scene`. [#5396](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5396) (by @brechtvl / Brecht Van Lommel)
  - Refactor color-space metadata writing to share logic across formats: new `ImageSpec` helpers `is_colorspace_srgb()`, `get_colorspace_rec709_gamma()`, `get_colorspace_icc_profile()`, and `get_colorspace_cicp()` replace logic each writer previously open-coded, and writing gamma metadata from an interop ID now works for display interop IDs too, not just scene ones. [#5390](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5390) (by @brechtvl / Brecht Van Lommel) (3.2.0.3)
  - Make color interop IDs work with older OpenColorIO ACES configs by adding legacy aliases matching those in the OCIO ACES configs back to 1.0.0; previously only OCIO 2.5+ builds would correctly write color metadata in cases such as `oiiotool --ociodisplay` to an HDR or wide-gamut display space. [#4971](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4971) (by @brechtvl / Brecht Van Lommel) (3.2.0.3)
* Improved thubnail support:
  - *oiiotool*: `--thumbnail-get` (and `-i:get_thumbnail=1`) and `--thumbnail-set` commands to extract and attach embedded thumbnails (for those formats that support them). [#5236](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5236) (by @jinhgkim / Jinnie Kim) (3.2.0.3, 3.1.16.0)
  - *openexr*: Read support for the OpenEXR `preview` attribute (thumbnail) per subimage, exposing a latent `ImageRec` bug since EXR was the first multi-subimage format to support thumbnails. [#5374](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5374) (by @jinhgkim / Jinnie Kim)

### 🚀  Performance improvements
  - *perf*: `ImageBufAlgo::resample` and `oiiotool --resample` improvements to speed up 20x or more [#4993](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4993) (3.2.0.0, 3.1.10.0)
  - *perf*: Reduce redundant file re-opening attempts when a file fails to open. [#5267](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5267) (3.2.0.3)
  - *perf*: `ImageBufAlgo::resample()` and `oiiotool --resample` precompute the destination-to-source pixel mapping into per-axis tables instead of recomputing it per pixel, roughly 2-3x faster for the common in-memory cases (nearest and bilinear). Also fixes nearest-mode resample incorrectly routing through the always-bilinear Highway path. [#5395](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5395) [#5393](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5393) (by @wingfiring / Jackson Sun) (3.2.0.3)
  - *perf*: On ARM, speed up some SIMD operations. [#5412](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5412) (3.2.0.3, 3.1.17.0)

### 🐛  Fixes and feature enhancements
  - *deepdata*: Correct the Zback channel in `sort()`; change int pixel to `int64_t`. [#5241](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5241) (by @luna-y-kim / Luna Kim) (3.2.0.3, 3.1.15.0)
  - *iinfo*: Better error handling and propagation, especially from `--hash`; fix return code when a file could not be read [#5168](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5168) (3.2.0.1, 3.1.13.0)
  - *ImageBuf*: Fix set_pixels bug, didn't consider roi = All [#4949](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4949) (3.2.0.1)
  - *ImageBuf*: Copy ctor of an ImageCache-backed ImageBuf zeroed the bufspan strides. [#5244](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5244) (3.2.0.3, 3.1.15.0)
  - *ImageBuf*: Fix a crash/abort when an error message format string was passed too few arguments. [#5343](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5343) (3.2.0.3, 3.1.17.0)
  - *ImageBuf*: Fix a data race that could corrupt multithreaded reads: `m_pixels_valid` (and `m_spec_valid`) were set true as soon as the buffer/spec were allocated, before being fully populated, so a lock-free reader on another thread could observe the flag true and read stale or empty data. The flags (and `m_pixels_read`) are now set only once their data is fully populated, and made atomic so lock-free readers get a proper memory barrier. [#5325](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5325) (3.2.0.3, 3.1.16.0)
  - *ImageBuf*: Remove redundant and dead code found while investigating an `IBA::reorient()` bug: a stray flag reset that immediately undid `m_badfile = true`, a redundant `validate_spec()` call in `orientation()` (already called by `spec()`), and an unreachable condition in `copy()`. [#5353](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5353) (by @luna-y-kim / Luna Kim) (3.2.0.3)
  - *ImageBufAlgo*: `compare_Yee()` accessed the wrong channel [#4976](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4976) (by @pmady / Pavan Madduri) (3.2.0.0)
  - *ImageBufAlgo*: Handle offset data windows in `fillholes_pushpull()` [#5105](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5105) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *ImageBufAlgo*: Detect `ImageBuf::ConstIterator` read errors in the orientation functions (flip, flop, rotate90/180/270, transpose), previously silently ignored. [#5355](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5355) (by @luna-y-kim / Luna Kim) (3.2.0.3, 3.1.17.0)
  - *ImageBufAlgo*: `reorient()` had orientations 5 and 7 swapped (transverse and transpose). [#5350](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5350) (by @luna-y-kim / Luna Kim)
  - *ImageBufAlgo*: `ImageBufAlgo::make_texture()` now honors "maketx:threads" hint [#5014](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5014) (3.2.0.0, 3.1.10.0)
  - *ImageInput*: check_open fixes and new checks [#5087](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5087) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *ImageInput*: Guarantee that a plugin left in a fresh, never-opened state (as if `close()` were called) when `open()` fails, clarifying and enforcing a previously ambiguous contract. [#5398](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5398)
  - *ImageInput/ImageOutput*: Fix a subtle per-instance error-message leak. [#5276](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5276) (3.2.0.3)
  - *ImageInput*: Ignore invalid RowsPerStrip chunking. [#5300](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5300) (by @br0nzu / Dongju Lee) (3.2.0.3)
  - *ImageInput*: Consolidate the decompression-bomb guard (previously TIFF-specific) into `ImageInput::check_compression_ratio()` so it can be reused uniformly by other format readers. [#5328](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5328) (3.2.0.3, 3.1.16.0)
  - *ImageInput*: Apply `check_open()` and `check_compression_ratio()` consistently across the format readers that previously lacked them (cineon, dds, dpx, fits, gif, hdr, heif, ico, iff, jpeg, null, openexr, png, pnm, rla, sgi, softimage, webp, zfile), so a small malformed file can't drive a large pixel allocation before any pixel data is read; also add a `check_open()` validity test for non-negative, non-oversized tile sizes, and a batch of new decompression-bomb/extent regression tests and fuzz corpora. [#5342](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5342) (3.2.0.3, 3.1.17.0)
  - *ImageInput*: Fix: Across all readers, care that a rejected subimage doesn't leave the reader in an internally inconsistent state. [#5470](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5470) (3.2.0.5)
  - *ImageOutput*: Don't write `thumbnail_*` metadata to formats that can't hold a thumbnail; `iconvert` was leaking these attributes from a thumbnail-capable source into the output spec even when the destination format doesn't support thumbnails (`oiiotool` already stripped them). The stripping now lives in `ImageOutput::check_open()`. [#5357](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5357) (by @jinhgkim / Jinnie Kim) (3.2.0.3, 3.1.17.0)
  - *ImageSpec*: `ImageSpec::default_channel_names()` now validates `nchannels` before the `reserve()`-driven allocation it performs. [#5368](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5368) (3.2.0.3, 3.1.17.0)
  - *ImageSpec*: metadata_val improved safety [#5096](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5096) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *ImageSpec*: `get_string_attribute()` now correctly converts non-string attributes to string (previously it only found attributes already stored as strings) [#5161](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5161) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *oiiotool*: `--buildinfo` misreported platform on MSVS [#5027](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5027) (3.2.0.0, 3.1.11.0)
  - *oiiotool*: Fix expression BOTTOM when there are exactly two images [#5046](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5046) (3.2.0.0, 3.1.11.0)
  - *oiiotool*: `-d SUBIMAGENAME.*` didn't work properly [#5048](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5048) (3.2.0.0, 3.1.11.0)
  - *oiiotool*: Make sure `oiiotool --compression` does expression substitution [#5055](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5055) (3.2.0.0, 3.1.11.0)
  - *oiiotool*: Better type understanding with `-i:ch=` and other related cleanup [#5056](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5056) (3.2.0.1, 3.1.12.0)
  - *oiiotool*: Be more cautious about implicit promotion to float when `--autocc` is used alongside explicit color space names. [#5192](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5192) (3.2.0.3, 3.1.14.0)
  - *oiiotool*: Don't dereference the `ImageSpec` of a failed read. [#5377](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5377) (3.2.0.3, 3.1.17.0)
  - *oiiotool*: A failed read (no reader could open the file) reported a generic "file not found" even when the format reader had a more specific error; now surfaces the reader's actual message, matching what `iinfo` already reported. [#5380](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5380) (3.2.0.3, 3.1.17.0)
  - *oiiotool*: Minor safety fix: don't pass a plain string through `Strutil::format()`. [#5401](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5401) (3.2.0.3, 3.1.17.0)
  - *idiff*: Fail on pixel read errors instead of silently comparing garbage. [#5503](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5503) (3.2.0.5)
  - *texture*: Fix texture overblur with st-blur parameters [#5071](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5071) [#5080](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5080) (by @lecocqp / Pascal Lecocq) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *exif*: Support EXIF 3.0 tags (for all formats) [#4961](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4961) (3.2.0.1)
  - *exif*: Beef up corrupted Exif block error detection: used for the JPEG, PNG, WebP, and Heif readers, not just silently skipped. [#5322](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5322) (3.2.0.3, 3.1.16.0) [#5399](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5399) (3.2.0.3, 3.1.17.0)
  - *icc*: Audit of the shared ICC-profile decoder (used by jpeg, png, tiff, webp, jpeg2000, psd): fix out-of-bounds pointer formation from file-controlled offsets (check the range in 64-bit first, then form the pointer), and replace every misaligned scalar field load with `memcpy`. [#5417](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5417) (3.2.0.3, 3.1.17.0)
  - *xmp*: Correctly parse XMP with self-closing `<rdf:Description ... />` elements (previously only `</rdf:Description>` end tags were recognized) [#5106](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5106) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *xmp*: Audit of XMP decode/encode (input is file-controlled via jpeg, png, tiff, psd, heif): cap decode recursion depth at 64, budget the attribute count and total payload size to stop a crafted file burning CPU/memory, and escape encoder output so an attribute value from an untrusted file cannot forge XML. [#5405](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5405) (3.2.0.3, 3.1.17.0)
  - *xmp*: Fix `encode_xmp()` for aliased metadata names such as `IPTC:Rating` / `xmp:Rating`, which were silently dropped from the XMP write path. [#5108](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5108) (by @Qi-fly) (3.2.0.2, 3.1.17.0)
  - *bmp*: Detect corrupt files where palette doesn't match bpp [#5030](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5030) (3.2.0.0, 3.1.11.0)
  - *bmp*: Use check_open to guard against corrupt resolutions [#5086](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5086) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *bmp*: Correctly handle the combination of greyscale + RLE compression [#5163](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5163) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *bmp*: Validate scanline file position before reading, to catch corrupt files. [#5274](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5274) (3.2.0.3)
  - *bmp*: `check_compression_ratio()` rejects a tiny file with implausibly high resolutions; negate the height field in 64-bit to avoid signed-overflow UB when the attacker-controlled height is `INT32_MIN`. [#5371](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5371) (3.2.0.3, 3.1.17.0)
  - *cineon*: More robust to invalid numbers of channels and bit depths; also fixes a channel-naming counter bug and a memory leak in `init()`. CVE-2026-59181 [#5250](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5250) (3.2.0.3, 3.1.15.0, 3.0.20.0)
  - *cineon*: Validate bit depth against libcineon's supported set. [#5283](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5283) (3.2.0.3)
  - *dds*: Corruption protection: validate resolution and guard against integer overflow [#5131](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5131) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *dds*: Reject corrupt bytes-per-pixel values before they force a huge allocation. [#5286](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5286) (3.2.0.3)
  - *dds*: Clamp pixel memcpy to `sizeof(uint32_t)` to prevent a stack overflow. [#5287](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5287) (3.2.0.3)
  - *dds*: Check the return values of `readimg_scanlines()`/`readimg_tiles()`, previously ignored, so a failed or short decode is no longer copied out of the buffer as if it had succeeded. [#5402](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5402)
  - *dicom*: Enforce reasonable resolution limits to guard against corrupt files. [#5167](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5167) (3.2.0.3, 3.1.14.0, 3.0.19.0)
  - *dicom*: Null-check `DicomImage::getInterData()`/`getOutputData()`, which can return null when a corrupt frame fails to decode. [#5364](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5364)
  - *dpx*: Detect corrupt userbuf size with an overflow guard. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-47p9-qfhp-hh3p) [#5271](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5271) (3.2.0.3)
  - *dpx*: Fix a heap overflow in the 1-channel 10-bit filled scanline swap when less than a full group of 3 packed samples remained in bounds. [#5298](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5298) (3.2.0.3, 3.1.16.0)
  - *dpx*: Don't add userdata that failed to read to the metadata. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-47p9-qfhp-hh3p) [#5467](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5467) (3.2.0.5)
  - *dpx*: Ignore end-of-line padding when writing. [#5472](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5472) (3.2.0.5)
  - *ffmpeg*: 10 bit video had wrong green channel [#4935](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4935) (by @brechtvl / Brecht Van Lommel) (3.2.0.0, 3.1.7.0)
  - *ffmpeg*: Align swscale output buffers. [#5301](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5301) (by @br0nzu / Dongju Lee) (3.2.0.3)
  - *ffmpeg*: Fixes: grayscale movies read past the end of the scanline buffer (nchannels left at 3 for a 1-plane gray frame), which also makes 16-bit gray files readable for the first time; refuse a mid-stream frame whose size or pixel format differs from the `ImageSpec`; add `check_open()`/`check_compression_ratio()` at open so a tiny file can't declare a gigabyte frame; and stop feeding an uninitialized `AVPacket` to `av_read_frame()` and looping forever on a bad stream. [#5406](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5406) (3.2.0.3, 3.1.17.0)
  - *fits*: Fix recursion stack overflow from too many header blocks on corrupt files; convert to an iterative loop with a safety limit. CVE-2026-59156 [#5248](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5248) (3.2.0.3, 3.1.15.0, 3.0.20.0)
  - *fits*: Reject a NAXIS value outside the FITS-permitted 0-999 range before using it to size internal arrays, and fail cleanly on an unsupported BITPIX rather than proceeding with a zero-sized pixel type. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-fr5c-w867-xhj7) [#5370](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5370) (3.2.0.3, 3.1.17.0)
  - *fits*: Fix the guessed layout for 3D color images: FITS has no formal notion of color channels, and OIIO's assumption (NAXIS1 = nchannels, interleaved) doesn't match any real-world FITS software; switch to the universal convention (NAXIS3 = nchannels, one full-resolution plane per channel). [#5385](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5385)
  - *fits*: Avoid an out-of-range float-to-int conversion (UB) when storing a header value that doesn't fit in an `int`. [#5497](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5497) (3.2.0.5)
  - *gif*: Preserve RGB values of transparent-indexed pixels (previously only alpha was set, zeroing the RGB channels). [#5188](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5188) (by @adskWangl / Lumina Wang) (3.2.0.3, 3.1.14.0)
  - *gif*: Handle empty error string from gif_lib. [#5269](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5269) (3.2.0.3)
  - *gif*: Hardening against corruptions: bad resolutions and integer overflow [#5257](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5257) (3.2.0.3), int32 overflow in palette-split pixel-count math.[#5292](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5292) (3.2.0.3), canvas index overflow. [#5299](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5299) (by @br0nzu / Dongju Lee) (3.2.0.3), graphics-control extension block that declares fewer than the 4 bytes a well-formed block carries. [#5366](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5366) (3.2.0.3, 3.1.17.0)
  - *hdr*: Hardening: tolerate CR characters in the ASCII header.[#5261](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5261) (3.2.0.3, 3.1.15.0), validate resolution to detect corrupted files [#5256](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5256) (3.2.0.3).
  - *hdr*: Resolve a format-detection conflict between the HDR and RAW readers for `.hdr` files: the rare Hasselblad raw extension collides with Radiance HDR, and with `EMBEDPLUGINS=0` giving the raw reader first crack at `.hdr` files, older libraw versions would crash trying to open a Radiance file. Remove the rarely-used `.hdr` extension from the RAW reader's extension list; the HDR reader tries first and fails safely, then the raw reader still gets a chance via `try_all_readers`. [#5339](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5339) (3.2.0.3, 3.1.16.0)
  - *heif*: Add IOProxy support for both input and output [#5017](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5017) (by @brechtvl / Brecht Van Lommel) (3.2.0.0, 3.1.10.0)
  - *heif*: Fix: Could not output AVIF when libheif has no HEVC support [#5013](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5013) (by @brechtvl / Brecht Van Lommel) (3.2.0.0, 3.1.10.0)
  - *heif*: Fix error saving multiple images with different bit depths [#5018](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5018) (by @brechtvl / Brecht Van Lommel) (3.2.0.0, 3.1.10.0)
  - *heif*: Monochrome channel read and write support, fix crash [#5043](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5043) (by @brechtvl / Brecht Van Lommel) (3.2.0.0, 3.1.11.0)
  - *heif*: Fix invalid read writing 8-bit images with dimensions not a multiple of 64 [#5095](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5095) (by @brechtvl / Brecht Van Lommel) (3.2.0.1, 3.1.12.0)
  - *heif*: Fix incorrect tracking of current subimage (the `current_subimage()` method was never properly overridden, always returning 0) [#5166](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5166) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *heif*: Fix: Raw reads (`oiio:reorient=0`) of `irot`-rotated files (e.g. iPhone HEIC photos) read past the end of the decoded plane. [#5448](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5448) (by @TomRoyls) (3.2.0.4)
  - *ico*: Various validity checks and error handling for corruptions [#5088](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5088) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *ico*: Better error checking for PNG-in-ICO files. [#5264](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5264) (3.2.0.3)
  - *ico,png*: Avoid leaking an error string across a `png_chunk_error` longjmp. [#5289](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5289) (3.2.0.3)
  - *iff*: Handle non-zero origin, protect against buffer overflows [#4925](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4925) (3.2.0.0, 3.1.7.0)
  - *iff*: Fix allocation bug when reading 16 bit RGBA + float z (buffer size didn't account for the z channel). CVE-2026-59956 [#5251](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5251) (3.2.0.3, 3.1.15.0, 3.0.20.0)
  - *iff*: Detect corrupt chunk sizes, flags, and channel configurations. [#5268](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5268) (3.2.0.3)
  - *iff*: Reject implausible image dimensions [#5284](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5284) (3.2.0.3), [#5285](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5285) (3.2.0.3)
  - *iff*: Guard nonsensical ZBUF chunk size. [#5458](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5458) (3.2.0.4)
  - *iff*: Zero-fill the tile staging buffer before decode, so a corrupt file missing some tiles no longer reveals stale heap data instead of failing cleanly. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-m5hv-364x-vg4j) [#5466](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5466) (3.2.0.5)
  - *jpeg*: Fix wrong pointers/crashing when decoding CMYK jpeg files [#4963](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4963) (3.2.0.0)
  - *jpeg*: Improved safety and error reporting for jpeg and iptc [#5081](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5081) (3.2.0.1, 3.1.12.0)
  - *jpeg*: More correctly handle bounds checks for malformed APP1 Exif and APP2 ICC metadata markers. [#5174](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5174) (by @ssh4net / Vlad Erium) (3.2.0.3, 3.1.14.0)
  - *jpeg*: Be more flexible with corrupt IPTC blocks; use `"imageinput:strict"` mode to control whether a bad IPTC block is skipped silently or fails the whole file [#5140](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5140) (3.2.0.1, 3.1.13.0)
  - *jpeg*: Move `check_open()`/`check_compression_ratio()` to run before `jpeg_start_decompress()`/`jpeg_read_coefficients()`, which is too late to catch a decompression bomb for progressive JPEGs. [#5376](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5376) (3.2.0.3, 3.1.17.0)
  - *jpeg*: Add thumbnail read support (`get_thumbnail()`) to the JPEG reader. [#5333](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5333) (by @antond-weta / Anton Dukhovnikov) (3.2.0.3)
  - *jpeg*: Fixes for various embedded thumbnail corruptions. [#5455](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5455) (3.2.0.5)
  - *jpeg2000*: Type warning in assertion in jpeg2000output.cpp [#4952](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4952) (3.2.0.1)
  - *jpeg2000*: Guard against integer overflow in buffer size computation [#5143](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5143) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *jpeg2000*: Reject corrupt component geometry and subsampling. [#5270](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5270) [#5327](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5327) (3.2.0.3, 3.1.16.0)
  - *jpeg2000*: Decompression-bomb and error-handling guards for the HTJ2K reader. [#5407](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5407) (3.2.0.3)
  - *jpeg2000*: Re-enable ICC-profile writing (disabled since #1452 over an OpenJPEG assertion, fixed upstream in OpenJPEG 2.5.4); the write path is compiled only when building against OpenJPEG >= 2.5.4. [#5419](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5419) (by @luna-y-kim / Luna Kim) (3.2.0.3)
  - *jpeg2000*: Fix a stack-use-after-return in OpenJPH's process-global error handler. [#5461](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5461) (3.2.0.5)
  - *jpeg-xl*: Correctly set Quality for JPEG XL [#4933](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4933) (3.2.0.0, 3.1.7.0)
  - *jpeg-xl*: Add the ability to read and write ICC profiles [#4905](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4905) (by @shanesmith-dwa / Shane Smith) (3.2.0.0), and CICP [#4968](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4968) (by @brechtvl / Brecht Van Lommel) (3.2.0.0, 3.1.9.0) [#5054](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5054) (by @shanesmith-dwa / Shane Smith) (3.2.0.0, 3.1.11.0)
  - *jpeg-xl*: Enforce format resolution and memory limits for better detection of corrupt or invalid files. [#5202](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5202) (by @hkgulka / Hannah Gulka) (3.2.0.3, 3.1.14.0) [#5203](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5203) (by @maxwelliverson / Maxwell Iverson) (3.2.0.3, 3.1.14.0, 3.0.19.0) [#5305](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5305) (3.2.0.3)
  - *jpeg-xl*: Overflow protection for various operations, better eror detection [#5378](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5378) (3.2.0.3, 3.1.17.0)
  - *openexr*: Support for idManifest and deepImageState (experimental) [#4877](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4877) (3.2.0.0, 3.1.7.0)
  - *openexr*: ACES Container hint for exr outputs [#4907](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4907) (by @Glowies / Oktay Comu) (3.2.0.0, 3.1.7.0)
  - *openexr*: Write OpenEXR colorInteropID metadata based on oiio:ColorSpace [#4967](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4967) (by @brechtvl / Brecht Van Lommel) (3.0.14.0, 3.2.0.0)
  - *openexr*: Improve attribute translation rules [#4946](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4946) (3.2.0.0)
  - *openexr*: ACES container writes colorInteropId instead of colorInteropID [#4966](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4966) (by @brechtvl / Brecht Van Lommel) (3.2.0.0)
  - *openexr*: Add `check_open` to `exrinput_c`. [#5280](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5280) (3.2.0.3)
  - *openexr*: Fix an out-of-bounds write when reading partial edge tiles of a tiled EXR whose dimensions aren't a multiple of the tile size. CVE-2026-63422 [#5295](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5295) (3.2.0.3, 3.1.16.0, 3.0.21.0)
  - *openexr*: Fix writing an image whose channels have differing native integer depths. [#5340](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5340) (3.2.0.3, 3.1.17.0)
  - *openexr*: Cache compressed chunks internally to avoid a performance regression in the OpenEXR library. [#5435](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5435) (3.2.0.4)
  - *openexr*: On read, a multi-part file's part with no `colorInteropID` inherits it from the first part, per the CIF recommendation. On write, an optional `openexr:ColorInteropIDPolicy=strict` on the first subimage errors out if later parts disagree with the first (rather than silently accepting a non-conforming file). [#5422](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5422) (by @brechtvl / Brecht Van Lommel) (3.2.0.5)
  - *openvdb*: Audit fixes: add a `check_open()` extent check from the grid bbox metadata, move dense-window math to 64-bit, null-check `gridPtrCast<>` and `readGrid()`, guard the OpenVDB tree walk and clamp exception-message text built from file data, and reset reader state on open failure and re-open. [#5416](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5416) (3.2.0.3)
  - *png*: We were not correctly suppressing hint metadata [#4983](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4983) (3.2.0.0)
  - *pnm*: Prevent reader from loading or allocating memory for arbitrarily large non-image files. [#5203](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5203) (by @maxwelliverson / Maxwell Iverson) (3.2.0.3, 3.1.14.0, 3.0.19.0)
  - *pnm*: Use 64-bit scanline math to avoid an integer overflow; hoist an invariant bytes-per-scanline computation out of the read loop. [#5344](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5344) (3.2.0.3, 3.1.17.0)
  - *pnm*: Fix PFM row scrambling when `write_image()` splits a tall float image into multiple `write_scanlines()` chunks. [#5492](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5492) (by @linsen458-spec / Ethan Lin) (3.2.0.5)
  - *psd*: Fixes against corrupt files with better validation [#5089](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5089) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *psd*: Fix indexed transparency. [#5177](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5177) (by @ssh4net / Vlad Erium) (3.2.0.3, 3.1.14.0)
  - *psd*: Validate `color_mode` before the RawColor early return. [#5282](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5282) (3.2.0.3)
  - *psd*: Guard row interleave bounds on corrupt data, failing gracefully with an error instead of risking out-of-bounds access when interleaving scanlines from malformed files. CVE-2026-63420 [#5307](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5307) (3.2.0.3, 3.1.16.0, 3.0.21.0)
  - *psd*: Hardening / corrupt image handling: Detect implausibly large ICC, Exif, and XMP blocks before allocating. [#5288](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5288) (3.2.0.3), corruptions of layer resolutions and EOF in strings. [#5259](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5259) (3.2.0.3), avoid signed overflow computing layer/mask extents [#5306](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5306) (3.2.0.3, 3.1.16.0), check reasonable resolution limits and plausible compression ratio [#5348](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5348) (3.2.0.3, 3.1.17.0).
  - *psd*: Bounds-check thumbnail, color data, and layer channel lengths to protect against corrupted files. [#5457](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5457) (3.2.0.5)
  - *ptex*: More comprehensive and faster `valid_file()` and header validation. [#5265](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5265) (3.2.0.3, 3.1.16.0)
  - *ptex*: Null-check `PtexTexture::getData()`/`PtexFaceData::getTile()`, which can return null when the reader hits an error. [#5365](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5365) (3.2.0.3, 3.1.17.0)
  - *python*: Avoid raising an exception when decoding non-UTF-8 data from a string attribute. [#5485](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5485) (by @nrusch / Nathan Rusch) (3.2.0.5)
  - *raw*: Apply the LibRaw memory cap before unpack to prevent OOM. [#5275](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5275) (3.2.0.3)
  - *raw*: Reject decompression-bomb / corrupt headers before unpack. [#5312](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5312) (3.2.0.3, 3.1.16.0)
  - *raw*: Pass a new `raw:bad_pixels` hint (a filename of bad-pixel data) through to LibRaw. [#5323](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5323) (by @antond-weta / Anton Dukhovnikov) (3.2.0.3, 3.1.16.0)
  - *raw*: Fixes to the undebayered (`raw:Demosaic=none`) path: flip codes 1/2/4/7 fell through the mapping and returned the caller's buffer uninitialized (a heap disclosure), flip 3 disagreed with the debayered path, `raw_image` was indexed from header geometry in 32-bit; the flip mapping is now bitwise and the index is 64-bit and bounded against LibRaw's actual allocation. Also handle `raw_bps` of 0 (some Phase One headers) defeating the bomb guard. [#5415](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5415) (3.2.0.3, 3.1.17.0)
  - *raw*: Fixes and improvements to thumbnail functionality in the raw reader, including new `raw:thumbnail_index` and `raw:thumbnail_sort` hints to select a specific thumbnail when a file has more than one. [#5334](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5334) (by @antond-weta / Anton Dukhovnikov) (3.2.0.3, 3.1.17.0)
  - *raw*: Allow vector types in multi-value hints: white-balance multipliers can now be given as a single `float4` in addition to four floats, and cropbox/greybox as `int2` box in addition to four ints. [#5386](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5386) (by @antond-weta / Anton Dukhovnikov) (3.2.0.3, 3.1.17.0)
  - *raw*: Fix incorrectly positioned crop when the image is rotated. [#5424](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5424) (by @antond-weta / Anton Dukhovnikov) (3.2.0.4)
  - *rla*: Lots of additional validity checking and safety [#5094](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5094) (3.2.0.1, 3.1.12.0, 3.0.17.0), [#5153](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5153), [#5172](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5172) (3.2.0.1, 3.1.13.0, 3.0.18.0), [#5337](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5337) [#5258](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5258) (3.2.0.3, 3.1.16.0)
  - *rla*: RLA subimages are concatenated via each header's `NextOffset`; nothing previously required it to advance, so a file pointing it at itself or backwards supplied subimages endlessly. Require `NextOffset` to point past the current header. [#5403](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5403) (3.2.0.3, 3.1.17.0)
  - *sgi*: Implement RLE encoding support for output [#4990](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4990) (by @jessey-git / Jesse Yurkovich) (3.2.0.0)
  - *sgi*: Better detection of corrupt RLE info that could overflow [#5141](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5141) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *sgi*: Size RLE offset tables by spec dimensions to prevent out-of-bounds access on corrupt headers. [#5279](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5279) (3.2.0.3)
  - *sgi*: Prevent an oversized-allocation crash from a bogus RLE length/offset table. [#5303](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5303) (3.2.0.3)
  - *sgi*: Deal with corrupt 16-bit RLE runs that have odd byte counts. [#5321](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5321) (3.2.0.3, 3.1.16.0)
  - *softimage*: Multiple hardening fixes against corrupted input: prevent RLE buffer overruns [#5142](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5142), general hardening [#5155](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5155), fix malformed channel packets [#5156](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5156) (3.2.0.1, 3.1.13.0, 3.0.18.0), small allocation leak in RLE decoder [#5182](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5182) (3.2.0.3, 3.1.14.0).
  - *softimage*: Support channel packets with differing bit depths (e.g. 16-bit R mixed with 8-bit G in one file), which previously wrote past the end of the scanline buffer. The reader now always exposes one uniform pixel format -- the widest depth among the file's packets -- and promotes narrower channels to it on read via exact bit replication. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4h82-v2cw-7hw9) [#5309](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5309) (3.2.0.3, 3.1.16.0)
  - *targa*: Corruption protection against mis-sized palette; fix misunderstanding of non-zero palette start index [#5165](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5165) (3.2.0.1, 3.1.13.0, 3.0.18.0), reject implausible image dimensions before allocating. [#5293](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5293) (3.2.0.3)
  - *tiff*: Fix TIFF output crash for multi-count Exif metadata [#5035](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5035) (3.2.0.0, 3.1.11.0)
  - *tiff*: Correctly read TIFF EXIF fields for ExifVersion and FlashPixVersion [#5045](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5045) (3.2.0.0, 3.1.11.0)
  - *tiff*: Support for GPS metadata fields (latitude, longitude, altitude, timestamp, and related EXIF GPS fields) when using libTIFF 4.2+. [#5050](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5050) (3.2.0.1, 3.1.12.0)
  - *tiff*: The "tiff:half" hint was only applying to the first MIP level. [#5240](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5240) (3.2.0.3, 3.1.15.0)
  - *tiff*: Hardinging / various corruption detection: non-matching tag/metadata types [#5036](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5036) (3.2.0.0, 3.1.11.0), Fix buffer overrun and improve error reporting [#5082](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5082), fix wrong number of values passed to `invert_photometric` [#5083](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5083), check for invalid bit depth in palette images [#5091](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5091) (3.2.0.1, 3.1.12.0), care with missing rowsperstrip (assume whole image is one strip per spec) [#5160](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5160); guard against corrupt XMP blocks with TIFF-related tag names [#5162](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5162) (3.2.0.1, 3.1.13.0, 3.0.18.0),aAvoid use-after-scope in multithreaded scanline reads [#5294](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5294) (3.2.0.3), heap overflow when unpacking sub-8-bit contiguous CMYK samples. [#5296](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5296) (3.2.0.3), int32 overflows fixes and guard against decompression bombs [#5319](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5319) (3.2.0.3, 3.1.16.0), negative strip size [#5336](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5336) (3.2.0.3, 3.1.17.0).
  - *tiff*: Fix reader state left inconsistent when `seek_subimage()` rejects a subimage, which then caused a subsequent seek back to a valid subimage to silently keep using the rejected subimage's stale width. CVE-2026-108386 [#5468](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5468) (3.2.0.4)
  - *tiff*: Fix heap buffer overflow writes in the tiled reader for CMYK (photometric=separated) files and `planarconfig=separate`, where the tile path was unaware that `nchannels` had been dropped to 3 for CMYK->RGB conversion while the file still had 4 channels (the scanline path was fixed for this in 3.2.0.3, #5296). [#5475](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5475) (3.2.0.5)
  - *tiff*: Clamp `RowsPerChunk` to the image height and validate strip/tile field types, to reject corrupt values before they drive an oversized read. [#5496](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5496) (3.2.0.5)
  - *webp*: Allow out-of-order scanlines when writing webp [#4973](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4973) (by @pmady / Pavan Madduri) (3.2.0.0)
  - *webp*: Use correct resolution limits for WebpOutput::open [#5016](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5016) (by @jessey-git / Jesse Yurkovich) (3.2.0.0, 3.1.10.0)
  - *webp*: Fix missing oiio:UnassociatedAlpha on input [#5020](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5020) (by @brechtvl / Brecht Van Lommel) (3.2.0.0, 3.1.10.0)
  - *webp*: Fix bounds handling for WebP EXIF metadata chunks. [#5175](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5175) (by @ssh4net / Vlad Erium) (3.2.0.3, 3.1.14.0)
  - *webp*: Enforce format resolution limits for better detection of corrupt or invalid files. [#5202](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5202) (by @hkgulka / Hannah Gulka) (3.2.0.3, 3.1.14.0)
  - *webp*: `valid_file()` now checks the file header for magic words for more reliable format detection. [#5266](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5266) (3.2.0.3)
  - *zfile*: Check `gzread()`'s return value when reading the header and each scanline; a truncated or corrupt gzip file was previously processed with whatever happened to be in the buffer. [#5372](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5372) (3.2.0.3, 3.1.17.0)

### 🔧  Internals and developer goodies
  - *fix*: Several bug fixes related to internal use of image_span [#5004](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5004) (3.2.0.0, 3.1.10.0)
  - *int*: Conform certain attrib names "exif:*" to our "Exif:*" convention [#5025](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5025) (3.2.0.0)
  - *int*: Remove left over tile emulation code for various formats that really only support scanline I/O. This hasn't worked properly for a long time, so we aren't really taking away any functionality that anybody could have been using. [#5029](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5029) (by @jessey-git / Jesse Yurkovich) (3.2.0.0)
  - *dassert.h*: OIIO_CONTRACT_ASSERT and other hardening improvements [#5006](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5006) (3.2.0.0)
  - *filesystem.h*: Speedup to detect the existence of files on Windows [#4977](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4977) (by @wingfiring / JacksonSun-adsk) (3.2.0.0)
  - *filesystem.h*: Overflow-safe bounds check in `IOMemReader::pread`. [#5262](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5262) (3.2.0.3)
  - *filesystem.h*: Use 64-bit file offsets (`_fseeki64`/`_ftelli64`) on all Windows builds, including MinGW, which previously fell back to `fseeko`/`ftello` with 32-bit offsets. [#5354](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5354) (by @Maxi741cv / Mixie) (3.2.0.3, 3.1.17.0)
  - *filesystem.h*: Speedup various file system operations on Windows using native APIs. [#5199](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5199) (by @adskWangl / Lumina Wang) (3.2.0.3, 3.1.14.0)
  - *fmath.h*: Address fmath.h warning with ispow2 [#5033](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5033) (3.2.0.0)
  - *fmath.h*: Fix typo in `convert_type` default argument, `min()` should have been `max()`. [#5227](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5227) (by @luna-y-kim / Luna Kim) (3.2.0.3, 3.1.15.0)
  - *fmath.h*: `degrees()` and `radians()` are now `constexpr`. [#5151](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5151) (3.2.0.1, 3.1.13.0)
  - *fmath.h*: Fix `float_to_rational()` to work correctly for the full range of float inputs. [#5477](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5477) (3.2.0.5)
  - *platform.h*: `OIIO_NODISCARD_ERROR_ENABLE` is now always on when building OIIO itself, enforcing that all annotated return values are checked [#5145](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5145) (3.2.0.1, 3.1.13.0)
  - *platform.h*: Additional contract-safety hardening: `OIIO_NODISCARD` on fmath.h integer and float helpers [#5221](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5221) (by @luna-y-kim / Luna Kim), extra contract asserts for `span` and `string_view` [#5224](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5224). (3.2.0.3)
  - *simd.h*: Fix a NEON `vfloat4::load(values,n)` heap-buffer-overflow: the branch loaded all 4 lanes with `vld1q_f32` and then zeroed the unwanted ones, reading up to 12 bytes past the caller's buffer for `n<4`. Switch on `n` before loading, matching the (correct) SSE branch. [#5404](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5404) (3.2.0.3, 3.1.17.0)
  - *simd.h*: Fill in NEON vector paths that previously fell through to scalar code on aarch64: `exp()`/`log()` (2.5x faster), narrow-integer vector loads, `ceil`/`floor`/`round`/`ifloor`, `transpose`, `vreduce_add`, and `matrix44 * vfloat4`. [#5412](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5412) (3.2.0.3, 3.1.17.0)
  - *simd.h*: Treat Windows ARM64EC builds as ARM so the NEON code path is taken. [#5369](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5369) (by @wayne-arnold-adsk / Wayne Arnold) (3.2.0.3, 3.1.17.0)
  - *threads.h*: Annotate `spin_mutex` and `spin_rw_mutex` for ThreadSanitizer. [#5429](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5429) (by @NathanGray-ChurchillNavigation / Nathan Gray) (3.2.0.3, 3.1.17.0)
  - *typedesc.h*: New TypeURational type definition is like TypeRational, but with unsigned components. [#5036](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5036) [#5057](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5057) (3.2.0.0, 3.1.11.0)
  - *ustring.h*: Allow freeing the ustring table via `OIIO::attribute("ustring:cleanup", 1)` or env var `OIIO_USTRING_CLEANUP=1`, useful for suppressing false positives in memory leak detection tools. [#5213](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5213) (3.2.0.3, 3.1.14.0)
  - *cleanup*: Remove some old files that had no remaining use. [#5234](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5234) (3.2.0.3)
  - *cleanup*: Adopt `.clang-format-ignore` for files that shouldn't be reformatted; rename `bluenoise.inc` to `bluenoise.h`. [#5450](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5450) (3.2.0.4)
  - *int*: OpenColorIO exception-safety: catch `std::exception` rather than only `OCIO::Exception`, so an exception thrown by a system library beneath OCIO (not an `OCIO::Exception`) is still caught. [#5428](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5428) (3.2.0.3, 3.1.17.0)
  - *int*: Minor libraw-related cleanup: rename the internal thumbnail error helper to `thumb_errorfmt`, and drop obsolete reference outputs for unsupported old LibRaw versions. [#5425](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5425) (3.2.0.3)

### 🏗  Build/test/CI and platform ports
* OIIO's CMake build system and scripts:
  - *build*: Allow auto-build of just required packages by setting `OpenImageIO_BUILD_MISSING_DEPS` to `required`. [#4927](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4927) (3.2.0.0, 3.1.7.0)
  - *build*: Make dependency report more clear about what was required [#4929](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4929) (3.2.0.0, 3.1.7.0)
  - *build*: Fix HARDENING build options [#4996](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4996) (3.2.0.0)
  - *build*: Fully disable tests when their required dependencies are missing [#5005](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5005) (3.2.0.0, 3.1.10.0)
  - *build*: Raise fmt auto-build version to 12.1, handle Windows flags [#5039](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5039) (3.2.0.0, 3.1.11.0)
  - *build*: Self-builder logic fixes for deep vs shallow clones [#5034](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5034) (3.2.0.0, 3.1.11.0)
  - *build*: Remove support for deprecated Intel icc compiler [#5040](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5040) (3.2.0.0)
  - *build*: Use quote to avoid error if variable is empty [#5053](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5053) (3.2.0.0, 3.1.11.0)
  - *build*: Improve security by pinning auto-build dependencies by hash [#5076](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5076) (3.2.0.1, 3.1.12.0)
  - *build*: Include idiff in the python wheels we build [#5104](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5104) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *build*: Makefile wrapper fix to properly quote test regex [#5146](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5146) (3.2.0.1, 3.1.13.0, 3.0.18.0); minor debugging fixes to dependency_utils [#5128](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5128) (3.2.0.1, 3.1.13.0)
  - *build*: Remove `-Wno-unused-result` from gcc compile options, surfacing more potential warnings. [#5214](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5214) (by @luna-y-kim / Luna Kim) (3.2.0.3, 3.1.14.0)
  - *build*: Add support for gcc-16 [#5225](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5225) and C++26 [#5230](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5230), each tested in CI. (3.2.0.3, 3.1.15.0)
  - *build*: Option to use a compiled fmt library instead of the header-only variant. [#5231](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5231) (by @ssh4net / Vlad Erium) (3.2.0.3)
  - *build*: Suppress warnings from the fmt library when building on Mac. [#5237](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5237) (by @antond-weta / Anton Dukhovnikov) (3.2.0.3, 3.1.15.0, 3.0.20.0)
  - *build*: OpenJPH auto-build and better exception handling. [#5247](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5247) (3.2.0.3)
  - *build*: Fix certain clang varieties warning about giflib headers. [#5263](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5263) (3.2.0.3)
  - *build*: Support building for WebAssembly (wasm). [#5304](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5304) (by @nickdademo / Nick D'Ademo) (3.2.0.3)
  - *build*: FORTIFY and sanitizer/debug builds are not compatible; don't allow enabling both together. [#5318](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5318) (3.2.0.3)
  - *build*: Fix `EMBEDPLUGINS=0`, which had been broken for a long time without being caught because the CI variant meant to test it wasn't actually doing so (it tried to set it via environment variable, which didn't work until this patch). Also convert several build options from `option()` to our `set_option()`, allowing them to be overridden by environment variables of the same name, handy for CI variants. [#5272](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5272) (3.2.0.3, 3.1.16.0)
  - *cmake*: Guard against a previously auto-built static libtiff package whose exported `TIFF::tiff` target references `Deflate::Deflate` without importing or defining that target, which broke configuration. [#5313](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5313) (by @zachlewis / Zach Lewis) (3.2.0.3, 3.1.17.0)
  - *cmake*: Fix `CLANG_FORMAT_INCLUDES` targets, which had silently formatted only headers and skipped every `.cpp` file and `testsuite/` (CI wasn't affected since it runs a separate script). [#5373](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5373) (by @jinhgkim / Jinnie Kim) (3.2.0.3, 3.1.17.0)
  - *build*: Fix a Windows unity-build declaration mismatch: `exrinput.cpp`'s forward declaration lacked `OIIO_EXPORT`, which the definition in `exrinput_c.cpp` has, causing an MSVC error when the two are combined into one translation unit. [#5360](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5360) (3.2.0.3, 3.1.17.0)
  - *build*: Dependency auto-build reliability fixes: clear stale find-package cache entries before the post-build re-find so a rejected too-old system package can't leak into the build [#5410](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5410); check sub-build exit codes and save/print the real compiler output (`deps/<pkg>-build.log`) instead of failing silently much later, and fix a never-working local-dependency include path [#5423](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5423); and use `NO_FP_RANGE_CHECK` for nanobind so its strict exported config stops rejecting a valid version range [#5436](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5436). (3.2.0.3)
  - *build*: Raised the project's clang-format standard from clang-format 17 to clang-format 22 (done just before the 3.2 branch, as every few years, so main and the release family stay in sync), reformatting the code and bringing a few previously-excluded headers (`filesystem.h`, `imagebufalgo.h`, `string_view.h`, `thread.h`) under clang-format. [#5421](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5421) [#5426](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5426) (3.2.0.3)
  - *build*: Give an auto-built libtiff the WebP package that OIIO itself uses, instead of letting it silently build without WebP support. [#5447](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5447) (3.2.0.4)
  - *build*: Remove the unneeded `FindOpenEXR.cmake` module, rely entirely on OpenEXR & Imath's exported cmake configs. [#5460](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5460) (3.2.0.4)
  - *build*: Fix the installed static-OIIO config so a downstream project can configure and link against it standalone: guard `CMath::CMath` alongside the existing Deflate guard, and `find_dependency` OpenEXR, GIF, WebP, and ZLIB, plus PNG, WebP, and OpenJPEG static target fixes and missing libultrahdr symbols. [#5363](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5363) (by @zachlewis / Zach Lewis) (3.2.0.5)
  - *build*: Retry a failed dependency git clone up to 5 times with exponential backoff, to tolerate GitHub's occasional flakiness instead of failing the whole CI job. [#5488](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5488) (3.2.0.5)
* Dependency and platform support:
  - *deps*: Several minimum dependency versions were raised: CMake 3.23 (was 3.18) [#5394](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5394), fmt 9.0 (was 7.0) [#5041](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5041), libjpeg 9 (was 8; libjpeg-turbo 2.1+ still satisfies this) [#5432](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5432), libtiff 4.1 (was 4.0) [#5414](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5414), LibRaw 0.21.0 (was 0.20.0) [#5389](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5389), PugiXML 1.11 (was 1.8) [#5246](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5246), DCMTK 3.6.2 (was 3.6.1; optional, DICOM support) [#5438](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5438),  R3D SDK to 9.2.0 [#5148](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5148) (by @1div0 / Peter Kovář) (3.2.0.1, 3.1.13.0). For their security fixes, libtiff 4.5+ [#5277](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5277) and LibRaw 0.21.3+ [#5383](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5383) are recommended. (3.2.0.0-3.2.0.3)
  - *deps*: Support / testing for new dependency and toolchain versions: libraw 0.21.5 [#4988](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4988) (3.2.0.0, 3.1.9.0), Libheif 1.21, 1.22 [#4992](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4992) [#5031](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5031) (3.2.0.0, 3.1.11.0) [#5212](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5212) (3.2.0.3, 3.1.14.0, 3.1.10.0), clang 22.1 [#5067](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5067) (3.2.0.1, 3.1.12.0, 3.0.19.0)
  - *deps*: New dependency auto-build abilities added for the GIF library [#4921](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4921) (by @vangeliq / Valery Angelique) and OpenJPEG [#4911](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4911) (by @grdanny / Danny Greenstein) (3.2.0.0-3.2.0.3)
  - *deps*: Dependency auto-build default versions were raised for OpenColorIO (2.5.1) [#5022](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5022) (by @zachlewis / Zach Lewis), pystring (1.2.0) [#5235](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5235), PugiXML's vendored copy [#5246](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5246) (3.2.0.0-3.2.0.3), libuhdr to 1.5.1 and preferring a static build when found. [#5418](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5418) (3.2.0.3)
  - *deps: Support OpenCV 5 by locating it via its exported CMake config, and add a standalone header smoke test for the `imagebufalgo_opencv.h` interop, which previously had no test coverage at all. [#5326](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5326) (3.2.0.3, 3.1.16.0, 3.0.21.0)
  - *build/platforms*: Fix building on OpenBSD [#5001](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5001) (by @brad0 / Brad Smith) (3.2.0.0, 3.1.10.0)
  - *deps*: Disable LERC in libTIFF local build script [#4957](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4957) (by @lji-ilm / LI JI) (3.2.0.0, 3.1.8.0)
  - *build/deps*: Use libheif exported config if available [#5012](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5012) (3.2.0.0, 3.1.10.0)
  - *deps*: Address new pybind11 float/int auto-conversion behavior [#5058](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5058) (3.2.0.1, 3.1.12.0)
  - *build/win*: Embed manifest in OIIO executables to enable long path handling [#5066](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5066) (by @nrusch / Nathan Rusch) (3.2.0.1, 3.1.12.0)
  - *deps*: Keep Homebrew-installed packages out of local dependency child builds; previously they could leak in even when `IGNORE_HOMEBREWED_DEPS` was set for the parent build. [#5361](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5361) (by @zachlewis / Zach Lewis) (3.2.0.4)
  - *deps*: Add a local build recipe for JPEG XL (libjxl), so `OpenImageIO_BUILD_MISSING_DEPS` can auto-build it like other optional dependencies. [#5362](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5362) (by @zachlewis / Zach Lewis) (3.2.0.4)
  - *deps*: Dependency auto-build default versions were raised for OpenJPH (0.32.0) [#5484](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5484), OpenEXR (3.4.15) and Imath (3.2.3) [#5487](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5487). (3.2.0.5)
  - *deps*: Add a local auto-build recipe for zstd, and enable zstd support in the auto-built libtiff. [#5498](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5498) (3.2.0.5)
  - *deps*: Update ref output for OpenColorIO 2.6. [#5525](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5525) (3.2.1.0)
* Testing and Continuous integration (CI) systems:
  - *tests*: Image_span_test reduce benchmark load for debug and CI renders [#4951](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4951) (3.2.0.0, 3.1.8.0)
  - *tests*: Add new ref image for jpeg test [#5007](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5007) (3.2.0.0, 3.1.10.0)
  - *tests*: Adjust test comparision thresholds for Mac ARM [#5026](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5026) (3.2.0.0, 3.1.11.0)
  - *tests*: Imageinout_test: add benchmark of read and write speed vs tile size [#5037](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5037) (3.2.0.0, 3.1.11.0)
  - *tests*: New ref outputs for tiff-misc, heif no-avif, and ffmpeg 8.1 cases [#5075](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5075) [#5079](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5079) [#5099](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5099) [#5112](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5112) (3.2.0.1)
  - *test*: Improve Python test coverage. [#5260](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5260) (by @soswow / Aleksandr Motsjonov) (3.2.0.3)
  - *test*: Update the `getattribute` one-arg test for the unified Python bindings (a default type argument added by [#5254](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5254) changed the one-arg call's behavior). [#5308](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5308) (3.2.0.3)
  - *tests*: Fix brittle behavior of tests that build their own executable (e.g. cmake-consumer, imagebufalgo-opencv, openexr-partialtile) and need `find_package(OpenImageIO)`; this only worked in CI by accident via `OpenImageIO_ROOT`. [#5359](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5359)
  - *tests*: Remove some unneeded or duplicate reference output. [#5452](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5452) (3.2.0.4)
  - *tests*: `runtest.py` refactor and simplification with new features, plus easy generation of oiiotool doc examples. [#5465](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5465) (3.2.0.4)
  - *tests*: Make the oiiotool "Channel reordering and padding" doc examples live tests, so the docs and the tests can no longer drift apart. [#5464](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5464) (by @linsen458-spec / Ethan Lin) (3.2.0.5)
  - *tests*: Further `runtest.py` refactoring, aligning it with recent changes ported to the OpenShadingLanguage project's copy. [#5502](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5502) (3.2.0.5)
  - *testing*: New libFuzzer-based fuzzing infrastructure and nightly CI matrix for image format readers -- see the "Other notable new feature" entry above for details. [#5314](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5314) (3.2.0.3, 3.1.16.0) [#5338](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5338) [#5462](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5462) (3.2.0.4)
  - *ci*: Python wheel building improvements: use ccache [#4924](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4924) (by @lgritz / Larry Gritz), unbreak wheel release + other enhancements pt 1 [#4937](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4937) (by @zachlewis / Zach Lewis) (3.2.0.0, 3.1.7.0)
  - *ci*: Try python 3.13 to fix Mac breakage on CI [#4970](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4970) (3.2.0.0)
  - *ci*: Don't run non-wheel workflows when only pyproject.toml changes [#4997](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4997) (3.2.0.0, 3.1.10.0)
  - *ci*: Windows runners switched which python version they had [#5010](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5010) (3.2.0.0, 3.1.10.0)
  - *ci*: Simplify ci workflow by using build-steps for old aswf containers, too [#4932](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4932) (3.2.0.0, 3.1.7.0)
  - *ci*: We were not correctly setting fmt version from job options [#4939](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4939) (3.2.0.0, 3.1.7.0)
  - *ci*: Emergency fix change deprecated sonarqube action [#4969](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4969) (3.2.0.0)
  - *ci*: Speed up macos15 intel variant by not installing Qt [#4998](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4998) (3.2.0.0, 3.1.10.0)
  - *ci*: Test against libraw 0.22 for 'latest' test variants [#5009](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5009) (3.2.0.0, 3.1.10.0)
  - *ci*: Lock bleeding edge to pybind11 latest version [#5024](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5024) (3.2.0.0, 3.1.10.0)
  - *ci*: Don't install OpenCV on Mac Intel job variant [#5032](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5032) (3.2.0.0, 3.1.11.0)
  - *ci*: Turn off nightly workflows for user forks [#5042](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5042) (3.2.0.0, 3.1.12.0)
  - *ci*: Temporarily disable python stub checking [#5061](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5061) (3.2.0.0, 3.1.11.0)
  - *ci*: Add MacOS 26 (ARM) to the CI lineup [#5059](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5059) (3.2.0.0, 3.1.11.0)
  - *ci*: Add CI test for MSVS 2026 [#5060](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5060) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *ci*: On Mac Intel CI variant, don't install openvdb, for speed [#5065](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5065) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *ci*: For security, replace workflow substitutions with safer env substitutions [#5070](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5070) (3.2.0.1, 3.1.12.0)
  - *ci*: Speed up slow benchmarks for debug and sanitizer CI tests [#5077](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5077) (3.2.0.1, 3.1.12.0)
  - *ci*: Bump GitHub Actions to latest versions [#5078](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5078) [#5110](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5110) [#5119](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5119) (3.2.0.1)
  - *ci*: Fix broken Mac CI and wheel building by specifying full compiler paths [#5100](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5100) [#5101](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5101) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *ci*: Fix CI breakages: fmtlib renamed branch 'master' to 'main' [#5127](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5127), Mac CI was missing jpeg-xl install [#5139](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5139) (3.2.0.1, 3.1.13.0, 3.0.18.0)
  - *ci*: Try to reduce costs and timeouts for expensive tests in debug mode [#5150](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5150) (3.2.0.1, 3.1.13.0)
  - *ci*: Ubuntu libheif CI fixes: add ref output for libheif 1.17 [#5179](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5179), temporarily make libheif optional while package repository is unreliable [#5180](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5180) (3.2.0.1)
  - *ci*: Fix broken CI by locking down aswf container for 2023 [#5200](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5200); remove deprecated windows-2025 runner [#5189](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5189) (3.2.0.3, 3.1.14.0, 3.0.19.0)
  - *ci*: Fixes to build_opencolorio.bash script [#5219](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5219); upgrade 'latest' CI tests to OpenEXR v3.4.14, fmt 12.2, PugiXML v1.16 [#5245](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5245). (3.2.0.3, 3.1.15.0)
  - *ci*: Add vfx2027 container tests. [#5302](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5302) (3.2.0.3)
  - *ci*: Test against and document the latest dependency versions. [#5330](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5330) (3.2.0.3, 3.1.16.0)
  - *ci*: Bump the "latest releases" CI test versions (libpng 1.6.58, FreeType 2.14.3, OpenJPH 0.31.0); no change to minimum requirements. [#5434](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5434) (3.2.0.3)
  - *ci*: Update all GHA actions to the latest versions. [#5381](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5381) (3.2.0.3, 3.1.17.0)
  - *ci*: Show dependency versions in the GHA job summary. [#5453](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5453) (3.2.0.4)
  - *ci*: Bump to the latest ASWF containers. [#5473](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5473) (3.2.0.4)

### 📚  Notable documentation changes
  - *docs*: Convert the Sphinx documentation source from RST to MyST Markdown. [#5449](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5449) (3.2.0.4)
  - *docs*: Update/correct explanation of "openexr:core" attribute, and typo fixes [#4943](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4943) (3.2.0.0, 3.1.7.0)
  - *docs*: Remove outdated/wrong description in INSTALL.md [#5008](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5008) (3.2.0.0)
  - *docs*: Update description for dwaCompressionLevel [#5074](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5074) (by @Aamir-Raza / Aamir Raza) (3.2.0.1, 3.1.12.0)
  - *docs*: Fix formatting examples for version macros [#5073](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5073) (3.2.0.1, 3.1.12.0)
  - *docs*: Keep TextureSystem docs in sync with ImageCache [#5085](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5085) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *docs*: Assorted typo fixes in code comments and documentation. [#5093](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5093) [#5255](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5255) [#5222](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5222) [#5238](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5238) (by @luna-y-kim / Luna Kim) [#5349](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5349) (by @jinhgkim / Jinnie Kim) (3.2.0.3)
  - *docs*: Fix misstatement about oiiotool `--if` [#5102](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5102) (3.2.0.1, 3.1.12.0, 3.0.17.0)
  - *docs*: Clarify plugin.h explanations by noting their Unix-like equivalents. [#5226](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5226) (3.2.0.3, 3.1.15.0)
  - *docs*: Update the ImageCache docs now that IC is fully de-virtualized, remove leftover docs for the old ImageBufAlgo header API, and fix minor typos found along the way. [#5352](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5352) (by @luna-y-kim / Luna Kim) (3.2.0.3, 3.1.16.0)
  - *docs*: Fix vcpkg install command syntax in INSTALL.md (`vcpkg install openimageio[tools]`, no space). [#5332](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5332) (by @BrianHanke / Brian R Hanke) (3.2.0.3, 3.1.16.0)
  - *docs*: Convert code examples in the docs into actual testsuite executed tests that are included by reference in the docs: ImageCache chapter [#5341](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5341) (by @FaisalXL / Faisal), ImageOutput chapter's Channel Names example. [#5483](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5483) (by @laurenzhang-dwa / Lauren Zhang) (3.2.0.5)
  - *docs*: Update color-space, display, and view names left over from older SPI/ACES configs to use the current color interop IDs and views. [#5388](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5388) (by @brechtvl / Brecht Van Lommel)
  - *docs*: Correct Doxygen-style comments in IOProxy. [#5347](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5347) (3.2.0.3, 3.1.17.0)
  - *docs*: `OIIO_DEPRECATED_EXTERNAL`'s alias had never actually been defined. [#5345](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5345)
  - *docs*: Add a test for the `perpixel_op` documentation example. [#5456](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5456) (by @Yanghaha051218 / Zitong Yang) (3.2.0.4)
  - *docs*: Appearance improvement: Strip the shaded, bordered blockquote styling from indented supplementary content. [#5469](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5469) (3.2.0.5)

### 🏢  Project Administration
  - *admin*: Policy on use of AI coding assistants [#5072](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5072) [#5116](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5116) (3.2.0.1, 3.1.12.0, 3.0.17.0) [#5446](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5446) (3.2.0.4)
  - *admin*: Updates to SECURITY.md policies and vulnerability reports [#5149](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5149) (3.2.0.1, 3.1.13.0, 3.0.18.0) [#5216](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5216) (3.2.0.3, 3.1.14.0) [#5232](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5232) (3.2.0.3, 3.1.14.1, 3.0.19.1) [#5320](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5320) [#5329](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5329) (3.2.0.3, 3.1.16.0, 3.0.21.0)
  - *admin*: Refinements to the issue and PR templates [#4982](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4982) [#4995](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4995) (3.2.0.0)
  - *admin*: Misc administrative docs fixups. [#5233](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5233) (3.2.0.3, 3.1.14.1)

### 🤝  Contributors

During the course of development of 3.2 (since splitting from the 3.1 branch),
OpenImageIO has had 54 unique contributors, of which 29 (indicated by an
asterisk) made their first contribution to the project after the 3.1 release
(v3.1.6.1). Some of their patches also appear in 3.1.x or 3.0.x releases
because they were backported from main.

|                      |                           |                     |
| -------------------- | ------------------------- | ------------------- |
| Aamir Raza (*)       | Abhirup Bhattacharyya (*) | Alejandro Conty     |
| Aleksandr Motsjonov  | Alex Fuller               | Anton Dukhovnikov   |
| Asish Kumar (*)      | Aurele Boquet (*)         | Brad Smith          |
| Brecht Van Lommel    | Brian R Hanke (*)         | Carine Touraille    |
| Connie Chang         | Danny Greenstein          | Dongju Lee (*)      |
| Ethan Lin (*)        | Faisal (*)                | Hannah Gulka (*)    |
| Hunter (*)           | Jackson Sun (*)           | Jesse Yurkovich     |
| Jinnie Kim (*)       | Jonathan Brown            | Larry Gritz         |
| Lauren Zhang (*)     | Li Ji                     | Loïc Vital          |
| Lumina Wang (*)      | Luna Kim (*)              | Marta Feriani (*)   |
| Matt Van Horn (*)    | Maxwell Iverson (*)       | Mixie (*)           |
| Nafisa Baker (*)     | Nathan Gray (*)           | Nathan Rusch        |
| Nick D'Ademo (*)     | Nick Shelton (*)          | Oktay Comu          |
| omcaif               | Pascal Lecocq             | Pavan Madduri (*)   |
| Peter Kovář          | Qi-fly (*)                | rose413 (*)         |
| Shane Smith          | Todica Ionut              | Tom Royls (*)       |
| Valery Angelique (*) | Vanessa Valderrama        | Vlad (Kuzmin) Erium |
| Wayne Arnold         | Zach Lewis                | Zitong Yang (*)     |

---
---


Release 3.1.21.0 (Jan 1, 2027) -- compared to 3.1.20.0
---------------------------------------------------------
  - *ImageBuf*: `get_pixels()` with an `UNKNOWN` format is now an error instead of writing past the end of the buffer. The Python binding raises `ValueError` in this case. [#5728](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5728) (by @stevwya77 / Stephanie)
  - *IC*: A tile whose read failed no longer returns uninitialized pixels, or reports success if it is accessed again. [#5764](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5764) (by @lgritz / Larry Gritz)
  - *IC*: Handle textures that mix tiled and untiled MIP levels, which could overflow a tile buffer. [#5741](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5741) (by @lgritz / Larry Gritz)
  - *TS*: `texture3d()` read past the end of the tile for files with more than `max_tile_channels` channels. [#5744](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5744) (by @lgritz / Larry Gritz)
  - *dpx*: Ignore an out-of-range original size in the header (or fail, if `imageinput:strict` is set) rather than using it for the display window. [#5735](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5735) (by @lgritz / Larry Gritz)
  - *iptc*: Fix quadratic time and memory use when a file has many records of a repeatable IPTC tag. JPEG files with IPTC split over several APP13 segments now have it decoded all together. [#5736](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5736) (by @lgritz / Larry Gritz)
  - *jpeg2000*: Reject corrupt files that are too small for the number of tiles they declare. [#5709](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5709) (by @lgritz / Larry Gritz)
  - *jpegxl*: `open()` now reads only the header, and pixels are decoded at the first pixel read, so header-only queries are much cheaper. Corrupt pixel data is therefore reported when reading pixels rather than at open. Also bound the working memory used by libjxl, based on `limits:imagesize_MB`. [#5712](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5712) (by @lgritz / Larry Gritz)
  - *psd*: Fix out-of-bounds read of the background color for composites with more than 4 channels, and clamp out-of-range values when unassociating alpha. [#5723](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5723) (by @lgritz / Larry Gritz)
  - *raw*: Make the spec match the size and channel count of the image LibRaw produces (affects half-size, monochrome, and four-color sensor images), and report an error if they disagree instead of reading past the end of the buffer. [#5739](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5739) (by @Zaryob / Suleyman Poyraz)
  - *raw*: Fix undefined behavior from a mismatched LibRaw Exif callback signature, which tripped sanitizers. [#5743](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5743) (by @mkruskal-google / Mike Kruskal)
  - *rla*: Reject files with invalid channel type 3 instead of asserting. [#5722](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5722) (by @lgritz / Larry Gritz)
  - *tiff*: Preserve `Exif:LensSpecification` on write. Multi-value float TIFF and Exif tags were passed to libtiff as the wrong type. [#5727](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5727) (by @Maxi741cv / Mixie)
  - *tiff*: Fix buffer over-read when writing IPTC data with libtiff 4.1. [#5737](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5737) (by @lgritz / Larry Gritz)
  - *tiff*: Honor `threads(1)` by not reading strips in parallel. [#5740](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5740) (by @Zaryob / Suleyman Poyraz)
  - *webp*: Clear the canvas when the first frame of an animation covers only part of it, rather than returning uninitialized pixels. [#5758](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5758) (by @lgritz / Larry Gritz)
  - *build*: Fix `remove_prefixes_from_variable` breaking on CMake lists. [#5717](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5717) (by @DDoS / Aleksi Sapon)
  - *ci*: Update the dependency versions tested by CI, and document the latest tested versions in INSTALL.md. [#5785](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5785) (by @lgritz / Larry Gritz)
  - *ci*: Avoid Homebrew updates and installs on Mac Intel, which now build from source and time out. [#5751](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5751) [#5759](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5759) (by @lgritz / Larry Gritz)
  - *ci*: Build ABI-check jobs with `-Og` to reduce abi-dumper false positives. [#5755](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5755) [#5768](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5768) (by @lgritz / Larry Gritz)
  - *test*: Make timer_test measure its sleeps instead of assuming they are exact. [#5738](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5738) (by @Len3d / Elvic Liang)


Release 3.1.20.0 (Dec 1, 2026) -- compared to 3.1.19.0
---------------------------------------------------------
  - *ImageInput*: Reading a deep image through the flat pixel API (`read_scanline(s)`, `read_tile(s)`, `read_image`) is now an error instead of overrunning the caller's buffer. ImageCache tile reads of deep files fail cleanly, and iconvert always converts deep inputs via the deep API. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-xvhw-cg57-wvf9) [#5676](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5676) (by @lgritz / Larry Gritz)
  - *ImageInput*: `read_native_scanlines()` with an explicit subimage now seeks before reading, fixing wrong-stride reads and buffer overruns when positioned on a different subimage or MIP level (including concurrent reads). Affects OpenEXR and readers relying on the base implementation, such as DDS and ICO. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4q72-ppwm-p2fg) [#5657](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5657) (by @lgritz / Larry Gritz)
  - *ImageOutput*: `check_open()` resets an out-of-range `alpha_channel` or `z_channel` to -1, so writers never index past the real channels. [#5606](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5606)
  - *IBA*: `max()` clamped the channel range with `std::max` instead of `std::min`. [#5646](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5646)
  - *IBA*: `demosaic()` out-of-bounds index for images with a negative data window origin. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-rx95-hrww-cc3q) [#5680](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5680)
  - *IC*: Color-managed tiles of files with more than `max_tile_channels` channels used the wrong channel count, giving wrong colors and writing past the tile. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-q8w7-q5f9-9r23) [#5670](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5670)
  - *plugins*: Make DSO plugin registration order deterministic when plugins are not embedded. [#5720](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5720)
  - *bmp*: Decode 32-bit BI_BITFIELDS (V4/V5 header) pixels using the channel masks, including alpha. [#5650](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5650) (by @julianty / Alexander Julian Ty)
  - *cineon*: Harden reader against malformed files: fail on truncated pixel and user data reads, validate UserSize against the file length, bound header strings, reject mixed bit depths, fix 10-bit filled row size and end-of-line padding offsets, use 64-bit seek offsets. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-8v7h-8vp9-636c) [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-j4rh-x766-3xrf) [#5691](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5691) [#5704](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5704)
  - *dpx*: Harden reader: bound header strings, fix 10-bit filled row size and end-of-line padding for reads not starting at scanline 0, use 64-bit seek offsets. [#5708](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5708)
  - *exif*: Canon MakerNote decoding could take exponential time on crafted files. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-v6gq-pf2c-3w4x) [#5703](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5703)
  - *gif*: Avoid int overflow of the writer's row offset for very large images. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4263-cfpj-85m5) [#5690](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5690)
  - *iff*: Writer rejects images with other than 3 or 4 color channels or an out-of-range `z_channel`, which could overflow the heap in the 16-bit RLE encoder. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-h98q-r2gv-55jh) [#5605](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5605)
  - *jpeg*: Closing a 2-channel output before all scanlines were written padded from an undersized buffer, leaking heap memory into the file. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-r845-rvjx-cm2w) [#5633](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5633)
  - *jpeg2000*: Don't overread in sYCC conversion for images with fewer than 3 channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-f6x5-w777-jf87) [#5634](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5634)
  - *openexr*: Fix overflows in deep, partial-tile, and chroma-luminance reads. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-qh34-wf5g-cjfp) [#5632](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5632)
  - *rla*: Fixes for reading and writing files with mixed per-channel data types. [#5612](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5612)
  - *tiff*: `read_native_tiles()` overran the buffer for partial edge tiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-262m-g9q9-59c2) [#5663](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5663)
  - *tiff*: RGBA fallback over-read for files with more than 4 channels. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-26jr-532g-cjqh) [#5694](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5694)
  - *tiff*: Int overflow in parallel tile MinIsWhite inversion. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-36m5-fqvv-3xgp) [#5702](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5702)
  - *build*: Use pybind11 `const_name`, since `_()` is deprecated in pybind11 master. [#5710](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5710)
  - *ci*: Cache the dependencies that Windows CI builds from source [#5624](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5624); ensure the right numpy for Mac CI [#5641](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5641).

Release 3.1.19.0 (Oct 27, 2026) -- compared to 3.1.18.1
---------------------------------------------------------
  - *platform.h*: Add `OIIO_NOINLINE` macro (complement to `OIIO_FORCEINLINE`). [#5626](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5626) (by @lgritz / Larry Gritz)
  - *ImageInput*: `check_open()` now applies `limits:resolution` to the display window and tile sizes, and `limits:imagesize_MB` to a single tile, so tiny corrupt files can no longer trigger enormous allocations. Failed ImageBuf allocations are now handled gracefully by ImageBuf, IBA, and maketx. [#5519](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5519) (by @lgritz / Larry Gritz)
  - *ImageInput*: Prevent integer overflow in the generic read paths for files with very large data window origins, and copy only the in-range part of partial edge tiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-w6rq-j323-vmjm) [#5494](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5494) (by @lgritz / Larry Gritz)
  - *IBA*: Don't index `channelnames` past its size for images with more channels than `limits:channels` (e.g., from `channel_append`). [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4qvx-v25p-7hp9) [#5607](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5607) (by @lgritz / Larry Gritz)
  - *oiiotool*: Don't read past an empty `--info` result when `--metamatch` matches nothing. [#5537](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5537) (by @zachlewis / Zach Lewis)
  - *iconvert*: Use a private ImageCache to gather subimage specs, fixing an abort at exit when converting to multi-subimage formats such as OpenEXR. [#5508](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5508) (by @zachlewis / Zach Lewis)
  - *dpx*: Reader fixes: detect truncated pixel data instead of returning uninitialized buffer contents, and avoid integer overflow in scanline buffer offsets [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-mjr4-4wfh-9w9j). [#5554](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5554) [#5568](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5568)
  - *dpx*: Writer mishandled subimages that differ from the first, which could read past the end of a buffer and copy heap memory into the output file. Subimages of differing resolution are now rejected, and each element's descriptor comes from its own subimage. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-v6vx-fx9v-qjw3) [#5608](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5608)
  - *iff*: Zero-fill the tile staging buffer before decode, so corrupt files missing tiles don't reveal stale heap data. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-m5hv-364x-vg4j) [#5466](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5466)
  - *jpegxl*: Propagate encoder and write failures that occur at `close()`, reject incomplete pixel buffers, and don't leak buffered scanlines into a reused output. [#5509](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5509) (by @zachlewis / Zach Lewis)
  - *pnm*: Reject out-of-range maxval; avoid int overflow when scaling 16-bit samples. [#5592](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5592)
  - *sgi*: Bounds check the RLE run value byte for 8 bit data. [#5513](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5513)
  - *tiff*: Int overflow safety in the TIFF writer for very large scanlines or tiles. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-w59v-h2g4-75rw) [#5613](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5613)
  - *build*: Accept commas as well as semicolons in the `OpenImageIO_{REQUIRED,OPTIONAL,BUILD_MISSING,BUILD_LOCAL}_DEPS` list options. [#5499](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5499)
  - *test*: Every test now gets this build's Python bindings on `PYTHONPATH`, so plain `ctest` works without the Makefile wrapper. [#5553](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5553)
  - *test*: Add `redirect_push()` and `redirect_pop()` to runtest.py, fixing heif test failures on a second run. [#5476](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5476)
  - *ci*: Adjust for GitHub runner changes: remove MacOS 14 tests [#5532](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5532), pin Linux wheel job to ubuntu-24.04 [#5621](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5621), bump docs workflow dependency versions for ubuntu-26.04.


Release 3.1.18.1 (Oct 2, 2026) -- compared to 3.1.18.0
---------------------------------------------------------
  - *fix(ImageInput/Output)*: Honor the data window origin in the `image_span` read/write methods. [#5531](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5531)
  - *fix(docs)*: Fix oiiotool man page generation errors with gawk. [#5528](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5528)


Release 3.1.18.0 (Oct 1, 2026) -- compared to 3.1.17.0
---------------------------------------------------------
  - *dpx*: Ignore end-of-line padding when writing; a crafted DPX could make the writer read past the end of its buffer during dpx-to-dpx conversion. [#5472](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5472) (by @lgritz / Larry Gritz)
  - *dpx*: Don't add to the metadata any userdata that failed to read (avoids exposing uninitialized memory). [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-47p9-qfhp-hh3p) [#5467](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5467) (by @lgritz / Larry Gritz)
  - *fits*: Avoid out-of-range float to int conversion in header values. [#5497](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5497)
  - *heif*: Fix raw reads of `irot`-rotated files: transposed dimensions, out-of-bounds read, and inverted rotation direction. [#5448](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5448) (by @TomRoyls / Tom Royls)
  - *iff*: Guard against a nonsensical zbuf chunk size. [#5458](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5458)
  - *tiff*: The tiled reader now handles CMYK and odd bit depths (the same class of problem fixed for scanlines in 3.1.16.0). [#5475](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5475)
  - *tiff*: Invalidate reader state when `seek_subimage` rejects a subimage. CVE-2026-108386 [#5468](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5468)
  - *idiff*: Fail on pixel read errors instead of comparing uninitialized data (which could produce a false PASS); `oiiotool --diff` gets the same fix. [#5503](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5503)
  - *fmath.h*: Make `float_to_rational` work for all float inputs, including out-of-range and non-finite values. [#5477](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5477)
  - *build*: Make the installed static OIIO CMake config stand alone, so downstream projects can `find_package` and link a static build. [#5363](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5363) (by @zachlewis / Zach Lewis)
  - *build*: With `IGNORE_HOMEBREWED_DEPS=ON`, keep Homebrew out of local dependency child builds. [#5361](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5361) (by @zachlewis / Zach Lewis)
  - *ci*: Bump to the latest ASWF containers; drop the now-broken 2022 containers in favor of the ubuntu "oldest" job. Show dependency versions in the GHA summary; exclude `build/testsuite/common` from failure artifacts. [#5440](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5440) [#5453](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5453)
  - *ci*: Raise the ABI check reference commit to 3.1.17.0. [#5441](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5441)
  - *docs*: Convert Sphinx documentation from RST to MyST Markdown. [#5449](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5449)
  - *docs*: Updates and revisions to the AI coding policy. [#5116](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5116) [#5446](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5446)


Release 3.1.17.0 (Sep 1, 2026) -- compared to 3.1.16.0
---------------------------------------------------------
  - *raw*: Add `raw:thumbnail_index` and `raw:thumbnail_sort` hints to select a specific embedded thumbnail, plus assorted thumbnail fixes and unit tests. [#5334](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5334) (by @antond-weta / Anton Dukhovnikov)
  - *raw*: Allow vector types in multi-value hints (white balance as a float4, cropbox/greybox as int2 boxes). [#5386](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5386) (by @antond-weta / Anton Dukhovnikov)
  - *raw*: Fix undebayered flip mapping, buffer bounds, and overflow issues. [#5415](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5415)
  - *exr*: Convert mixed-native-integer-depth channels through proper rescaling instead of reinterpreting bytes when writing OpenEXR (also fixes `copy_image` and `iconvert` native fast paths). [#5340](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5340) (by @lgritz / Larry Gritz)
  - *oiiotool*: More robust handling of failed reads: preserve the reader's specific error message instead of a generic "file not found", don't dereference specs of a failed read, and safer error message marshalling. [#5380](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5380) [#5377](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5377) [#5401](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5401) (by @lgritz / Larry Gritz)
  - *IBA*: Detect iterator read errors in orientation functions (flip, flop, rotate90/180/270, transpose). [#5355](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5355) (by @luna-y-kim / Luna Kim)
  - *writers*: Don't write `thumbnail_*` metadata to formats that can't hold a thumbnail. [#5357](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5357) (by @jinhgkim / Jinnie Kim)
  - *readers*: Use `check_open()` and `check_compression_ratio()` in all readers that lacked them, guarding against decompression bombs and implausible header dimensions. [#5342](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5342) (by @lgritz / Larry Gritz)
  - *bmp*: Decompression-bomb guard, UB-safe height negation, and scanline bounds checks. [#5371](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5371) (by @lgritz / Larry Gritz)
  - *exif*: Harden the shared Exif decoder against malformed input (affects all formats that embed Exif). [#5399](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5399) (by @lgritz / Larry Gritz)
  - *ffmpeg*: Fix heap bounds, bad packet handling, add checks at open, and other fixes. [#5406](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5406) (by @lgritz / Larry Gritz)
  - *fits*: Validate the NAXIS count against the permitted 0-999 range. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-fr5c-w867-xhj7) [#5370](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5370) (by @lgritz / Larry Gritz)
  - *gif*: Reject a short graphics-control extension block. [#5366](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5366) (by @lgritz / Larry Gritz)
  - *icc*: Fix out-of-bounds pointer formation, use alignment-safe reads, and 64-bit tag bounds in the shared ICC profile decoder (jpeg, png, tiff, webp, jpeg2000, psd). [#5417](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5417) (by @lgritz / Larry Gritz)
  - *jpeg*: More detection of corrupt files. [#5376](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5376) (by @lgritz / Larry Gritz)
  - *jpegxl*: Harden against corrupt input. [#5378](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5378) (by @lgritz / Larry Gritz)
  - *pnm*: Use 64-bit scanline math to avoid integer overflow. [#5344](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5344) (by @lgritz / Larry Gritz)
  - *psd*: Harden reader against oversized/bomb headers and ZIP-layer buffer overflow. [#5348](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5348) (by @lgritz / Larry Gritz)
  - *ptex*: Guard null face-data returns; add malformed-header tests. [#5365](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5365) (by @lgritz / Larry Gritz)
  - *rla*: Terminate the subimage chain and bounds-check the offset table. [#5403](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5403) (by @lgritz / Larry Gritz)
  - *tiff*: Hardening: prevent OOB read on failed raw-strip reads, 64-bit overflow protection. [#5336](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5336) (by @lgritz / Larry Gritz)
  - *xmp*: Fix `encode_xmp()` for aliased metadata names such as `IPTC:Rating` / `xmp:Rating`. [#5108](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5108) (by @Qi-fly)
  - *zfile*: Check `gzread` returns for truncated or corrupt input. [#5372](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5372)
  - *fix*: When reading xmp, bound decode recursion and growth, escape encoder output. [#5405](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5405) (by @lgritz / Larry Gritz)
  - *fix*: Fix ImageBuf error message with too few format arguments aborting. [#5343](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5343)
  - *fix*: OpenColorIO exception safety improvements. [#5428](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5428)
  - *fix*: Improve `ImageSpec::default_channel_names` nchannels safety. [#5368](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5368)
  - *simd.h*: Fix NEON `vfloat4::load(values,n)` reading past the end of the buffer. [#5404](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5404)
  - *simd.h*: Fill in missing NEON paths in simd.h. [#5412](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5412)
  - *simd.h*: Treat Windows ARM64EC builds as ARM so the NEON path is taken. [#5369](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5369) (by @wayne-arnold-adsk / Wayne Arnold)
  - *filesystem.h*: Use 64-bit file offsets on Windows. [#5354](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5354) (by @Maxi741cv / Mixie)
  - *threads.h*: Annotate `spin_mutex` and `spin_rw_mutex` for ThreadSanitizer. [#5429](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5429) (by @NathanGray-ChurchillNavigation / Nathan Gray)
  - *build*: Fix declaration mismatch for unity builds on Windows. [#5360](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5360)
  - *build*: Guard libtiff's missing Deflate target. [#5313](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5313) (by @zachlewis / Zach Lewis)
  - *build*: Fix `CLANG_FORMAT_INCLUDES` targets. [#5373](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5373) (by @jinhgkim / Jinnie Kim)
  - *deps*: Raise LibRaw recommended minimum to 0.21.3 (hard minimum still 0.20.0). [#5383](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5383)
  - *ci*: Update all GHA actions to the latest versions. [#5381](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5381)
  - *docs*: Correct Doxygen style comments in IOProxy. [#5347](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5347)
  - *Contributors*: First-time contributors to this release: Mixie, Nathan Gray, Qi-fly.


Release 3.1.16.0 (Aug 1, 2026) -- compared to 3.1.15.0
---------------------------------------------------------
  - *oiiotool*: Add thumbnail get/set commands and fix TGA thumbnail I/O. [#5236](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5236) (by @jinhgkim / Jinnie Kim)
  - *api*: Add `"limits:resolution"` global attribute to cap per-dimension image size, used for guarding against decompression-bomb attacks. [#5297](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5297)
  - *testing*: Add libFuzzer-based fuzzing infrastructure for format readers. [#5314](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5314)
  - *texture*: Experimental GPU texture system prototype, implemented as a standalone testsuite executable (does not modify the core library). [#5228](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5228) (by @aconty / Alejandro Conty)
  - *bmp*: Validate scanline file position before reading, guarding against corrupt files. [#5274](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5274)
  - *cineon*: Validate bit depth against libcineon's supported set, fixing a heap out-of-bounds write on invalid bit depths. [#5283](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5283) (CVE-2026-63638)
  - *dds*: Reject corrupt bytes-per-pixel before it forces a huge allocation, and clamp pixel memcpy to `sizeof(uint32_t)` to prevent stack overflow. [#5286](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5286) [#5287](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5287)
  - *dpx*: Detect corrupt userbuf size with an overflow guard, and fix a heap overflow in 1-channel 10-bit filled scanline swap. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-47p9-qfhp-hh3p) [#5271](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5271) [#5298](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5298)
  - *exif*: Beef up Exif error detection for corrupt or malformed blocks (affects all formats that embed Exif). [#5322](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5322)
  - *exr*: Use rectangle row stride for partial edge tile reads, fixing a heap out-of-bounds write. [#5295](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5295) (CVE-2026-63422)
  - *exr*: Add `check_open()` guard to the `exrinput_c` C API. [#5280](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5280)
  - *ffmpeg*: Align swscale output buffers. [#5301](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5301) (by @br0nzu / Dongju Lee)
  - *filesystem*: Overflow-safe bounds check in `IOMemReader::pread`. [#5262](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5262)
  - *gif*: Handle empty error from gif_lib, and address corrupt files with bad resolutions and int overflow. [#5269](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5269) [#5257](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5257)
  - *gif*, *targa*: Avoid int32 overflow in palette-split pixel-count math and reject implausible image dimensions before allocating, fixing a signed overflow that could crash TGA-to-GIF conversion. [#5292](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5292) [#5293](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5293) (CVE-2026-65969)
  - *gif*: Guard canvas index overflow. [#5299](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5299) (by @br0nzu / Dongju Lee)
  - *hdr*: Validate resolution to detect corrupted files, and resolve a format-detection conflict between the HDR and RAW readers for `.hdr` files. [#5256](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5256) [#5339](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5339)
  - *ico*: Better error checking for PNG-in-ICO files, and avoid leaking an error string across a `png_chunk_error` longjmp. [#5264](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5264) [#5289](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5289)
  - *iff*: Detect corrupt chunk sizes, flags, and channel configs, fixing a tile read that could write past the caller's buffer. [#5268](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5268) (CVE-2026-63419)
  - *iff*: Add resolution validity checking, and reject implausible image dimensions before allocating the tile buffer. [#5285](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5285) [#5284](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5284)
  - *imagebuf*: Fix a data race that could corrupt multithreaded reads. [#5325](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5325)
  - *imageio*: Ignore invalid RowsPerStrip chunking. [#5300](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5300) (by @br0nzu / Dongju Lee)
  - *jpeg2000*: Reject corrupt component geometry and subsampling, and guard against oversized and decompression-bomb headers before decode. [#5270](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5270) [#5327](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5327)
  - *jxl*: Guard corrupt basic-info dimensions early. [#5305](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5305)
  - *ptex*: More comprehensive `valid_file` and header validation. [#5265](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5265)
  - *psd*: Validate `color_mode` before the RawColor early return, fixing an out-of-bounds read and allocation DoS. [#5282](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5282) (CVE-2026-63635)
  - *psd*: Detect implausibly large ICC, Exif, and XMP blocks before allocating, and identify corruption of layer resolutions and EOF in strings. [#5288](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5288) [#5259](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5259)
  - *psd*: Guard row interleave bounds on corrupt data, fixing an out-of-bounds read in `interleave_row`. [#5307](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5307) (CVE-2026-63420)
  - *psd*: Avoid signed overflow computing layer/mask extents. [#5306](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5306)
  - *raw*: Apply LibRaw memory cap before unpack to prevent OOM, and reject decompression-bomb / corrupt headers before unpack. [#5275](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5275) [#5312](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5312)
  - *raw*: Pass the bad-pixels parameter through to LibRaw. [#5323](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5323) (by @antond-weta / Anton Dukhovnikov)
  - *rla*: Better detection of corrupted RLE encoding. [#5337](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5337) [#5258](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5258)
  - *sgi*: Size RLE offset tables by spec dimensions to prevent OOB on corrupt headers, prevent an oversized-allocation crash from a bogus RLE length/offset table, and handle corrupt 16-bit RLE runs with odd byte counts. [#5279](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5279) [#5303](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5303) [#5321](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5321)
  - *softimage*: Support channel packets with differing bit depths. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-4h82-v2cw-7hw9) [#5309](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5309)
  - *tiff*: Avoid use-after-scope in multithreaded scanline reads. [#5294](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5294) (CVE-2026-65970)
  - *tiff*: Fix heap overflow unpacking sub-8-bit contiguous CMYK samples. [#5296](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5296) (CVE-2026-67549)
  - *tiff*: Fix additional int32 overflows, and guard against decompression bombs. [#5319](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5319)
  - *webp*: Improve `valid_file` to check the header for magic words. [#5266](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5266)
  - *int*: Consolidate the decompression-bomb guard used across format readers into a shared helper. [#5328](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5328)
  - *build*: Fix `EMBEDPLUGINS=0`, and make many build options environment-overridable. [#5272](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5272)
  - *build*: Support building to WebAssembly (wasm). [#5304](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5304) (by @nickdademo / Nick D'Ademo)
  - *build*: Support OpenCV 5, and add a standalone header smoke test. [#5326](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5326)
  - *build*: Recommend libtiff >= 4.5 for security fixes. [#5277](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5277)
  - *build*: Fix clang warnings about giflib headers on some platforms/versions. [#5263](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5263)
  - *ci*: Add vfx2027 container tests; test against and document the latest dependency versions. [#5302](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5302) [#5330](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5330)
  - *docs*: Fix typos. [#5349](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5349) (by @jinhgkim / Jinnie Kim)
  - *docs*: Update ImageCache docs, clean up outdated docs, and fix typos. [#5352](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5352) (by @luna-y-kim / Luna Kim)
  - *docs*: Fix vcpkg install command syntax in INSTALL.md. [#5332](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5332) (by @BrianHanke / Brian R Hanke)
  - *admin*: SECURITY.md updates; very minor fixes to README & SECURITY; update SECURITY with new CVE assignments; document more security CVE number assignments. [#5311](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5311) [#5320](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5320) [#5329](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5329)
  - *Contributors*: First-time contributors to this release: Brian R Hanke, Dongju Lee, Jinnie Kim, Nick D'Ademo.


Release 3.1.15.0 (Jul 1, 2026) -- compared to 3.1.14.1
---------------------------------------------------------
  - *deepdata*: Widen `merge_deep_pixels` srcpixel to int64_t, change its return type, and add `OIIO_NODISCARD_ERROR`. [#5252](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5252) [#5253](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5253) (by @luna-y-kim / Luna Kim)
  - *ImageBuf*: Fix copy ctor of IC-backed ImageBuf zeroing bufspan strides. [#5244](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5244)
  - *cineon*: More robust to invalid numbers of channels and bit depths; also fixes a channel-naming counter bug and a memory leak in init(). [#5250](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5250) (3.1.15.0, 3.0.20.0)
  - *deepdata*: Correct Zback channel in `sort()`, change int pixel to int64_t. [#5241](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5241) (by @luna-y-kim / Luna Kim)
  - *fits*: Fix stack overflow from recursive header-block reading on corrupt files; convert to an iterative loop with a 10000-header safety limit. [#5248](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5248) (3.1.15.0, 3.0.20.0)
  - *fmath.h*: Fix typo in `convert_type` default argument, `min()` should have been `max()`. [#5227](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5227) (by @luna-y-kim / Luna Kim)
  - *hdr*: Make the HDR reader tolerant to CR in the ASCII header. [#5261](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5261)
  - *iff*: Fix allocation bug when reading 16 bit RGBA + float z (buffer size did not account for the z channel). CVE-2026-59956 [#5251](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5251) (3.1.15.0, 3.0.20.0)
  - *tiff*: The "tiff:half" hint was only applying to first MIP level. [#5240](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5240)
  - *int*: Remove deprecated `std::codecvt` from strutil.cpp internals. [#5107](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5107)
  - *ci*: Fixes to build_opencolorio.bash script [#5219](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5219); upgrade 'latest' CI tests to OpenEXR v3.4.14, fmt 12.2, PugiXML v1.16 [#5245](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5245).
  - *build*: Add support for gcc-15 [#5126](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5126), gcc-16 [#5225](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5225), and C++26 [#5230](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5230), each tested in CI.
  - *build*: Suppress warnings in fmt library when building on Mac. [#5237](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5237) (by @antond-weta / Anton Dukhovnikov) (3.1.15.0, 3.0.20.0)
  - *docs*: Fix typos in fmath.h comments. [#5222](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5222) (by @luna-y-kim / Luna Kim) (3.1.15.0, 3.0.20.0)
  - *docs*: Fix typos and update reference link in deepdata comments. [#5238](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5238) (by @luna-y-kim / Luna Kim)
  - *docs*: Clarify plugin.h explanations by saying their Unix-like equivalents. [#5226](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5226)
  - *docs*: Fix typo in bitcast docs. [#5255](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5255)


Release 3.1.14.1 (Jun 14, 2026) -- compared to 3.1.14.0
---------------------------------------------------------
  - *build*: Fix build break when auto-build pystring is needed, after it updated to v1.2.0. [#5235](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5235)
  - *admin*: Clarify security policy to explain what qualifies as a vulnerability. [#5232](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5232)
  - *admin*: Misc administrative docs fixups. [#5233](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5233)


Release 3.1.14.0 (Jun 1, 2026) -- compared to 3.1.13.1
---------------------------------------------------------
  - *oiiotool*: New `--nchannels` flag for parity with maketx. [#5198](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5198) (by Danny Greenstein)
  - *oiiotool*: Commands taking offsets or geometry arguments now accept a more flexible offset notation with commas as alternative separators (e.g., `X,Y` or `WxH,X,Y` in addition to the X11-style `+X+Y` form). This affects `--create`, `--crop`, `--cut`, `--fit`, `--fullsize`, `--origin`, `--originoffset`, `--paste`, `--pattern`, `--printstats`, `--resize`. [#5209](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5209)
  - *oiiotool*: Be more cautious about implicit promotion to float when `--autocc` is used alongside explicit color space names. [#5192](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5192)
  - *color mgmt*: For OCIO built-in configs, replace the default file rules with more sensible ones that avoid spurious matches (e.g., no longer assumes all `.exr` files use ACES2065-1 primaries). [#5194](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5194)
  - *iconvert*: Allow `-o outfile` for output file designation, for parity with oiiotool syntax. [#5173](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5173)
  - *ColorConfig*: New `isData()` API method to query if a color space is a data space; fix Python `isColorSpaceLinear()`. [#5191](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5191)
  - *ustring.h*: Allow freeing the ustring table via `OIIO::attribute("ustring:cleanup", 1)` or env var `OIIO_USTRING_CLEANUP=1`, useful for suppressing false positives in memory leak detection tools. [#5213](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5213)
  - *dicom*: Enforce reasonable resolution limits to guard against corrupt files. [#5167](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5167) (3.0.19.0)
  - *gif*: Preserve RGB values of transparent-indexed pixels (previously only alpha was set, zeroing the RGB channels). [#5188](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5188) (by Lumina Wang)
  - *jpeg*: More correctly handle bounds checks for malformed APP1 Exif and APP2 ICC metadata markers. [#5174](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5174) (by Vlad Erium)
  - *jpeg-xl*: Enforce format resolution limits for better detection of corrupt or invalid files. [#5202](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5202) (by Hannah Gulka)
  - *jpeg-xl,pnm*: Prevent readers from loading or allocating memory for arbitrarily large non-image files. [#5203](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5203) (by Maxwell Iverson) (3.0.19.0)
  - *psd*: Fix indexed transparency. [#5177](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5177) (by Vlad Erium)
  - *softimage*: Fix possible small allocation leak in RLE decoder. [#5182](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5182)
  - *webp*: Fix bounds handling for WebP EXIF metadata chunks. [#5175](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5175) (by Vlad Erium)
  - *webp*: Enforce format resolution limits for better detection of corrupt or invalid files. [#5202](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5202) (by Hannah Gulka)
  - *filesystem.h*: Speedup various file system operations on Windows using native APIs. [#5199](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5199) (by Lumina Wang)
  - *build*: Remove `-Wno-unused-result` from gcc compile options, surfacing more potential warnings. [#5214](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5214) (by Luna Kim)
  - *ci*: Fix broken CI by locking down aswf container for 2023 [#5200](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5200); remove deprecated windows-2025 runner [#5189](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5189) (3.0.19.0)
  - *admin*: Add CVE-2024-55194 (long since fixed) to security alerts. [#5216](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5216)
  - *Contributors*: First-time contributors to this release: Hannah Gulka, Luna Kim, Marta Feriani, Maxwell Iverson.


Release 3.1.13.1 (May 3, 2026) -- compared to 3.1.13.0
---------------------------------------------------------
  - *dpx*: Several safety fixes for corrupt DPX files: integer overflow protection in buffer size calculations, span-based pointer safety, and use of check_open() for resolution/channel validation [#5170](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5170)


Release 3.1.13.0 (May 1, 2026) -- compared to 3.1.12.0
---------------------------------------------------------
  - *IBA*: Add FLIP perceptual image difference metric as an experimental feature, including `ImageBufAlgo::experimental::FLIP_diff()` C++ API, Python `ImageBufAlgo.FLIP_diff()`, and `oiiotool --flipdiff` command (requires `--experimental` flag). Also introduces `oiiotool --experimental` flag to enable features not yet part of the stable API. [#5154](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5154) [#5171](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5171) [#5147](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5147)
  - *fmath.h*: `degrees()` and `radians()` are now `constexpr`. [#5151](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5151)
  - *ImageSpec*: `get_string_attribute()` now correctly converts non-string attributes to string [#5161](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5161)
  - *bmp*: Correctly handle the combination of greyscale + RLE compression [#5163](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5163)
  - *dds*: Corruption protection: validate resolution and guard against integer overflow [#5131](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5131)
  - *heif*: Fix incorrect tracking of current subimage [#5166](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5166)
  - *iinfo*: Better error handling and propagation, especially from `--hash`; fix return code when a file could not be read [#5168](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5168)
  - *jpeg*: Be more flexible with corrupt IPTC blocks; use `"imageinput:strict"` to control whether a bad block is skipped silently or fails the whole file [#5140](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5140)
  - *jpeg2000*: Guard against integer overflow in buffer size computation [#5143](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5143)
  - *rla*: Harden against corrupted files: guard against RLE buffer overruns and improve seek robustness [#5153](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5153) [#5172](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5172)
  - *sgi*: Better detection of corrupt RLE info that could overflow [#5141](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5141)
  - *softimage*: Multiple hardening fixes against corrupted input: prevent RLE buffer overruns [#5142](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5142), general hardening [#5155](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5155), fix malformed channel packets [#5156](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5156)
  - *targa*: Protection against corrupt, mis-sized palette; fix misunderstanding of non-zero palette start index [#5165](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5165)
  - *tiff*: Care with missing rowsperstrip [#5160](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5160); guard against corrupt XMP blocks with TIFF-related tag names [#5162](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5162)
  - *xmp*: Correctly parse XMP with self-closing `<rdf:Description ... />` elements [#5106](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5106)
  - *fix*: Relax OpenColorIO exception handling: distinguish serious errors from benign failures like unknown color roles [#5164](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5164)
  - *ci*: Fix CI breakages: fmtlib renamed 'master' to 'main' [#5127](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5127), Mac CI missing jpeg-xl install [#5139](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5139)
  - *ci*: Try to reduce costs and timeouts for expensive tests in debug mode [#5150](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5150)
  - *deps*: Update R3D SDK to version 9.2.0 [#5148](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5148) (by Peter Kovář)
  - *build*: Makefile wrapper fix to properly quote test regex [#5146](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5146); minor debugging fixes to dependency_utils [#5128](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5128)
  - *int*: `OIIO_NODISCARD_ERROR_ENABLE` is now always on when building OIIO itself [#5145](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5145)
  - *admin*: Update security instructions to prefer GitHub security advisory for vulnerability reports [#5149](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5149)


Release 3.1.12.0 (Apr 1, 2026) -- compared to 3.1.11.0
---------------------------------------------------------
  - *oiiotool*: Better type understanding with `-i:ch=` and other cleanup [#5056](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5056)
  - *texture*: Fix texture overblur with st-blur parameters, remove legacy_texture_blur override [#5071](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5071) [#5080](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5080) (by Pascal Lecocq) (3.1.12.0, 3.0.17.0)
  - *IBA*: Handle offset data windows in fillholes_pushpull [#5105](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5105) (3.1.12.0, 3.0.17.0)
  - *ImageInput*: check_open fixes and new validity checks [#5087](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5087) (3.1.12.0, 3.0.17.0)
  - *bmp*: Use check_open to guard against corrupt resolutions [#5086](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5086) (3.1.12.0, 3.0.17.0)
  - *heif*: Fix invalid read writing 8-bit images with dimensions not a multiple of 64 [#5095](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5095) (by Brecht Van Lommel)
  - *ico*: Various validity checks and error handling for corruptions [#5088](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5088) (3.1.12.0, 3.0.17.0)
  - *jpeg*: Improved safety and error reporting for jpeg and iptc [#5081](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5081)
  - *jpeg2000*: Suppress leak when reading with OpenJPH [#5098](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5098)
  - *psd*: Fixes against corrupt files with better validation [#5089](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5089) (3.1.12.0, 3.0.17.0)
  - *rla*: Lots of additional validity checking and safety [#5094](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5094) (3.1.12.0, 3.0.17.0)
  - *tiff*: Support GPS fields, and other metadata enhancements [#5050](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5050)
  - *tiff*: Fix buffer overrun and improve error reporting [#5082](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5082), fix wrong number of values passed to `invert_photometric` [#5083](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5083), check for invalid bit depth in palette images [#5091](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5091)
  - *ImageSpec*: metadata_val improved safety [#5096](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5096) (3.1.12.0, 3.0.17.0)
  - *fix*: Fix UB-sanitizer warning about alignment [#5097](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5097)
  - *fix*: Catch exceptions in print-uncaught-messages destructor [#5103](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5103)
  - *fix*: Enhanced exception safety for our use of OpenColorIO [#5114](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5114)
  - *fix*: Fix possible fmt exceptions where we might have passed null string [#5115](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5115)
  - *build*: Test building with clang 22.1, fix warnings uncovered [#5067](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5067)
  - *build*: Improve security by pinning auto-build dependencies by hash [#5076](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5076)
  - *build*: Include idiff in the python wheels we build [#5104](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5104) (3.1.12.0, 3.0.17.0)
  - *build(pybind11)*: Address new pybind11 float/int auto-conversion behavior [#5058](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5058)
  - *build(win)*: Embed manifest in OIIO executables to enable long path handling [#5066](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5066) (by Nathan Rusch)
  - *ci*: Add CI test for MSVS 2026 [#5060](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5060) (3.1.12.0, 3.0.17.0)
  - *ci*: For security, replace workflow substitutions with safer env substitutions [#5070](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5070)
  - *ci*: Speed up slow benchmarks for debug and sanitizer CI tests [#5077](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5077)
  - *ci*: On Mac Intel CI variant, don't install openvdb, for speed [#5065](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5065) (3.1.12.0, 3.0.17.0)
  - *ci*: Bump GitHub Actions to latest versions [#5078](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5078) [#5110](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5110) [#5119](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5119)
  - *ci*: Fix broken Mac CI and wheel building by specifying full compiler paths [#5100](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5100) [#5101](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5101) (3.1.12.0, 3.0.17.0)
  - *ci*: Update certificates to be able to install icc [#5122](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5122) (3.1.12.0, 3.0.17.0)
  - *ci*: Turn off nightly workflows for user forks [#5042](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5042)
  - *tests*: New ref outputs for tiff-misc, heif no-avif, and ffmpeg 8.1 cases [#5075](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5075) [#5079](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5079) [#5099](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5099) [#5112](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5112)
  - *docs*: Update description for dwaCompressionLevel [#5074](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5074) (by Aamir Raza)
  - *docs*: Fix formatting examples for version macros [#5073](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5073)
  - *docs*: Keep TextureSystem docs in sync with ImageCache [#5085](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5085) (3.1.12.0, 3.0.17.0)
  - *docs*: Fix typos and incorrect attribute name in a comment [#5093](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5093) (3.1.12.0, 3.0.17.0)
  - *docs*: Fix misstatement about oiiotool `--if` [#5102](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5102) (3.1.12.0, 3.0.17.0)
  - *admin*: Draft policy on use of AI coding assistants [#5072](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5072) (3.1.12.0, 3.0.17.0)


Release 3.1.11.0 (Mar 1, 2026) -- compared to 3.1.10.0
------------------------------------------------------
  - *oiiotool*: Fix expression BOTTOM when there are exactly two images [#5046](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5046)
  - *oiiotool*: `-d SUBIMAGENAME.*` didn't work properly [#5048](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5048)
  - *oiiotool*: Make sure `oiiotool --compression` does expression substitution [#5055](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5055)
  - *iv*: Ability to flip, rotate and save image [#5003](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5003) (by Valery Angelique)
  - *fix*: Gamma precision [#5038](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5038) (by Lumina Wang)
  - *bmp*: Detect corrupt files where palette doesn't match bpp [#5030](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5030)
  - *heif*: Monochrome channel read and write support, fix crash [#5043](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5043) (by Brecht Van Lommel)
  - *jpeg-xl / color mgmt*: Extending JXL CICP support to include P3 / color primaries 12 [#5054](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5054) (by Shane Smith)
  - *tiff*: Fix TIFF output crash for multi-count Exif metadata [#5035](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5035)
  - *tiff*: Improve TIFF robustness for non-matching tag/metadata types [#5036](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5036)
  - *tiff*: Correctly read TIFF EXIF fields for ExifVersion and FlashPixVersion [#5045](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5045)
  - *typedesc.h*: New TypeURational type definition is like TypeRational, but with unsigned components. [#5036](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5036) [#5057](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5057)
  - *win*: `oiiotool --buildinfo` misreported platform on MSVS [#5027](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5027)
  - *build*: Raise fmt auto-build version to 12.1, handle Windows flags [#5039](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5039)
  - *build*: Self-builder logic fixes for deep vs shallow clones [#5034](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5034)
  - *build*: Use quote to avoid error if variable is empty [#5053](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5053)
  - *tests*: Add testsuite/heif ref output for libheif 1.21 + avif support [#5031](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5031)
  - *tests*: Adjust test comparision thresholds for Mac ARM [#5026](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5026)
  - *tests*: Imageinout_test: add benchmark of read and write speed vs tile size [#5037](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5037)
  - *ci*: Don't install OpenCV on Mac Intel job variant [#5032](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5032)
  - *ci*: Temporarily disable python stub checking [#5061](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5061)
  - *ci*: Add MacOS 26 (ARM) to the CI lineup [#5059](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5059)


Release 3.1.10.0 (Feb 1, 2026) -- compared to 3.1.9.0
-----------------------------------------------------
  - *perf*: `IBA::resample()` and `oiiotool --resample` improvements to speed up 20x or more [#4993](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4993)
  - *ImageBuf*: IB::localpixels_as_[writable_]byte_image_span [#5011](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5011)
  - ImageBufAlgo*: IBA::make_texture now honors "maketx:threads" hint [#5014](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5014)
  - *heif*: Add IOProxy for input and output [#5017](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5017) (by Brecht Van Lommel)
  - *heif*: Can not output AVIF when libheif has no HEVC support [#5013](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5013) (by Brecht Van Lommel)
  - *heif*: Error saving multiple images with different bit depths [#5018](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5018) (by Brecht Van Lommel)
  - *webp*: Use correct resolution limits for WebpOutput::open [#5016](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5016) (by Jesse Yurkovich)
  - *webp*: Missing oiio:UnassociatedAlpha on input [#5020](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5020) (by Brecht Van Lommel)
  - *fix*: Several bug fixes related to internal use of image_span [#5004](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5004)
  - *build*: Fix building on OpenBSD [#5001](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5001) (by Brad Smith)
  - *deps*: Libheif 1.21 support [#4992](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4992)
  - *deps*: Bump OCIO auto-build ver to 2.5.1 [#5022](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5022) (by Zach Lewis)
  - *deps*: Use libheif exported config if available [#5012](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5012)
  - *tests*: Add new ref image for jpeg test [#5007](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5007)
  - *tests*: Fully disable tests when their required dependencies are missing [#5005](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5005)
  - *ci*: Speed up macos15 intel variant by not installing Qt [#4998](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4998)
  - *ci*: Don't run non-wheel workflows when only pyproject.toml changes [#4997](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4997)
  - *ci*: Windows runners switched which python version they had [#5010](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5010)
  - *ci*: Test against libraw 0.22 for 'latest' test variants [#5009](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5009)
  - *ci*: Lock bleeding edge to pybind11 latest version [#5024](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5024)


Release 3.1.9.0 (Jan 1, 2026) -- compared to 3.1.8.0
----------------------------------------------------
  - Color management improvements:
      - Auto convert between oiio:ColorSpace and CICP attributes in I/O [#4964](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4964) (by Brecht Van Lommel)
      - *exr*: Write OpenEXR colorInteropID metadata based on oiio:ColorSpace [#4967](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4967) (by Brecht Van Lommel)
      - *jpeg-xl*: CICP read and write support for JPEG-XL [#4968](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4968) (by Brecht Van Lommel)
      - *jpeg-xl*: ICC read and write for JPEG-XL files (issue 4649) [#4905](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4905) (by shanesmith-dwa)
  - *png*: We were not correctly suppressing hint metadata [#4983](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4983)
  - *sgi*: Implement RLE encoding support for output [#4990](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4990) (by Jesse Yurkovich)
  - *webp*: Allow out-of-order scanlines when writing webp [#4973](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4973) (by Pavan Madduri)
  - *fix/IBA*: IBA::compare_Yee() accessed the wrong channel [#4976](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4976) (by Pavan Madduri)
  - *perf/filesystem.h*: Speedup to detect the existence of files on Windows [#4977](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4977) (by JacksonSun-adsk)
  - *ci*: Address tight disk space on GHA runners [#4974](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4974)
  - *ci*: Optimize install_homebrew_deps by coalescing installs [#4975](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4975)
  - *ci*: Build_Ptex.bash should build Ptex using C++17 [#4978](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4978)
  - *ci*: Unbreak CI by adjusting Ubuntu installs [#4981](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4981)
  - *ci*: Test against libraw 0.21.5 [#4988](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4988)
  - *docs*: Fix missing docs for `OIIO:attribute()` and `OIIO::getattribute()` [#4987](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4987)


Release 3.1.8.0 (Dec 1, 2025) -- compared to 3.1.7.0
----------------------------------------------------
  - *exif*: Support EXIF 3.0 tags [#4961](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4961)
  - *jpeg*: Fix wrong pointers/crashing when decoding CMYK jpeg files [#4963](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4963)
  - *openexr*: Improve attribute translation rules [#4946](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4946)
  - *openexr*: ACES container writes colorInteropId instead of colorInteropID [#4966](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4966) (by Brecht Van Lommel)
  - *color mgmt*: Fix some legacy 'Linear' color references [#4959](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4959)
  - *imagebuf*: Fix `ImageBuf::set_pixels()` bug, didn't consider roi = All [#4949](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4949)
  - *tests*: Image_span_test reduce benchmark load for debug and CI renders [#4951](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4951)
  - *build*: Type warning in assertion in jpeg2000output.cpp [#4952](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4952)
  - *build*: Disable LERC in libTIFF local build script [#4957](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4957) (by LI JI)
  - *ci*: Fix broken ci, debug and static cases, bump some latest [#4954](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4954)
  - *ci*: Unbreak icc/icx CI [#4958](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4958)
  - *admin*: Update some license notices [#4955](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4955)


Release 3.1.7.0 (Nov 1, 2025) -- compared to 3.1.6.1
----------------------------------------------------
  - *openexr*: Support for idManifest and deepImageState (experimental) [#4877](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4877) (3.1.7.0)
  - *openexr*: ACES Container hint for exr outputs [#4907](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4907) (by Oktay Comu) (3.1.7.0)
  - *ffmpeg*: 10 bit video had wrong green channel [#4935](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4935) (by Brecht Van Lommel) (3.1.7.0)
  - *iff*: Handle non-zero origin, protect against buffer overflows [#4925](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4925) (3.1.7.0)
  - *jpeg-xl*: Correctly set Quality for JPEG XL [#4933](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4933) (3.1.7.0)
  - *api/docs*: Fix IBA::set_pixels declaration and docs [#4926](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4926) (3.1.7.0)
  - *win*: Address Windows crashes from issue 4641 [#4914](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4914) (3.1.7.0)
  - *fix*: Uninitialized value revealed by clang-21 warning [#4940](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4940) (3.1.7.0)
  - *build/deps*: Additional auto-build capabilities for dependencies that are not found: GIF library [#4921](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4921) (by Valery Angelique), OpenJPEG [#4911](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4911) (by Danny Greenstein) (3.1.7.0)
  - *build*: Allow auto-build of just required packages [#4927](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4927) (3.1.7.0)
  - *build*: Make dependency report more clear about what was required [#4929](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4929) (3.1.7.0)
  - *ci*: Python wheel building improvements: use ccache [#4924](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4924) (by Larry Gritz), unbreak wheel release + other enhancements pt 1 [#4937](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4937) (by Zach Lewis) (3.1.7.0)
  - *ci*: Drop deprecated macos-13 (intel) platform, add macos-15-intel [#4930](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4930) (3.1.7.0)
  - *ci*: Try to avoid ffmpeg install failures [#4936](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4936) (3.1.7.0)
  - *ci*: Simplify ci workflow by using build-steps for old aswf containers, too [#4932](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4932) (3.1.7.0)
  - *ci*: We were not correctly setting fmt version from job options [#4939](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4939) (3.1.7.0)
  - *tests*: Update ref images for heif [#4941](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4941) (3.1.7.0)
  - *docs*: Update/correct explanation of "openexr:core" attribute, and typo fixes [#4943](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4943) (3.1.7.0)


Release 3.1.6.2 (Oct 3, 2025) -- compared to 3.1.6.1
----------------------------------------------------
  - *oiioversion.h*: Restore definition of `OIIO_NAMESPACE_USING` macro [#4920](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4920)


Release 3.1 (Oct 2, 2025) -- compared to 3.0.x
-----------------------------------------------------
- Beta 1: Aug 22, 2025
- Beta 2: Sep 19, 2025
- Release candidate 1: Sep 27, 2025
- Full release, v3.1.6.1: Oct 2, 2025

**Executive Summary / Highlights:**
  - New image file support: Ultra HDR (HDR images in JPEG containers).
  - oiiotool new commands: `--layersplit`, `--pastemeta`, `--demosaic`,
    `--create-dir` and new expression expansion tokens: `IS_CONSTANT`,
    `IS_BLACK`, `SUBIMAGES`.
  - New IBA image processing functions: `scale()`, `demosaic()`.
  - New 2-level namespace scheme that we hope will make it possible in the
    future for our annual releases to NOT need to break backward ABI
    compatibility.
  - Support in Python for `ImageBuf._repr_png_` method allows use of OIIO
    inside [Jupyter Notebooks](https://jupyter.org/) to display computed
    images.
  - Color management improvements: Conform to Color Interchange Forum and
    OpenEXR new conventions for naming and specifying color spaces. PNG,
    HEIC, and ffmpeg/video files now support reading CICP metadata.

### New minimum dependencies and compatibility changes:
* *Python*: 3.9 minimum (from 3.7) [#4830](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4830) (3.1.4.0)
* *OpenColorIO*: 2.3 minimum (from 2.2) [#4865](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4865) (3.1.4.0)

### ⛰️  New features and public API changes:
* *New image file format support:*
    - *jpeg*: Support reading Ultra HDR images [#4484](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4484) (by Loïc Vital) (3.1.0.0/3.0.1.0)
* *oiiotool new features and major improvements*:
    - New expression eval tokens: `IS_CONSTANT`, `IS_BLACK` [#4610](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4610) (by Lydia Zheng) (3.1.1.0); `SUBIMAGES` [#4804](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4804) (3.1.3.0)
    - `--layersplit`, new command to split layers [#4591](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4591) (by Loïc Vital) (3.1.1.0)
    - `--pastemeta` now takes additional modifiers that allows options for merging rather than rewriting, and is able to copy only a subset of the metadata specified by a regex. [#4672](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4672) [#4674](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4674) [#4676](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4676) (3.1.1.0)
    - `--demosaic` add X-Trans demosaicing [#4579](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4579) (by Anton Dukhovnikov) (3.1.1.0)
    - `--render_text` new modifiers `measure=` and `render=` can
      be used to measure the size of rendered text without drawing it.` [#4681](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4681) (3.1.3.0)
    - `--create-dir` flag creates directories needed by `-o`
      if they doesn't already exist [#4762](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4762) (by Dharshan Vishwanatha) (3.1.3.0)
    - `--eraseattrib` new modifier `:fromfile=1` reads from a file
      to get a list of patterns to specify the attributes to erase. [#4763](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4763) (by Lydia Zheng) (3.1.3.0)
    - *oiiotool*: Allow easy splitting of subimages by name [#4874](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4874) (3.1.5.0)
* *Command line utilities*:
    - *iv*: Implement files drag and drop into an iv window [#4774](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4774) (by Aleksandr Motsjonov) (3.1.3.0)
    - *iv*: Area probe [#4767](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4767) (by Danielle Imogu) (3.1.3.0)
    - *iv*: Add min/max/avg and sizing to pixel closeup view [#4807](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4807) (by Aleksandr Motsjonov) (3.1.4.0)
* *ImageBuf/ImageBufAlgo*:
    - New `ImageBuf::merge_metadata()`: merges one IB's metadata into another's without deleting the metadata already present. It can also filter which metadata are copied using a regex. [#4672](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4672) (3.1.1.0)
    - New `ImageBufAlgo::scale()`: scales all channels of a multi-channel image by the single channel of a second image. [#4541](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4541) (by Anton Dukhovnikov) (3.1.0.0/3.0.1.0)
    - `ImageBufAlgo::demosaic()` added support for X-Trans demosaicing [#4579](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4579) (by Anton Dukhovnikov) (3.1.1.0)
* *APIs moving to `span` and `image_span`*:
  Add API calls using `span` and `image_span` as the preferred alternative for
  the historical calls that took raw pointers and spans to designate buffers
  to read from or write into.
    - *image_span.h*: Add `image_span` template, deprecate image_view [#4703](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4703) [#4784](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4784) (3.1.3.0)
    - *ImageInput / ImageOutput*: [#4669](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4669) (3.1.1.0) [#4727](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4727) [#4748](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4748) (3.1.3.0)
    - *ImageCache/TextureSystem*: [#4783](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4783) (3.1.3.0) [#4838](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4838) (3.1.4.0)
    - *ImageBuf*: [#4814](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4814) (3.1.3.0) [#4827](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4827) (3.1.4.0)
* *ImageCache/TextureSystem*:
    - *maketx*: Add maketx flags to increase feature parity with txmake [#4841](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4841) (by Scott Milner) (3.1.4.0)
* New global attribute queries via OIIO::getattribute():
    - Added queries for available font families and styles [#4523](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4523) (by peterhorvath111) (3.1.0.0/3.0.1.0)
    - *api*: Add global attribute `imageinput:strict` [#4560](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4560) (3.1.0.0)
* Miscellaneous API changes:
    - *api*: Make a 2-level namespace scheme [#4567](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4567) (by Larry Gritz) [#4603](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4603) (by Brecht Van Lommel) (3.1.1.0) [#4869](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4869) (3.1.5.0)
    - *api*: ImageSpec::scanline_bytes, tile_bytes, image_bytes [#4631](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4631) (3.1.1.0)
    - *python*: ImageBuf `_repr_png_` method added, which allows use of
      ImageBuf in [Jupyter Notebooks](https://jupyter.org/) as a displayable object. [#4753](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4753) (by Oktay Comu) (3.1.3.0)
    - *python*: Add python stub files [#4692](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4692) (by Chad Dombrova) (3.1.3.0)
    - *api*: Add new ImageInput::supports() query: "mipmap" [#4800](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4800) (3.1.3.0)
* Color management changes
    - *color mgmt*: Don't assume unlabeled OpenEXR files are lin_rec709 [#4840](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4840) (3.1.4.0)
    - *color mgmt*: Color space renaming to adhere to CIF conventions [#4860](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4860) (3.1.4.0)
    - Ability to read CICP metadata from PNG [#4746](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4746) (by Zach Lewis) (3.1.5.0), HEIC [#4880](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4880) (by Brecht Van Lommel) (3.1.5.0), and video files/ffmpeg [#4882](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4882) (by Brecht Van Lommel) (3.1.5.0).


### 🚀  Performance improvements:
  - *perf*: IBA::unsharp_mask() speed and memory optimization [#4513](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4513) (by Vlad (Kuzmin) Erium) (3.1.0.0/3.0.1.0)
  - *perf*: Oiiotool --line --text --point --box speedups [#4518](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4518) (3.1.0.0/3.0.1.0)
  - *perf*: Jpeg2000 valid_file implementation, much faster than trying to open [#4548](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4548) (by Aras Pranckevičius) (3.1.0.0/3.0.1.0)
  - *perf*: Faster utf8<->utf16 conversion on Windows [#4549](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4549) (by Aras Pranckevičius) (3.1.0.0/3.0.1.0)
  - *perf*: Speed up `maketx --envlatl` when multithreaded by over 10x. [#4825](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4825)
  - *perf*: Speed up OpenEXR non-core header read time [#4832](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4832)

### 🐛  Fixes and feature enhancements:
  - *oiiotool*: Better handling of wildcards that match no files [#4627](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4627) (3.1.1.0)
  - *oiiotool*: Invalid loop bound when appending mipmap textures using oiiotool [#4671](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4671) (by Basile Fraboni) (3.1.1.0)
  - *oiiotool*: -i:native=1, fix --native behavior, fix convert datatype [#4708](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4708) (3.1.3.0)
  - *oiiotool*: Fixes to --missingfile behavior [#4803](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4803) (3.1.3.0)
  - *oiiotool*: Allow thread control for --parallel-frames [#4818](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4818) (3.1.3.0)
  - *oiiotool*: Use normalized path when creating wildcard path pattern [#4904](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4904) (by Jesse Yurkovich) (3.1.6.0)
  - *oiiotool*: Ignore empty subimage(s) when calculating non-zero region [#4909](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4909) (by Carine Touraille) (3.1.6.0)
  - *color mgmt*: Support OCIO Viewing Rules, other OCIO-related improvements [#4780](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4780) (by zachlewis) (3.1.3.0)
  - *iv*: Fix crash on .DS_Store; fix uppercase extensions [#4764](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4764) (by Anton Dukhovnikov) (3.1.3.0)
  - *iv*: Do not resize on open and other zoom fixes [#4766](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4766) (by Aleksandr Motsjonov) (3.1.3.0)
  - *iv*: Bug fix for iv window losing focus on mac on startup [#4773](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4773) (by Aleksandr Motsjonov) (3.1.3.0)
  - *iv*: Use screen pixel ratio to render sharp text in pixel view tool [#4768](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4768) (by Aleksandr Motsjonov) (3.1.3.0)
  - *IBA*: IBA:demosaic add white balancing [#4499](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4499) (by Anton Dukhovnikov) (3.1.0.0/3.0.1.0)
  - *IBA*: IBA::demosaic - fix roi channels [#4602](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4602) (by Anton Dukhovnikov) (3.1.1.0)
  - *IBA*: Add 'auto' value for all options of `IBA::demosaic()` [#4786](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4786) (by Anton Dukhovnikov) (3.1.3.0)
  - *ImageBuf*: IB::pixeltype() did not always return the right value [#4614](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4614) (3.1.1.0)
  - *ImageBuf*: Fix bug in ImageBuf construction from ptr + neg strides [#4630](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4630) (3.1.1.0)
  - *ImageBuf*: Better errors for nonexistent subimages/mips [#4801](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4801) (3.1.3.0)
  - *ImageInput*: Incorrect IOProxy logic related to valid_file [#4839](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4839) (3.1.4.0)
  - *python*: Disable loading Python DLLs from PATH by default on Windows [#4590](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4590) (by zachlewis) (3.1.1.0)
  - *python*: Fix handle leak [#4685](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4685) (3.1.3.0)
  - *python*: IBA.demosaic had GIL release in wrong spot [#4777](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4777) (3.1.3.0)
  - *python*: Python ImageBuf.init_spec did not return correct value [#4805](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4805) (3.1.3.0)
  - *python*: Got strides wrong passing 2D numpy pixel array [#4843](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4843) (3.1.4.0)
  - *exr*: Allow an empty "name" metadata to be read [#4528](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4528) [#4536](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4536) (3.1.0.0/3.0.1.0)
  - *exr*: Avoid integer overflow for large deep exr slice strides [#4542](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4542) (3.1.0.0/3.0.1.0)
  - *exr*: Fill in OpenEXR lineOrder attribute when reading [#4628](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4628) (by vernalchen) (3.1.1.0)
  - *exr*: Did not properly allocate 'missingcolor' vector [#4751](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4751) (3.1.3.0)
  - *exr*: Not honoring 'missingcolor' for scanline files [#4757](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4757) (3.1.3.0)
  - *ffmpeg*: FFmpeg incorrectly set zero oiio:BitsPerSample [#4885](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4885) (by Brecht Van Lommel) (3.1.5.0)
  - *ffmpeg*: Add ability to read CICP metadata [#4882](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4882) (by Brecht Van Lommel) (3.1.5.0)
  - *gif*: Gif output didn't handle FramesPerSecond attribute correctly [#4890](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4890) (3.1.5.0)
  - *heic*: Read and write of CICP and support for bit depth 10 and 12 [#4880](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4880) (by Brecht Van Lommel) (3.1.5.0)
  - *ico*: More robust to corrupted ICO files [#4625](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4625) (3.1.1.0)
  - *iff*: Improved IFF support reading and writing z buffers [#4673](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4673) (by Mikael Sundell) (3.1.3.0)
  - *jpeg*: Support encoding/decoding arbitrary metadata as comments [#4430](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4430) (by Lukas Stockner) (3.1.0.0/3.0.1.0)
  - *jpeg-2000*: Write .j2c by adding HTJ2K Encoding using the OpenJPH library. [#4699](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4699) (by Sam Richards) (3.1.3.0)
  - *png*: Alpha premultiplication adjustment and attribute [#4585](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4585) (3.1.1.0)
  - *png*: Increase allowed width/height limit [#4655](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4655) (by Jesse Yurkovich) (3.1.1.0)
  - *png*: CICP metadata support for PNG [#4746](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4746) (by Zach Lewis) (3.1.5.0)
  - *pnm*: Broken pgm having memory access error [#4559](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4559). Fixes CVE-2024-55194. (3.1.0.0)
  - *psd*: Perform endian byteswap on correct buffer area for PSD RLE [#4600](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4600) (by Jesse Yurkovich) (3.1.1.0)
  - *psd*: ICC profile reading improvements, especially for PSD [#4644](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4644) (3.1.1.0)
  - *psd*: Updated tag recognition for psb [#4663](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4663) (by Lydia Zheng) (3.1.1.0)
  - *raw*: Fix channel layout [#4516](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4516) (by Anton Dukhovnikov) (3.1.0.0/3.0.1.0)
  - *raw*: Add black level and BPS metadata [#4601](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4601) (by Anton Dukhovnikov) (3.1.1.0)
  - *raw*: Add `raw:ForceLoad` ImageInput configuration hint [#4704](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4704) (by Anton Dukhovnikov) (3.1.3.0)
  - *raw*: Add thumbnail support to the raw input plugin [#4887](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4887) (by Anton Dukhovnikov) (3.1.5.0)
  - *rla*: More robust to corrupted RLA files that could overrun buffers [#4624](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4624) (3.1.1.0)
  - *sgi*: Fix valid_file to properly swap bytes on little-endian platforms [#4697](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4697) (by Jesse Yurkovich) (3.1.3.0)
  - *tiff*: The default value for bitspersample should be 1 [#4670](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4670) (by vernalchen) (3.1.1.0)
  - *webp*: Respect the `oiio:UnassociatedAlpha` attribute [#4770](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4770) (by Jesse Yurkovich) (3.1.3.0)
  - *webp*: Allow finer grained control over WEBP compression settings [#4772](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4772) (by Jesse Yurkovich) (3.1.3.0)
  - *webp*: Support reading/writing the ICCProfile attribute [#4878](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4878) (by Jesse Yurkovich) (3.1.5.0)
  - *various formats*: Detect invalid ICC profile tags [#4557](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4557) [#4561](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4561) (3.1.0.0)
  - *various formats*: IPTC fields have length limits [#4568](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4568) (3.1.0.0)

### 🔧  Internals and developer goodies
  - *int*: Some LoggedTimer instances lacked a variable name [#4571](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4571) (3.1.0.0)
  - *int*: Various internal fixes to address Sonar and other warnings [#4577](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4577) (3.1.0.0)
  - *int*: No longer need OIIO_INLINE_CONSTEXPR macro [#4607](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4607) (3.1.1.0)
  - *int*: Get rid of some compiler symbols no longer needed [#4606](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4606) (3.1.1.0)
  - *int*: Switch to spans for some exif manipulation, fixing warnings [#4689](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4689) (3.1.1.0)
  - *int*: Rearrange initialize_cuda() for better err check, no warn [#4726](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4726) (3.1.3.0)
  - *int*: Experimental default_init_allocator and default_init_vector [#4677](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4677) (3.1.3.0)
  - *int*: Address some nitpick sonar warnings about TileID initialization [#4722](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4722) (3.1.3.0)
  - *int*: Address safety warnings in pvt::append_tiff_dir_entry [#4737](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4737) (3.1.3.0)
  - *int*: ImageInput/ImageOutput did not set per-file threads correctly [#4750](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4750) (3.1.3.0)
  - *int/iv*: Add raw string syntax modifier for VSCode and Cursor to understand its glsl [#4796](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4796) (by Aleksandr Motsjonov) (3.1.3.0)
  - *int/iv*: Use R"()" syntax for glsl shader strings for better readability [#4795](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4795) (by Aleksandr Motsjonov) (3.1.3.0)
  - *int*: ImageOutput::check_open logic was flawed [#4779](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4779) (3.1.3.0)
  - *int*: Switch to posix_spawnp for macOS background launch to enable PATH lookup [#4834](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4834) (by Mikael Sundell) (3.1.4.0)
  - *fix*: Gamma precision improvements [#5038](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5038) (by Lumina Wang) (3.2.0.0, 3.1.11.0)
  - *fix*: Fix UB-sanitizer warning about alignment [#5097](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5097) (3.2.0.1, 3.1.12.0)
  - *fix*: Catch exceptions in print-uncaught-messages destructor [#5103](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5103) (3.2.0.1, 3.1.12.0)
  - *fix*: Enhanced exception safety for our use of OpenColorIO [#5114](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5114) (3.2.0.1, 3.1.12.0)
  - *fix*: Fix possible fmt exceptions where we might have passed null string [#5115](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5115) (3.2.0.1, 3.1.12.0)
  - *fix*: Relax OpenColorIO exception handling: distinguish serious errors (bad config, failed processor) from benign failures (unknown role/colorspace) [#5164](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5164) (3.2.0.1, 3.1.13.0)
  - *filesystem.h*: Filesystem::getline() [#4569](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4569) (3.1.1.0)
  - *fmath.h*: Add span-based bit_unpack() utility [#4723](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4723) (3.1.3.0)
  - *fmath.h*: Renaming and fixing of shuffle template [#4739](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4739) (3.1.3.0)
  - *paramlist.h*: ParamValue as_span, as_cspan (3.1.1.0)
  - *simd.h*: `simd.h` didn't treat Windows ARM64EC as ARM, so an `/arm64EC` build took the wrong SIMD path; patch the `_M_ARM64` guard blocks to also match `_M_ARM64EC`, switching such builds onto the NEON path. [#5369](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5369) (by @wayne-arnold-adsk)
  - *span.h*: span_memcpy is a safer memcpy when you know the span boundaries [#4597](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4597) (3.1.1.0)
  - *span.h*: Only allow span-from-array if array for compatible size [#4656](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4656) (3.1.1.0)
  - *span.h*: OIIO::span improvements [#4667](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4667) (3.1.1.0)
  - *span.h*: Eliminate needless definitions of std::size [#4652](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4652) (3.1.1.0)
  - *sysutil.h*: Improve the implementation of Sysutil::put_in_background on macOS [#4640](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4640) (by Mikael Sundell) (3.1.1.0)
  - *typedesc.h*: Tidying of type trait templates [#4705](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4705) (3.1.3.0)

### 🏗  Build/test/CI and platform ports:
* CMake build system and scripts:
    - *build*: Python wheel building workflow [#4428](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4428) (by zachlewis) (3.1.1.0), [#4633](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4633) (3.1.1.0), [#4820](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4820) (3.1.3.0), [#4617](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4617) (3.1.1.0), [#4668](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4668) (3.1.1.0), [#4675](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4675) (3.1.1.0), [#4855](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4855) (by Zach Lewis) (3.1.5.0), [#4867](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4867) (3.1.5.0)
    - *build*: C++23 support [#4844](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4844) (3.1.4.0)
    - *build*: Add hardening options [#4538](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4538) (3.1.0.0/3.0.1.0)
    - *build*: Use target_compile_options (fixes a LibRaw build issue) [#4556](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4556) (by Don Olmstead) (3.1.0.0)
    - *build*: Recent change broke when using non-Apple clang on Apple [#4596](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4596) (3.1.1.0)
    - *build*: Fix recently broken rpath setting [#4618](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4618) (3.1.1.0)
    - *build*: Improve OpenJpeg version detection. [#4665](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4665) (by jreichel-nvidia) (3.1.1.0)
    - *build*: Ensure python-based builds use maj.min.patch SO versioning [#4634](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4634) (by zachlewis) (3.1.1.0)
    - *build*: Better disabling of work when USE_PYTHON=0 [#4657](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4657) (3.1.1.0)
    - *build*: Bump auto-build libdeflate to 1.23 to avoid AVX512 not available errors [#4679](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4679) (by LI JI) (3.1.1.0)
    - *build*: Cmake 4.0 compatibility [#4686](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4686) [#4688](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4688) (3.1.1.0)
    - *build*: Make sure the CHANGES-2.x.md makes it into the installation [#4611](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4611) (3.1.1.0)
    - *build*: Address Robin-map vs CMake 4.0 compatibility [#4701](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4701) (3.1.3.0)
    - *build*: Fix broken OIIO_SITE customization [#4709](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4709) (3.1.3.0)
    - *build*: Restore OIIO_AVX512ER_ENABLED preprocessor symbol [#4735](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4735) (3.1.3.0)
    - *build*: Address compiler warnings [#4724](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4724) (3.1.3.0)
    - *build*: Fix furo requirement after recently breaking docs [#4743](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4743) (3.1.3.0)
    - *build*: Clean up Windows compilation warnings [#4706](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4706) (3.1.3.0)
    - *build*: Fix typo related to finding ccache [#4833](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4833) (3.1.4.0)
    - *build*: Clean up obsolete logic for old compilers [#4849](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4849) (3.1.5.0)
    - *build*: Update autobuild defaults for some dependencies [#4910](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4910) (3.1.6.1)
* Dependency and platform support:
    - *build(OCIO)*: Support static OCIO self-builds [#4517](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4517) (by zachlewis) (3.1.0.0/3.0.1.0)
    - *build(PNG)*: Add build recipe for PNG [#4423](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4423) (by zachlewis) (3.1.0.0/3.0.1.0); PNG auto-build improvements [#4835](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4835) (3.1.4.0)
    - *deps(cmake)*: Fix build_cmake.bash script for aarch64, bump its default version [#4581](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4581) (3.1.1.0)
    - *deps(dcmtk)*: Fix new dcmtk 3.6.9 vs C++ warning [#4698](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4698) (3.1.3.0)
    - *deps(ffmpeg)*: Ffmpeg 8 support [#4870](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4870) (3.1.5.0)
    - *deps(ffmpeg)*: Replace deprecated and soon removed avcodec_close with avcodec_free_context [#4837](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4837) (by Vlad Erium) (3.1.4.0)
    - *deps(fmt)*: Fix failed test with old fmt [#4758](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4758) (3.1.3.0)
    - *deps(fmt)*: Fix fmt throwing behavior warnings [#4730](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4730) (3.1.3.0)
    - *deps(freetype)*: Test freetype 2.14 and document that it works [#4876](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4876) (3.1.5.0)
    - *deps(freetype)*: Update ref image for slightly changed freetype accents [#4765](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4765) (3.1.3.0)
    - *deps(jpeg2000)*: Update jpeg2000input.cpp to include cstdarg [#4836](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4836) (by Peter Kovář) (3.1.4.0)
    - *deps(libheif)*: Add new ref output for libheif updates [#4525](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4525) (3.1.0.0/3.0.1.0)
    - *deps(libheif)*: Use get_plane2 introduced by libheif 1.20.2 [#4851](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4851) (by toge) (3.1.4.0)
    - *deps(libraw)*: Fix libraw definitions (again) [#4588](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4588) (3.1.1.0)
    - *deps(libultrahdr)*: Detect libultrahdr version and enforce minimum of 1.3 [#4729](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4729) (3.1.3.0)
    - *deps(OCIO)*: Raise OpenColorIO minimum to 2.3 (from 2.2) [#4865](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4865) (3.1.4.0)
    - *deps(openexr)*: OpenEXR 3.4 supports two compression types for HTJ2K [#4871](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4871) (by Todica Ionut) (3.1.5.0)
    - *deps(openexr)*: Several OpenEXR and OpenJPH build related fixes [#4875](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4875) (3.1.5.0)
    - *deps(openjph)*: Fix openjph target use [#4894](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4894) (3.1.5.0)
    - *deps(openvdb)*: Look for boost headers for OpenVDBs older than 12 [#4873](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4873) (by Alex Fuller) (3.1.5.0)
    - *deps(python)*: Raise minimum supported Python from 3.7 to 3.9 [#4830](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4830) (3.1.4.0)
    - *deps(opencolorio)*: Support for OpenColorIO 2.5 [#4916](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4916) (3.1.6.1)
    - *windows*: Include Windows version information on produced binaries [#4696](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4696) (by Jesse Yurkovich) (3.1.3.0)
    - *windows*: Propagate CMAKE_MSVC_RUNTIME_LIBRARY [#4842](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4842) (3.1.4.0)
    - *windows + ARM64*: Add arm_neon.h include on Windows ARM64 with clang-cl [#4691](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4691) (by Anthony Roberts)
    - *NetBSD*: Fix build on NetBSD [#4857](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4857) (by Thomas Klausner) (3.1.4.0)
    - *build*: Fix some build issues encountered on a musl libc system [#4903](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4903) (by omcaif) (3.1.6.0)
* Testing and Continuous integration (CI) systems:
    - *tests*: Improve Ptex testing [#4573](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4573) (3.1.1.0)
    - *tests*: Better testing coverage of null image reader/writer [#4578](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4578) (3.1.1.0)
    - *tests*: At long last, set up a softimage reading test (3.1.1.0)
    - *tests*: Additional ref output for jpeg-corrupt test [#4595](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4595) (3.1.1.0)
    - *ci*: Increased the macos timeout slightly to fix spurious failures [#4526](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4526) (3.1.0.0/3.0.1.0)
    - *ci*: Don't rebuild docs in CI when only CMakeLists.txt changes [#4539](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4539) (3.1.0.0/3.0.1.0)
    - *ci*: Fix broken CI for ASWF 2021 and 2022 containers [#4543](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4543) (3.1.0.0/3.0.1.0)
    - *ci*: Refactor using a single steps workflow [#4545](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4545) (3.1.0.0)
    - *ci*: Fixups of analysis workflow [#4572](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4572) (3.1.0.0)
    - *ci*: Upgrade to newer actions [#4570](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4570) (3.1.1.0)
    - *ci*: Test and document support for WebP 1.5 and fmt 11.1 [#4574](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4574) (3.1.1.0)
    - *ci*: Only pass build-steps the secrets it needs [#4576](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4576) (3.1.1.0)
    - *ci*: Fix Windows 2019 CI -- make python version match the runner [#4592](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4592) (3.1.1.0)
    - *ci*: CI testing of new dependency releases: fmt 11.1.2 [#4593](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4593), various [#4683](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4683) (3.1.1.0), pugixml versions [#4594](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4594) (3.1.1.0), pybind11 3.0.0 [#4828](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4828) (3.1.4.0), webp and openexr [#4861](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4861) (3.1.4.0)
    - *ci*: Allow special branch names to prune CI jobs [#4604](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4604) (3.1.1.0)
    - *ci*: Unbreak broken CI (mostly broken by random GH runner changes): scorecard workflow [#4605](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4605) (3.1.1.0)
    - *ci*: Switch to using ARM-native linux runners [#4616](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4616) (by zachlewis) (3.1.1.0)
    - *ci*: Add `numpy` as a runtime requirement [#4638](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4638) (by zachlewis) (3.1.1.0)
    - *ci*: Move away from soon-to-be-deprecated ubuntu-20.04 GHA runner [#4636](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4636) (3.1.1.0)
    - *ci*: For docs workflow, lock down versions and speed up [#4646](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4646) (3.1.1.0)
    - *ci*: Improved clang-format CI task [#4647](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4647) (3.1.1.0)
    - *ci*: Add numpy as a runtime requirement [#4654](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4654) (by zachlewis) (3.1.1.0)
    - *ci*: Update libPNG address and version for ci & autobuild [#4659](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4659) (3.1.1.0)
    - *ci*: Step naming adjustments [#4658](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4658) (3.1.1.0)
    - *ci*: Save time by not checking out entire project history [#4731](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4731) (3.1.3.0)
    - *ci*: New variants for VFXP 2025, Windows 2025 [#4744](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4744) (3.1.3.0)
    - *ci*: Bump abi_check standard after ImageOutput changes [#4747](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4747) (3.1.3.0)
    - *ci*: Upload fixed python stubs as an artifact in CI  [#4754](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4754) (by Chad Dombrova) (3.1.3.0)
    - *ci*: Update ref output to compensate for GitHub windows drive changes [#4761](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4761) (3.1.3.0)
    - *ci*: Pkg config libdir fix [#4775](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4775) (by Scott Wilson) (3.1.3.0)
    - *ci*: Add facility for benchmarking as part of CI [#4745](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4745) (3.1.3.0)
    - *ci*: Add Linux ARM test [#4749](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4749) (3.1.3.0)
    - *ci*: Update linux arm clang reference output [#4782](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4782) (3.1.3.0)
    - *ci*: For python stub generation, lock pybind11 to pre-3.0 [#4831](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4831) (3.1.4.0)
    - *ci*: Add a VFX Platform 2026 CI job [#4856](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4856) (3.1.4.0)
    - *ci*: Lock down to ci-oiio container with correct llvm components [#4859](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4859) (3.1.4.0)
    - *ci*: Try to fix Sonar workflow by switching to compile-commands for sonar [#4879](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4879) (by vvalderrv) (3.1.5.0)
    - *ci*: Fix analysis workflow configuration [#4881](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4881) (3.1.5.0)
    - *ci*: Better spread of libpng versions we test against [#4883](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4883) (3.1.5.0)
    - *ci*: More Sonar scan workflow fixes [#4902](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4902) (by vvalderrv) (3.1.6.0)
    - *ci*: Add more exceptions to when we test docs building [#4899](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4899) (3.1.6.0)
    - *ci*: Require all dependencies, with explicit exceptions [#4898](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4898) (3.1.6.0)

### 📚  Notable documentation changes:
  - *docs*: Clarify 'copy_image' example [#4522](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4522) (3.1.0.0/3.0.1.0)
  - *docs*: Update some old links to our new vanity URLs [#4533](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4533) (3.1.0.0/3.0.1.0)
  - *docs*: Quickstart guide [#4531](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4531) (3.1.0.0/3.0.1.0)
  - *docs*: First stab at an archiecture overview [#4530](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4530) (3.1.0.0/3.0.1.0)
  - *docs*: Fix typo in oiiotool's gradient fill argument [#4589](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4589) (by Loïc Vital) (3.1.1.0)
  - *docs*: Argparse documentation/comments typos [#4612](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4612) (3.1.1.0)
  - *docs*: Correct the type for BMP x/y density [#4695](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4695) (by Campbell Barton) (3.1.3.0)
  - *docs*: Specify the units for DPX scanned size [#4694](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4694) (by Campbell Barton) (3.1.3.0)
  - *docs*: INSTALL.md reset updated minimum dependencies from 3.0 [#4700](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4700) (3.1.3.0)
  - *docs*: Online docs improvements, mostly formatting [#4736](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4736) (3.1.3.0)
  - *docs*: Update Windows build instructions to rely on deps auto-build [#4769](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4769) (3.1.3.0)
  - *docs*: Correct docs and type of "resident_memory_used_MB" attribute [#4824](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4824) (3.1.4.0)
  - *docs/python*: Add type hints to Python docs and tests [#4908](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4908) (by Connie Chang) (3.1.6.0)

### 🏢  Project Administration
  - *admin*: Code review guidelines and tips [#4532](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4532) (3.1.0.0/3.0.1.0)
  - *admin*: Document how to make signed release tags [#4529](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4529) (3.1.0.0/3.0.1.0)
  - *admin*: Sign release artifacts [#4580](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4580) (3.1.0.0)
  - *admin*: Document Python Wheel completed in roadmap [#4620](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4620) (by Todica Ionut) (3.1.1.0)
  - *admin*: Add ".vs" to .gitignore [#4645](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4645) (3.1.1.0)
  - *admin*: Set up .gitattributes file [#4648](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4648) (3.1.1.0)
  - *admin*: Update SECURITY to reflect that 2.5 only gets critical fixes now [#4829](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4829)
  - *admin*: Adjust license notices of A2-only source [#4884](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4884) (3.1.5.0)

### :handshake: Contributors

During the course of development of 3.1 (since splitting from the 3.0 branch),
OpenImageIO has had 40 unique contributors, of which 15 (indicated by an
asterisk) had not previously contributed to the project.

|                         |                     |                      |
| ----------------------- | ------------------- | -------------------- |
| Aleksandr Motsjonov (*) | Alex Fuller (*)     | Anthony Roberts (*)  |
| Anton Dukhovnikov       | Aras Pranckevičius  | Basile Fraboni       |
| Brecht Van Lommel       | Campbell Barton (*) | Carine Touraille (*) |
| Chad Dombrova           | Connie Chang (*)    | Danielle Imogu (*)   |
| Dharshan Vishwanatha    | Don Olmstead (*)    | Jesse Yurkovich      |
| Joachim Reichel         | Jonathan Brown      | kaarrot              |
| Larry Gritz             | LI JI (*)           | Loïc Vital           |
| Lukas Stockner          | Lydia Zheng         | Mikael Sundell       |
| Oktay Comu (*)          | omcaif (*)          | Peter Kovář          |
| Peter Horvath           | pfranz              | Rui Chen (*)         |
| Sam Richards            | Scott Milner (*)    | Scott Wilson         |
| Thomas Klausner (*)     | Todica Ionut        | toge                 |
| Vanessa Valderrama (*)  | Vernal Chen         | Vlad (Kuzmin) Erium  |
| Zach Lewis              |                     |                      |


---
---


Release 3.0.21.0 (Aug 1, 2026) -- compared to 3.0.20.0
---------------------------------------------------------
  - *cineon*: Validate bit depth against libcineon's supported set, rejecting corrupt files with unsupported bit depths before they crash the vendored library. [CVE-2026-63638](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-9hxv-jvgr-3x8g) Fixed by [#5283](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5283)
  - *dpx*: Detect corrupt userbuf size and guard against integer multiply overflow. [advisory](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-47p9-qfhp-hh3p) [#5271](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5271)
  - *exr*: Fix out-of-bounds write when reading partial edge tiles of a tiled EXR whose dimensions aren't a multiple of the tile size. [CVE-2026-63422](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-xh5r-whph-qmc5) Fixed by Fixed by [#5295](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5295)
  - *gif*: Handle empty error from gif_lib. [#5269](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5269)
  - *gif*: Preserve RGB values of transparent pixels instead of zeroing them. [#5188](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5188) (by @adskWangl / Lumina Wang)
  - *gif*: Address corrupt files with bad resolutions and integer overflow. [#5257](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5257)
  - *gif,targa*: Avoid int32 overflow in TGA-to-GIF palette-split pixel-count math that could cause a SIGSEGV. [CVE-2026-65969](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-9mwc-fjgj-8wmq) Fixed by [#5292](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5292) [#5293](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5293)
  - *iff*: Detect corrupt chunk sizes, flags, and channel configurations. [CVE-2026-63419](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-w6wc-gcf4-5pj2) Fixed by [#5268](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5268)
  - *psd*: Identify corruptions of layer resolutions and EOF hit mid-string. [#5259](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5259)
  - *psd*: Fix indexed-color transparency handling when the transparent palette index is 0. [#5177](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5177) (by @ssh4net / Vlad Erium)
  - *psd*: Detect implausibly large ICC, Exif, or XMP blocks before allocating. [#5288](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5288)
  - *psd*: Guard row interleave bounds on corrupt data. [CVE-2026-63420](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-x877-h4xx-5m5j) Fixed by [#5307](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5307)
  - *psd*: Validate color_mode before the RawColor early return, fixing an out-of-bounds read reachable via the RawColor config attribute on a crafted file. [CVE-2026-63635](https://github.com/AcademySoftwareFoundation/OpenImageIO/security/advisories/GHSA-3c8w-9xvm-r6gf) Fixed by [#5282](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5282)
  - *tiff*: Fix the "tiff:half" hint only applying to the first MIP level. [#5240](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5240) (by @lgritz / Larry Gritz)
  - *opencv*: Support OpenCV 5, add standalone header smoke test. [#5326](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5326) (by @lgritz / Larry Gritz)
  - *admin*: SECURITY.md updates and new CVE assignments. [#5311](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5311) [#5320](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5320) [#5329](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5329)


Release 3.0.20.0 (Jul 1, 2026) -- compared to 3.0.19.1
---------------------------------------------------------
  - *cineon*: More robust to invalid numbers of channels and bit depths; also fixes a channel-naming counter bug and a memory leak in init(). [#5250](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5250)
  - *fits*: Fix stack overflow from recursive header-block reading on corrupt files; convert to an iterative loop with a 10000-header safety limit. [#5248](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5248)
  - *iff*: Fix allocation bug when reading 16 bit RGBA + float z (buffer size did not account for the z channel). CVE-2026-59956 [#5251](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5251)
  - *ci*: Address disabled old node support on aswf-old jobs for OIIO 3.0. [#5278](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5278)
  - *build*: Suppress warnings in fmt library when building on Mac. [#5237](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5237) (by @antond-weta / Anton Dukhovnikov)
  - *docs*: Fix typos in fmath.h comments. [#5222](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5222) (by @luna-y-kim / Luna Kim)


Release 3.0.19.1 (Jun 14, 2026) -- compared to 3.0.19.0
---------------------------------------------------------
  - *build*: Fix build break when auto-build pystring is needed, after it updated to v1.2.0 [#5235](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5235)
  - *admin*: Clarify security policy to explain what qualifies as a vulnerability [#5232](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5232)


Release 3.0.19.0 (Jun 1, 2026) -- compared to 3.0.18.1
---------------------------------------------------------
  - *pnm*: Prevent reader from loading or allocating memory for arbitrarily large non-image files. [#5203](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5203) (by Maxwell Iverson)
  - *jpeg-xl*: Prevent reader from loading or allocating memory for arbitrarily large non-image files. [#5203](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5203) (by Maxwell Iverson)
  - *dicom*: Enforce reasonable resolution limits to guard against corrupt files. [#5167](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5167)
  - *build*: Test building with clang 22.1, fix warnings uncovered. [#5067](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5067)
  - *ci*: Fix broken CI by locking down aswf container for 2023. [#5200](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5200)
  - *tests*: New ref image for libheif 1.22. [#5212](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5212)


Release 3.0.18.1 (May 3, 2026) -- compared to 3.0.18.0
---------------------------------------------------------
  - *dpx*: Several safety fixes for corrupt DPX files: integer overflow protection in buffer size calculations, span-based pointer safety, and use of check_open() for resolution/channel validation [#5170](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5170)


Release 3.0.18.0 (May 1, 2026) -- compared to 3.0.17.0
---------------------------------------------------------
  - *ImageSpec*: `get_string_attribute()` now correctly converts non-string attributes to string [#5161](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5161)
  - *bmp*: Correctly handle the combination of greyscale + RLE compression [#5163](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5163)
  - *dds*: Corruption protection: validate resolution and guard against integer overflow [#5131](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5131)
  - *heif*: Fix incorrect tracking of current subimage [#5166](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5166)
  - *jpeg2000*: Guard against integer overflow in buffer size computation [#5143](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5143)
  - *rla*: Harden against corrupted files [#5153](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5153)
  - *sgi*: Better detection of corrupt RLE info that could overflow [#5141](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5141)
  - *softimage*: Hardening against corrupted input: prevent buffer overruns from corrupt RLE, malformed channel packets, and other invalid data. [#5142](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5142) [#5155](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5155) [#5156](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5156)
  - *targa*: Protection against corrupt, mis-sized palette; fix misunderstanding of non-zero palette start index [#5165](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5165)
  - *tiff*: Care with missing rowsperstrip [#5160](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5160); guard against corrupt XMP blocks with TIFF-related tag names [#5162](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5162)
  - *xmp*: Correctly parse XMP with self-closing `<rdf:Description ... />` elements [#5106](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5106)
  - *build*: Fix Makefile wrapper to properly quote test regex [#5146](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5146)
  - *ci*: Fix CI breakages: fmtlib renamed 'master' to 'main' [#5127](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5127), Mac CI missing jpeg-xl install [#5139](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5139)
  - *admin*: Update security instructions to prefer GitHub security advisory for vulnerability reports [#5149](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5149)


Release 3.0.17.0 (Apr 1, 2026) -- compared to 3.0.16.0
---------------------------------------------------------
  - *IBA*: Handle offset data windows in fillholes_pushpull [#5105](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5105) (3.1.12.0, 3.0.17.0)
  - *texture*: Fix texture overblur with st-blur parameters, remove legacy_texture_blur override [#5071](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5071) [#5080](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5080) (by Pascal Lecocq) (3.1.12.0, 3.0.17.0)
  - *tiff*: Wrong number of values passed to invert_photometric [#5083](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5083)
  - *ImageInput*: check_open fixes and new checks [#5087](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5087) (3.1.12.0, 3.0.17.0)
  - *bmp*: Use check_open to guard against corrupt resolutions [#5086](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5086) (3.1.12.0, 3.0.17.0)
  - *ico*: Various validity checks and error handling for corruptions [#5088](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5088) (3.1.12.0, 3.0.17.0)
  - *psd*: Fixes against corrupt files with better validation [#5089](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5089) (3.1.12.0, 3.0.17.0)
  - *rla*: Lots of additional validity checking and safety [#5094](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5094) (3.1.12.0, 3.0.17.0)
  - *ImageSpec*: metadata_val improved safety [#5096](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5096) (3.1.12.0, 3.0.17.0)
  - *build*: Include idiff in the python wheels we build [#5104](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5104) (3.1.12.0, 3.0.17.0)
  - *ci*: Add CI test for MSVS 2026 [#5060](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5060) (3.1.12.0, 3.0.17.0)
  - *ci*: On Mac Intel CI variant, don't install openvdb, for speed [#5065](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5065) (3.1.12.0, 3.0.17.0)
  - *ci*: Fix broken Mac CI and wheel building by specifying full compiler paths [#5100](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5100) [#5101](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5101) (3.1.12.0, 3.0.17.0)
  - *ci*: Update certificates to be able to install icc [#5122](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5122) (3.1.12.0, 3.0.17.0)
  - *tests*: New ref outputs for heif no-avif, ffmpeg 8.1, and tiff-misc cases [#5079](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5079) [#5099](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5099) [#5112](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5112) (3.1.12.0, 3.0.17.0)
  - *docs*: Fix typos and keep TextureSystem docs in sync with ImageCache [#5093](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5093) [#5085](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5085) (3.1.12.0, 3.0.17.0)
  - *docs*: Fix misstatement about oiiotool `--if` [#5102](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5102) (3.1.12.0, 3.0.17.0)
  - *admin*: Draft and update policy on use of AI coding assistants [#5072](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5072) [#5116](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5116) (3.1.12.0, 3.0.17.0)


Release 3.0.16.0 (Mar 1, 2026) -- compared to 3.0.15.0
-------------------------------------------------------
  - *oiiotool*: Fix expression BOTTOM when there are exactly two images [#5046](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5046)
  - *bmp*: Detect corrupt files where palette doesn't match bpp [#5030](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5030)
  - *tiff*: Fix TIFF output crash for multi-count Exif metadata [#5035](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5035)
  - *windows*: `oiiotool --buildinfo` misreported platform on MSVS [#5027](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5027)
  - *build*: Raise fmt auto-build version to 12.1, handle Windows flags [#5039](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5039)
  - *ci*: Optimize install_homebrew_deps by coalescing installs [#4975](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4975)
  - *ci*: Don't install OpenCV on Mac Intel job variant [#5032](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5032)
  - *ci*: Temporarily disable python stub checking [#5061](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5061)
  - *ci*: Add MacOS 26 (ARM) to the CI lineup [#5059](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5059)
  - *tests*: Add testsuite/heif ref output for libheif 1.21 + avif support [#5031](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5031)
  - *tests*: Adjust test comparision thresholds for Mac ARM [#5026](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5026)


Release 3.0.15.0 (Feb 1, 2026) -- compared to 3.0.14.0
-------------------------------------------------------
  - *heif*: Can not output AVIF when libheif has no HEVC support [#5013](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5013) (by Brecht Van Lommel)
  - *heif*: Error saving multiple images with different bit depths [#5018](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5018) (by Brecht Van Lommel)
  - *webp*: Use correct resolution limits for WebpOutput::open [#5016](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5016) (by Jesse Yurkovich)
  - *ci*: Speed up macos15 intel variant by not installing Qt [#4998](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4998)
  - *ci*: Windows runners switched which python version they had [#5010](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5010)
  - *ci*: Lock bleeding edge to pybind11 latest version [#5024](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/5024)


Release 3.0.14.0 (Jan 1, 2026) -- compared to 3.0.13.0
-------------------------------------------------------
  - *fix(IBA)*: IBA::compare_Yee() accessed the wrong channel [#4976](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4976) (by Pavan Madduri)
  - *ci*: Test against libraw 0.21.5 [#4988](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4988)
  - *ci*: Address tight disk space on GHA runners [#4974](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4974)


Release 3.0.13.0 (Dec 1, 2025) -- compared to 3.0.12.0
-------------------------------------------------------
  - *exif*: Support EXIF 3.0 tags [#4961](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4961)
  - *build*: Disable LERC in libTIFF local build script [#4957](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4957) (by LI JI)
  - *ci*: Fix broken ci, debug and static cases, bump some latest [#4954](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4954)
  - *ci*: Unbreak icc/icx CI [#4958](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4958)


Release 3.0.12.0 (Nov 1, 2025) -- compared to 3.0.11.0
-------------------------------------------------------
  - *iff*: Handle non-zero origin, protect against buffer overflows [#4925](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4925)
  - *jpeg-xl*: Correctly set Quality for JPEG XL [#4933](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4933)
  - *win*: Address Windows crashes from issue 4641 [#4914](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4914)
  - *fix*: Uninitialized value revealed by clang-21 warning [#4940](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4940)
  - *ci*: For python wheel generation, use ccache [#4924](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4924)
  - *ci*: Drop deprecated macos-13 (intel) platform, add macos-15-intel [#4930](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4930)
  - *ci*: We were not correctly setting fmt version from job options [#4939](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4939)


Release 3.0.11.0 (Oct 1, 2025) -- compared to 3.0.10.1
-------------------------------------------------------
  - *oiiotool*: Allow easy splitting output of subimages by name [#4874](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4874)
  - *webp*: Support reading/writing the ICCProfile attribute for WepP files[#4878](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4878) (by Jesse Yurkovich)
  - *gif*: GIF output didn't handle FramesPerSecond attribute correctly [#4890](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4890)
  - *deps*: Test freetype 2.14 and document that it works [#4876](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4876)
  - *deps*: Look for boost headers for OpenVDBs older than 12 [#4873](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4873) (by Alex Fuller)
  - *deps*: Support for OpenColorIO 2.5 [#4916](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4916)


Release 3.0.10.1 (Sep 16, 2025) -- compared to 3.0.10.0
-------------------------------------------------------
  - *ci*: Fix broken python wheel building [#4886](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4886) [#4855](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4855) (by Zach Lewis)
  - *deps*: Several fixes to build against OpenEXR 3.4 and OpenJPH build related fixes [#4875](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4875)


Release 3.0.10.0 (Sep 1, 2025) -- compared to 3.0.9.0
-------------------------------------------------------
  - *exr*: Support for OpenEXR 3.4's new compression types for HTJ2K [#4871](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4871) (by Todica Ionut)
  - *deps*: Ffmpeg 8 support [#4870](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4870)
  - *ci*: Add a VFX Platform 2026 CI job [#4856](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4856)
  - *ci*: Bump webp and openexr for "latest versions" test [#4861](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4861)


Release 3.0.9.1 (Aug 7, 2025) -- compared to 3.0.9.0
-----------------------------------------------------
  - *deps*: C++23 support [#4844](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4844)
  - *deps*: Adapt to libheif 1.20.2 [#4851](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4851) (by toge)


Release 3.0.9.0 (Aug 1, 2025) -- compared to 3.0.8.1
-----------------------------------------------------
  - *maketx*: Add flags to increase feature parity with txmake [#4841](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4841) (by Scott Milner)
  - *perf*: Speed up `maketx --envlatl` when multithreaded by over 10x. [#4825](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4825)
  - *perf*: Speed up OpenEXR non-core header read time [#4832](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4832)
  - *oiiotool*: Allow thread control for --parallel-frames [#4818](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4818)
  - *ImageInput*: Incorrect IOProxy logic related to valid_file [#4839](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4839)
  - *python*: Got strides wrong passing 2D numpy pixel array [#4843](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4843)
  - *ffmpeg*: Replace deprecated and soon removed avcodec_close with avcodec_free_context [#4837](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4837) (by Vlad Erium)
  - *build/python*: For python stub generation, lock pybind11 to pre-3.0 [#4831](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4831)
  - *build*: Fix typo related to finding ccache [#4833](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4833)
  - *build*: PNG auto-build improvements [#4835](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4835)
  - *build*: Propagate CMAKE_MSVC_RUNTIME_LIBRARY [#4842](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4842)
  - *build*: Update jpeg2000input.cpp to include cstdarg [#4836](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4836) (by Peter Kovář)
  - *ci*: Bump 'latest releases' tests to use pybind11 3.0.0 [#4828](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4828)
  - *docs*: Correct docs and type of "resident_memory_used_MB" attribute [#4824](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4824)
  - *admin*: Update SECURITY to reflect that 2.5 only gets critical fixes now [#4829](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4829)


Release 3.0.8.1 (Jul 5, 2025) -- compared to 3.0.8.0
-----------------------------------------------------
  - *build(heif)*: Fixes to build against libheif 1.20 [#4822](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4822) (by Rui Chen)
  - *build*: Wheel upload_pypi step should only run from main repo [#4820](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4820)
  - *ci*: Bump 'latest' test versions [#4819](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4819)


Release 3.0.8.0 (Jul 1, 2025) -- compared to 3.0.7.0
-----------------------------------------------------
  - *oiiotool*: New expression pseudo-metadata term: SUBIMAGES [#4804](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4804)
  - *oiiotool*: Fixes to --missingfile behavior [#4803](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4803)
  - *iv*: Area probe [#4767](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4767) (by Danielle Imogu)
  - *python*: Python ImageBuf.init_spec did not return correct value [#4805](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4805)
  - *fix*: ImageOutput::check_open logic was flawed [#4779](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4779)
  - *int(iv)*: Add raw string syntax modifier for VSCode and Cursor to understand its glsl [#4796](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4796) (by Aleksandr Motsjonov)
  - *int(iv)*: Use R"()" syntax for glsl shader strings for better readability [#4795](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4795) (by Aleksandr Motsjonov)
  - *exr*: Not honoring 'missingcolor' for scanline files [#4757](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4757)
  - *build*: Add arm_neon.h include on Windows ARM64 with clang-cl [#4691](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4691) (by Anthony Roberts)
  - *build*: Adjust pystring finding [#4816](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4816)
  - *build(jxl)*: Use correct cmake variables for the include directories [#4810](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4810) [#4813](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4813)  (by Jesse Yurkovich)
  - *tests*: Remove old test reference output we no longer need [#4817](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4817)
  - *ci*: Remove tests on Windows-2019 GitHub runner [#4793](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4793)
  - *ci*: Various ccache save/restore improvements for CI runs [#4797](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4797)
  - *ci*: Simplify gh-win-installdeps, no more vcpkg [#4809](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4809)
  - *admin*: Remove stale intake documents [#4815](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4815)


Release 3.0.7.0 (Jun 1, 2025) -- compared to 3.0.6.1
-----------------------------------------------------
  - *oiiotool*: `--eraseattrib` new modifier `:fromfile=1` reads from a file
    to get a list of patterns to specify the attributes to erase. [#4763](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4763) (by Lydia Zheng)
  - *oiiotool*: Added `--create-dir` flag to create directories needed by `-o`
    if they doesn't already exist [#4762](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4762) (by Dharshan Vishwanatha)
  - *oiiotool*: -i:native=1, fix --native behavior, fix convert datatype [#4708](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4708)
  - *iv*: Fix crash on .DS_Store; fix uppercase extensions [#4764](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4764) (by Anton Dukhovnikov)
  - *iv*: Do not resize on open and other zoom fixes [#4766](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4766) (by Aleksandr Motsjonov)
  - *iv*: Bug fix for iv window losing focus on mac on startup [#4773](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4773) (by Aleksandr Motsjonov)
  - *iv*: Implement files drag and drop into an iv window [#4774](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4774) (by Aleksandr Motsjonov)
  - *iv*: Use screen pixel ratio to render sharp text in pixel view tool [#4768](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4768) (by Aleksandr Motsjonov)
  - *python*: Add python stub files [#4692](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4692) [#4754](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4754) (by Chad Dombrova)
  - *python*: ImageBuf `_repr_png_` method added, which allows use of
    ImageBuf in [Jupyter Notebooks](https://jupyter.org/) as a displayable object. [#4753](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4753) (by Oktay Comu)
  - *exr*: Did not properly allocate 'missingcolor' vector [#4751](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4751)
  - *exr*: Add `htj2k` as a compression option for OpenEXR. Only works with  OpenEXR 3.4 or higher (or in-progress OpenEXR main). [#4785](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4785) (by Li Ji)
  - *iff*: Improved IFF support reading and writing z buffers [#4673](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4673) (by Mikael Sundell)
  - *webp*: Respect the `oiio:UnassociatedAlpha` attribute [#4770](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4770) (by Jesse Yurkovich)
  - *webp*: Allow finer grained control over WEBP compression settings [#4772](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4772) (by Jesse Yurkovich)
  - *flx/python*: IBA.demosaic had GIL release in wrong spot [#4777](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4777)
  - *fix*: ImageInput/ImageOutput did not set per-file threads correctly [#4750](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4750)
  - *fix*: Address safety warnings in pvt::append_tiff_dir_entry [#4737](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4737)
  - *build*: Fix fmt throwing behavior warnings [#4730](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4730)
  - *build*: Detect libultrahdr version and enforce minimum of 1.3 [#4729](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4729)
  - *build*: Fix failed test with old fmt [#4758](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4758)
  - *ci*: Save time by not checking out entire project history [#4731](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4731)
  - *ci*: New testing variants for VFX Platform 2025, Windows 2025 [#4744](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4744), Linux ARM [#4749](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4749)
  - *ci*: Update ref output to compensate for GitHub windows drive changes [#4761](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4761)
  - *ci*: Pkg config libdir fix [#4775](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4775) (by Scott Wilson)
  - *ci*: For docs workflow, lock down versions and speed up [#4646](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4646)
  - *ci*: Improved clang-format CI task [#4647](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4647)
  - *ci*: Add facility for benchmarking as part of CI [#4745](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4745)
  - *ci*: Update ref image for slightly changed freetype accents [#4765](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4765)
  - *docs*: Online docs improvements, mostly formatting (#4736, #4743)
  - *docs*: Update Windows build instructions to rely on deps auto-build [#4769](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4769)


Release 3.0.6.1 (May 2, 2025) -- compared to 3.0.6.0
-----------------------------------------------------
  - *fix*: Restore OIIO_AVX512ER_ENABLED preprocessor symbol. Its absence could break backwards source compatibility if anyone was using it, even though it was useless and broken. Where compatibility goes, better safe than sorry. [#4735](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4735)


Release 3.0.6.0 (May 1, 2025) -- compared to 3.0.5.0
-----------------------------------------------------
  - *oiiotool*: Add `--render_text` modifiers `measure=` and `render=` [#4681](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4681)
  - *python*: Fix handle leak [#4685](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4685)
  - *bmp*: Correct the type for BMP x/y density [#4695](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4695) (by Campbell Barton)
  - *dpx*: Specify the units for DPX scanned size [#4694](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4694) (by Campbell Barton)
  - *sgi*: Fix valid_file to properly swap bytes on little-endian platforms [#4697](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4697) (by Jesse Yurkovich)
  - *build*: Fix new dcmtk 3.6.9 vs C++ warning [#4698](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4698)
  - *build*: Address Robin-map vs CMake 4.0 compatibility [#4701](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4701)
  - *build*: Fix broken OIIO_SITE customization [#4709](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4709)
  - *build*: Address compiler warnings in simd.h [#4724](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4724)
  - *build/windows*: Clean up Windows compilation warnings [#4706](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4706)
  - *build/windows*: Include Windows version information on produced binaries [#4696](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4696) (by Jesse Yurkovich)
  - *ci*: Move away from soon-to-be-deprecated ubuntu-20.04 GHA runner [#4636](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4636)


Release 3.0.5.0 (Apr 2, 2025) -- compared to 3.0.4.0
-----------------------------------------------------
  - *ImageBuf*: `ImageBuf::merge_metadata()` merges one IB's metadata into another's without deleting the metadata already present. It can also filter which metadata are copied using a regex. [#4672](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4672)
  - *oiiotool*: `--pastemeta` now takes additional modifiers that allows options for merging rather than rewriting, and is able to copy only a subset of the metadata specified by a regex. [#4672](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4672) [#4674](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4674) [#4676](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4676)
  - *oiiotool*: Fix invalid loop bound when appending mipmap textures using oiiotool [#4671](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4671) (by Basile Fraboni)
  - *png*: Increase allowed width/height limit [#4655](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4655) (by Jesse Yurkovich)
  - *psd*: Improved tag recognition in psd files [#4663](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4663) (by Lydia Zheng)
  - *tiff*: The default value for bitspersample should be 1 [#4670](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4670) (by vernalchen)
  - *int*: Switch to spans for some exif manipulation, fixing warnings [#4689](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4689)
  - *span.h*: OIIO::span improvements [#4667](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4667)
  - *build*: Better disabling of work when USE_PYTHON=0 [#4657](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4657)
  - *build*: Improve OpenJpeg version detection. [#4665](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4665) (by jreichel-nvidia)
  - *build*: Bump auto-build libdeflate to 1.23 to avoid AVX512 not available errors [#4679](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4679) (by LI JI)
  - *build*: Cmake 4.0 compatibility [#4686](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4686) [#4688](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4688)
  - *ci*: Fix wheel building on Mac [#4668](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4668) [#4675](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4675)
  - *ci*: Update libPNG address and version for ci & autobuild [#4659](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4659)


Release 3.0.3.1 (Feb 1, 2025) -- compared to 3.0.3.1
-----------------------------------------------------
The code is identical to v3.0.3.0, but some build issues were fixed to allow
proper build and upload of the Python wheels to PyPI for the Linux ARM
variants.

Release 3.0.3.0 (Feb 1, 2025) -- compared to 3.0.2.0
-----------------------------------------------------
  - 🐍🎉🍾 **Python wheels workflow and build backend** -- beginning with
    OpenImageIO 3.0.3.0, releases should automatically trigger building of
    Python wheels and upload to PyPI so that you can do a single-command `pip3
    install openimageio` on any of Linux, Mac, or Windows, and get the Python
    bindings, the OpenImageIO libraries, and a working oiiotool, without
    having to build from source yourself.
    [#4428](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4428) (by zachlewis)
  - *oiiotool*: `oiiotool --layersplit`, new command to split multi-layer
    OpenEXR files (using the usual channel naming convention to delineate
    "layers") into separate images [#4591](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4591) (by Loïc Vital)
  - *IBA*: IBA:demosaic() adds the ability for X-Trans demosaicing [#4579](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4579) (by Anton Dukhovnikov)
  - *IBA*: fix demosaic handling of roi channels [#4602](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4602) (by Anton Dukhovnikov)
  - *png*: Alpha premultiplication adjustment and attribute [#4585](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4585)
  - *psd*: Perform endian byteswap on correct buffer area for PSD RLE [#4600](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4600) (by Jesse Yurkovich)
  - *raw*: Add black level and BPS metadata [#4601](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4601) (by Anton Dukhovnikov)
  - *python*: Disable loading Python DLLs from PATH by default on Windows [#4590](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4590) (by zachlewis)
  - *dev (span.h)*: Span_memcpy is a safer memcpy when you know the span boundaries [#4597](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4597)
  - *dev (filesystem.h)*: Filesystem::getline() [#4569](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4569)
  - *dev (paramlist.h)*: ParamValue as_span, as_cspan [#4582](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4582)
  - *build*: Recent change broke when using non-Apple clang on Apple [#4596](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4596)
  - *build*: Fix build_cmake.bash script for aarch64, bump its default version [#4581](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4581)
  - *build*: Fix libraw definitions (again) [#4588](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4588)
  - *ci*: Upgrade to newer actions [#4570](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4570)
  - *ci*: Test and document support for WebP 1.5 and fmt 11.1 [#4574](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4574)
  - *ci*: Only pass build-steps the secrets it needs [#4576](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4576)
  - *ci*: Fix Windows 2019 CI -- make python version match the runner [#4592](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4592)
  - *ci*: Raise 'latest' tests to use new fmt 11.1.2 [#4593](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4593)
  - *ci*: Adjust some pugixml versions [#4594](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4594)
  - *ci*: Allow special branch names to prune CI jobs [#4604](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4604)
  - *tests*: Improve Ptex testing [#4573](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4573)
  - *tests*: Better testing coverage of null image reader/writer [#4578](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4578)
  - *tests*: At long last, set up a softimage reading test. [#4583](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4583)
  - *tests*: Additional ref output for jpeg-corrupt test [#4595](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4595)
  - *docs*: Fix typo in oiiotool's gradient fill example [#4589](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4589) (by Loïc Vital)


Release 3.0.4.0 (Mar 2, 2025) -- compared to 3.0.3.0
-----------------------------------------------------
  - *oiiotool*: Oiiotool new expression eval tokens IS_CONSTANT, IS_BLACK [#4610](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4610) (by Lydia Zheng)
  - *oiiotool*: Better handling of wildcards that match no files [#4627](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4627)
  - *ImageBuf*: IB::pixeltype() did not always return the right value [#4614](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4614)
  - *ImageBuf*: Fix bug in ImageBuf construction from ptr + neg strides [#4630](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4630)
  - *ICC*: ICC profile recognition and robustness improvements, especially for PSD [#4644](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4644)
  - *exr*: Fill in OpenEXR lineOrder attribute when reading [#4628](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4628) (by vernalchen)
  - *ico*: More robust to corrupted ICO files [#4625](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4625)
  - *rla*: More robust to corrupted RLA files that could overrun buffers [#4624](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4624)
  - *span.h*: Eliminate needless definitions of `std::size(span)` that were triggering strange behavior on recent MSVS compiler versions. [#4652](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4652)
  - *build*: Fix recently broken rpath setting [#4618](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4618)
  - *build/python wheels*: Ensure python-based builds use maj.min.patch SO versioning [#4634](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4634) (by zachlewis)
  - *build/python wheels*: Fix recently broken rpath to restore python wheel building [#4633](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4633)
  - *ci*: Run wheel workflow on certain pushes [#4617](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4617)
  - *docs*: Argparse documentation/comments typos [#4612](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4612)
  - *admin*: Document Python Wheel completed in roadmap [#4620](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4620) (by Todica Ionut)
  - *admin*: Add ".vs" to .gitignore [#4645](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4645)
  - *admin*: Set up .gitattributes file and ensure it properly categorizes certain files for GitHub's language analysis statistics. [#4648](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4648)



Release 3.0.2.0 (Jan 1, 2025) -- compared to 3.0.1.0
-----------------------------------------------------
- *api*: Add global attribute `imageinput:strict` [#4560](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4560)
- *various formats*: Detect invalid ICC profile tags [#4557](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4557) [#4565](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4565)
- *various formats*: IPTC fields have length limits, protect against attributes passed that are too long to fit in them. [#4568](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4568)
- *pnm*: Handle broken pnm files with invalid resolution [#4561](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4561)
- *pnm*: Handle broken pgm having memory access error [#4559](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4559) Fixes CVE-2024-55194.
- *int*: Some LoggedTimer instances lacked a variable name [#4571](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4571)
- *build*: Use target_compile_options (fixes a LibRaw build issue) [#4556](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4556) (by Don Olmstead)
- *ci*: Refactor using a single steps workflow [#4545](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4545)
- *ci*: Fixups of analysis workflow [#4572](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4572)
- *docs*: Minor fixes and typos [#4564](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4564)
- *admin*: Sign release artifacts [#4580](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4580)


Release 3.0.1.0 (Dec 1, 2024) -- compared to 3.0.0.3
-----------------------------------------------------
- *IBA*: New IBA::scale() [#4541](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4541) (by Anton Dukhovnikov) (3.0.1.0)
- *IBA*: `IBA:demosaic()` add white balancing [#4499](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4499) (by Anton Dukhovnikov) (3.0.1.0)
- *jpeg*: Support reading Ultra HDR images [#4484](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4484) (by Loïc Vital) (3.0.1.0)
- *jpeg*: Support encoding/decoding arbitrary metadata as comments [#4430](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4430) (by Lukas Stockner) (3.0.1.0)
- *api*: `OIIO::getattribute()` queries for available font families and styles [#4523](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4523) (by peterhorvath111) (3.0.1.0)
- *perf*: `IBA::unsharp_mask()` speed and memory optimization [#4513](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4513) (by Vlad (Kuzmin) Erium) (3.0.1.0)
- *perf*: oiiotool `--line`, `--text`, `--point`, and `--box` speedups [#4518](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4518) (3.0.1.0)
- *perf*: Jpeg2000 valid_file implementation, much faster than trying to open [#4548](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4548) (by Aras Pranckevičius) (3.0.1.0)
- *perf*: Faster utf8<->utf16 conversion on Windows [#4549](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4549) (by Aras Pranckevičius) (3.0.1.0)
- *fix(exr)*: Allow an empty "name" metadata to be read [#4528](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4528) [#4536](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4536) (3.0.1.0)
- *fix(exr)*: Avoid integer overflow for large deep exr slice strides [#4542](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4542) (3.0.1.0)
- *fix(raw)*: Fix channel layout [#4516](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4516) (by Anton Dukhovnikov) (3.0.1.0)
- *build*: Support static OCIO self-builds [#4517](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4517) (by zachlewis) (3.0.1.0)
- *build*: Add build recipe for PNG [#4423](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4423) (by zachlewis) (3.0.1.0)
- *build*: Add hardening options [#4538](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4538) (3.0.1.0)
- *ci*: Increased the macos timeout slightly to fix spurious failures [#4526](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4526) (3.0.1.0)
- *ci*: Don't rebuild docs in CI when only CMakeLists.txt changes [#4539](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4539) (3.0.1.0)
- *ci*: Fix broken CI for ASWF 2021 and 2022 containers [#4543](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4543) (3.0.1.0)
- *docs*: Update some old links to our new vanity URLs [#4533](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4533) (3.0.1.0)
- *docs*: Quickstart guide [#4531](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4531) (3.0.1.0)
- *docs*: First stab at an architecture overview [#4530](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4530) (3.0.1.0)
- *docs/admin*: Code review guidelines and tips [#4532](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4532) (3.0.1.0)
- *docs/admin*: Document how to make signed release tags [#4529](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4529) (3.0.1.0)



Release 3.0 (v3.0.0.3 - Nov 8, 2024) -- compared to 2.5.16.0
-------------------------------------------------------------
- v3.0.0.0-beta1 - Oct 15, 2024
- v3.0.0.1-beta2 - Oct 29, 2024
- v3.0.0.2-RC1  - Nov 4, 2024 (no code changes vs beta2)
- v3.0.0.3 / official release - Nov 8, 2024 (no code changes vs RC1)

**Executive Summary / Highlights:**

- Updated minimum toolchain: C++17/gcc9.3, Python 3.7, CMake 3.18.2, and
  raised min versions of most library dependencies.
- New image format support: JPEG XL, R3D.
- oiiotool new commands: `--cryptomatte-colors`, `--demosaic`, `--buildinfo`,
  `--ocionamedtransform`, `--popbottom`, `--stackreverse`, `--stackclear`,
  `--stackextract`; improved `--for` behavior for reverse direction.
- Lots of long-deprecated API calls have been removed entirely.
  Please see [the detailed deprecation list](docs/Deprecations-3.0.md).
- New ImageBufAlgo: `perpixel_op()`, `demosaic()`, `ocionamedtransform()`.
- ImageBuf now by default does not use ImageCache to mediate file images,
  unless you explicitly ask for it.
- ImageCache & TextureSystem now use shared_ptr for creation, not raw
  pointers. And they have been de-virtualized, for easier future expansion
  flexibility without breaking ABI for any small change.
- Improved and more consistent color space name nomenclature.
- Build system now is capable of auto-downloading and building several
  of the most important dependencies if they are missing at build time.
- Please note that the development branch in the GitHub repo is now named
  `main` instead of `master`.

Full details of all changes follow.

### New minimum dependencies and compatibility changes:
* *C++*: Move to C++17 standard minimum (from 14), which also implies a
  minimum gcc 9.3 (raised from 6.3), clang 5 (though we don't test or support
  older than clang10), Intel icc 19+, Intel OneAPI C++ compiler 2022+. [#4199](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4199) (2.6.2.0)
* *Python*: 3.7 minimum (from 2.7). [#4200](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4200) (2.6.2.0)
* *CMake*: 3.18.2 minimum (from 3.15) [#4472](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4472) (3.0.0)
* *Boost*: Is no longer a dependency! [#4191](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4191) (by Christopher Kulla) [#4221](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4221) (by Christopher Kulla) [#4222](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4222) [#4233](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4233) (2.6.2.0)
* *ffmpeg*: 4.0 minimum (from 3.0) [#4352](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4352) (2.6.3.0)
* *Freetype*: 2.10 minimum (from no previously stated minimum, but we had been testing as far back as 2.8) [#4283](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4283) (2.6.2.0)
* *GIF*: 5.0 minimum for giflib (from 4.0) [#4349](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4349) (2.6.3.0)
* *libheif*: 1.11 minimum (from 1.3) [#4380](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4380) (2.6.3.0)
* *LibRaw*: Raise minimum LibRaw to 0.20 (from 0.18) [#4217](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4217) (2.6.2.0)
* *libtiff*: 4.0 minimum (from 3.9) [#4296](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4296) (2.6.2.0)
* *OpenColorIO*: Make OpenColorIO a required dependency and raise the minimum to 2.2 (from 1.1). [#4367](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4367) (2.6.3.0)
* *OpenEXR/Imath*: minimum raised to 3.1 (from 2.4) [#4223](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4223) (2.6.2.0)
* *OpenCV*: 4.0 minimum (from 3.x) [#4353](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4353) (2.6.3.0)
* *OpenVDB*: Raise OpenVDB minimum to 9.0 [#4218](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4218) (2.6.2.0)
* *PNG*: 1.6.0 minimum for libPNG (from 1.5.13) [#4355](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4355) (2.6.3.0)
* *Pybind11*: 2.7 minimum [#4297](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4297) (2.6.2.0)
* *Robin-map*: 1.2.0 minimum [#4287](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4287) (2.6.2.0)
* *WebP*: 1.1 minimum (from 0.6.1) [#4354](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4354) (2.6.3.0)

### ⛰️  New features and public API changes:

* *New image file format support:*
    - *JPEG XL*: Initial JPEG XL support for image input/output [#4055](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4055) (by Peter Kovář) [#4252](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4252) (by Vlad (Kuzmin) Erium) (2.6.2.0) [#4310](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4310) (by Vlad (Kuzmin) Erium) (2.6.3.0) 
    - *R3D*: Add initial support to read R3D files. Note that this capability will only be enabled if OIIO is built with the R3D SDK installed and available to be found by the build system. [#4216](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4216) (by Peter Kovář) (2.6.2.0)
* *oiiotool new features and major improvements*:
    - `--cryptomatte-colors` takes the name of a cryptomatte set of channels, and produces a color-coded matte in which each ID gets a distinct color in the image. This can be useful for visualizing the matte, among other things. [#4093](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4093) (2.6.0.2)
    - `--demosaic` takes 1-channel Bayer patterns and turn them into
      demosaiced 3-channel images [#4366](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4366) (by Anton Dukhovnikov) (2.6.3.0) [#4419](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4419) (by Anton Dukhovnikov) (2.6.6.0)
    - `--buildinfo` command prints build information, including
      version, compiler, and all library dependencies. [#4124](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4124) (2.6.0.3) [#4150](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4150) (2.6.0.3)
    - `--ocionamedtransform`: Implement support for OCIO NamedTransforms [#4393](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4393) (by zachlewis) (2.6.3.0)
    - Several new stack manipulation commands: `--popbottom` discards the bottom
      element of the stack, `--stackreverse` reverses the order of the whole stack,
     `--stackclear` fully empties the stack, `--stackextract <index>` moves the
     indexed item from the stack (index 0 means the top) to the top. [#4348](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4348) (2.6.3.0)
    - `--for` improvements: correct reverse iteration behavior if the step value
      is negative, or if there is no step value but the start value is greater than
      the end value. (https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4348) (2.6.3.0)
    - Expression evaluation improvements: `BOTTOM` refers to the image on the bottom of the stack, `IMG[expression]` is now supported (previously only numeric literals were accepted as the index), check that label/variable names [#4334](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4334) (2.6.3.0)
    - oiiotool now by default does immediate reads without relying on an
      ImageCache, unless the `--cache` option is used, which now both enables
      the use of an underlying IC as well as setting its size. This tends to
      improve performance.
      [#3986](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3986) (2.6.0.1, 2.5.3.1)
    - Change command line embedding for oiiotool & maketx output, by default hiding the command line for security reasons. It can be re-enabled with `--history`. [#4237](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4237) (2.6.2.0)
* *Command line utilities*:
    - *idiff*: Allow users to specify a directory as the 2nd argument [#4015](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4015) (by David Aguilar) (2.6.0.1)
    - *iv*: Implement Directory Argument Loading for iv [#4010](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4010) (by Chaitanya Sharma) (2.6.0.1)
    - *iv*: Split off the current image in iv into a separate window [#4017](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4017) (by Anton Dukhovnikov) (2.6.0.1)
    - *iv*: OCIO color managed display [#4031](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4031) (by Anton Dukhovnikov) (2.6.0.2)
    - *iv*: Iv shows constant brown and GL error messages on start-up. [#4451](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4451) (by David Adler) (2.6.6.0)
    - *iv*: Initialize variables before we use them. [#4457](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4457) (by Bram Stolk) (2.6.6.0)
    - *iv*: Add iv data and display windows overlay feature [#4443](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4443) (by Andy Chan) (2.6.6.0)
* New global attribute queries via OIIO::getattribute():
    - "build:platform", "build:compiler", "build:dependencies" [#4124](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4124) (2.6.0.3)
    - "build:simd" is the new preferred synonym for the old name "oiio:simd" [#4124](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4124) (2.6.0.3)
* *ImageBuf/ImageBufAlgo*:
    - ImageBuf now has span-based constructors for the variety where it
      "wraps" a user buffer. This is preferred over the constructor that
      takes a raw pointer (which is considered deprecated). [#4401](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4401) (2.6.6.0)
    - New span-based versions of get_pixels, set_pixels, setpixel, getpixel,
      interppixel, interppixel_NDC, interppixel_bicubic,
      interppixel_bicubic_NDC. These are preferred over the old versions that
      took raw pointers. [#4426](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4426) (2.6.6.0)
    - Start using optional keyword/value params for some ImageBufAlgo functions. [#4149](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4149)
    - Only back ImageBuf with ImageCache when passed an IC
      [#3986](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3986) (2.6.0.1, 2.5.3.1)
    - Make ImageBuf::Iterator lazy in its making the image writable [#4033](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4033) (2.6.0.2)
    - `IBA::perpixel_op()` is a new way to write IBA-like functions very
      simply, only supplying the very inner part of the loop that operates on
      one pixel. [#4299](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4299) (2.6.3.0) [#4409](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4409) (2.6.6.0)
    - `IBA::demosaic()` takes 1-channel Bayer patterns and turn them into
       demosaiced 3-channel images [#4366](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4366) (by Anton Dukhovnikov) (2.6.3.0)
    - `IBA::ocionamedtransform()`: Implement support for OCIO NamedTransforms [#4393](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4393) (by zachlewis) (2.6.3.0)
* *ImageInput / ImageOutput*:
    - Add virtual `heapsize()` and `footprint()` to ImageInput and ImageOutput [#4323](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4323) (by Basile Fraboni) (2.6.3.0)
* *ImageCache/TextureSystem*:
    - Use `shared_ptr` for ImageCache and TextureSystem creation [#4377](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4377) (2.6.3.0)
    - Overload decode_wrapmode to support ustringhash [#4207](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4207) (by Chris Hellmuth) (2.6.1.0)
    - Add pvt::heapsize() and pvt::footprint() methods and image cache memory tracking [#4322](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4322) (by Basile Fraboni) (2.6.3.0)
    - De-virtualize ImageCache and TextureSystem [#4384](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4384) (2.6.3.0)
    - IC/TS have new `get_imagespec()`, `imagespec()`, and `get_cache_dimensions()`
      methods. [#4442](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4442) (by Basile Fraboni) (2.6.6.0)
    - *python*: Implement ImageCache.get_imagespec() [#3982](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3982) (2.6.0.0, 2.5.3.1-beta2)
    - `TextureOpt` has been refactored a bit: some fields have been reordered;
      it's actually called TextureOpt_v2 (TextureOpt is an alias) to allow
      better compatibility-preserving improvements in the future, and
      similarly, TextureOptBatched is an alias for TextureOptBatch_v1. The
      type names of some enums have been changed, but aliases should preserve
      compatibility in the vast majority of cases. [#4485](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4485) [#4490](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4490)
      (3.0.0.0)
* *API Deprecations*: (please see [the detailed deprecation list](docs/Deprecations-3.0.md))
    - Various other minor deprecations of things that had been marked as
      deprecated for a while in fmath.h [#4309](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4309) (2.6.2.0), typedesc.h [#4311](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4311) (2.6.2.0), simd.h [#4308](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4308) (2.6.2.0), assorted [#4234](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4234) (2.6.2.0), texture.h [#4339](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4339) (2.6.3.0), imageio.h [#4312](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4312) (2.6.3.0), benchmark.h, bit.h, color.h, errorhandler.h [#4335](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4335), parmalist.h, parallel.h, strutil.h, sysutil.h, thread.h, tiffutils.h, ustring.h, type_traits.h [#4338](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4338) (2.6.3.0), imagebuf.h [#4341](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4341) (2.6.3.0), imagebufalgo.h [#4344](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4344) (2.6.3.0),
      dassert.h imagebufalgo.h imagecache.h imageio.h simd.h strutil.h ustring.h [#4480](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4480) [#4488](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4488) (3.0.0.0)
    - The deprecated headers array_view.h and missing_math.h have been removed. [#4335](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4335) [#4338](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4338) (2.6.3.0)
    - Make span::size() return size_t, not a signed type [#4332](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4332) (2.6.3.0)
* *Build system dependency self-builders*: <br>
  The cmake-based build system has
  been enhanced to give a report of what dependencies it found, what was
  missing, what was found but was a version too old for our requirement.
  If the `OpenImageIO_BUILD_MISSING_DEPS` cmake variable is set to "all"
  (or a list of specific packages), the build system will attempt to
  build certain missing dependencies locally. Currently, this works for
  fmt, freetype, Imath, jpeg-turbo, libtiff, OpenColorIO, OpenEXR, pybind11, Robinmap, WebP, Zlib.
  Additional dependencies will learn to self-build over time.
  [#4242](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4242)
  [#4294](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4294) by Larry Gritz,
  [#4392](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4392) by zachlewis (2.6.3.0)
  [#4420](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4420) (by zachlewis) (2.6.6.0)
  [#4422](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4422) (by zachlewis) (3.0.0.1)
  [#4493](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4493) (by kaarrot) (3.0.0.1)
* *Environment variables*
    - The environment variable `OIIO_LIBRARY_PATH` that contains the search
      paths for finding image file format plugins has been changed to be
      called `OPENIMAGEIO_PLUGIN_PATH`. This is more consistent: all the
      "public API" documented environment variables that are meant for
      users/sites to adjust are named starting with `OPENIMAGEIO_`, whereas
      the prefix `OIIO_` is only used for environment variables that are
      "unofficial" (undocumented, temporary, or meant only for developers to
      use for debugging). [#4330](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4330) (2.6.3.0)
    - Rename env variable `OIIOTOOL_METADATA_HISTORY` to
      `OPENIMAGEIO_METADATA_HISTORY` [#4368](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4368) (2.6.3.0)

### 🚀  Performance improvements:
  - *oiiotool*: `--mosaic` improvements to type conversion avoid unnecessary
  copies and format conversions. [#3979](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3979) (2.6.0.0, 2.5.3.1-beta2)
  - *oiiotool*: Use pointer, not static, for internal color config, slightly reducing oiiotool startup overhead when color configs are not needed. [#4433](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4433) (2.6.6.0)
  - *simd*: Faster vint4 load/store with unsigned char conversion [#4071](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4071) (by Aras Pranckevičius) (2.6.0.2)
  - *perf/IBA*: Improve perf of IBA::channels in-place operation [#4088](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4088) (2.6.0.2)
  - *perf*: Overhaul of ColorConfig internals to solve perf issues [#3995](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3995) (2.6.0.1)
  - *perf/TS*: Reduce TextureSystem memory by slimming down internal LevelInfo size [#4337](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4337) (by Curtis Black) (2.6.3.0)
  - *TS*: Have maketx/IBA::make_texture only write full metadata to the first mip level. We presume that other than resolution and encoding-related information, other metadata should not be expected to differ between MIP levels of the same image. This saves file size and memory in the IC/TS. [#4320](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4320) (2.6.3.0)
  - *IC/TS*: Store full metadata only at subimage 0, miplevel 0 for ptex files. [#4376](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4376) (2.6.3.0)
  - *perf*: Additional timing logging for performance investigations [#4506](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4506) (3.0.0.1)
  - *ImageBuf*: ImageBuf file read performance -- double reads, extra copies [#4507](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4507) (3.0.0.1)
  - *perf*: Remove redundant ImageSpec from ImageCache internals [#4664](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4664) (by Basile Fraboni) (3.1.3.0)

### 🐛  Fixes and feature enhancements:
  - *errors*: Print unretrieved global error messages upon application exit.
    This should help beginning developers see important error messages they
    have failed to retrieve. [#4005](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4005) (2.6.0.1)
  - *font rendering*: Improvements to text rendering by
    `ImageBufAlgo::render_text()` and `oiiotool --text`:
      - Look up font in text render based on family and style name, in
        addition to font filename. [#4509](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4509) (by peterhorvath111) (3.0.0.1)
      - Fix incorrect vertical alignment in render_text [#4500](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4500) (by peterhorvath111) (3.0.0.1)
      - Windows newline shows invalid character in text render [#4501](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4501) (by peterhorvath111) (3.0.0.1)
      - Improve internals of font search enumeration [#4508](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4508) (by peterhorvath111) (3.0.0.1)
  - *oiiotool*: Overhaul and fix bugs in mixed-channel propagation [#4127](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4127)
  - *oiiotool*: Expression substitution now understands pseudo-metadata `NONFINITE_COUNT` that returns the number of nonfinite values in the image, thus allowing decision making about fixnan [#4171](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4171)
  - *oiiotool*: --autocc bugfix and color config inventory cleanup [#4060](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4060) (2.6.0.1)
  - *oiiotool*: Improve over-blurring of certain oiiotool --fit situations [#4108](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4108) (2.6.0.3)
  - *oiiotool*: `-i:ch=...` didn't fix up alpha and z channels [#4373](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4373) (2.6.3.0)
  - *iinfo*: iinfo was not reading MIP levels correctly [#4498](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4498) (3.0.0.1)
  - *iv*: Assume iv display gamma 2.2 [#4118](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4118) (2.6.0.3)
  - *dds*: Always seek to the beginning of the ioproxy during open for DDS and PSD files [#4048](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4048) (by Jesse Yurkovich) (2.6.0.1)
  - *dds*: DDS support more DXGI formats [#4220](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4220) (by alexguirre) (2.6.2.0)
  - *heic*: Don't auto-transform camera-rotated images [#4142](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4142) (2.6.0.3) [#4184](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4184) (2.6.1.0)
  - *heic*: Correctly set imagespec size for heif images (by Gerrard Tai) (2.6.3.0)
  - *iff*: Refactor iffoutput.cpp for memory safety [#4144](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4144) (2.6.0.3)
  - *jpeg*: New output hint "jpeg:iptc" can be used to instruct JPEG output to not output the IPTC data to the file's header. [#4346](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4346) (2.6.3.0)
  - *jpeg2000*: Include the headers we need to discern version [#4073](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4073) (2.6.0.2)
  - *jxl*: JPEG-XL improvements [#4252](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4252) (by Vlad (Kuzmin) Erium) (2.6.2.0)
  - *jpegxl*: Handle various bits per sample values in JPEG XL files [#4738](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4738) (by Peter Kovář) (3.1.3.0)
  - *jxl/docs*: Clarify description of JPEG XL faster decoding modes [#4812](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4812) (by Jonathan Brown) (3.1.3.0)
  - *openexr*: Handle edge case of exr attribute that interferes with our hints [#4008](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4008) (2.6.0.1)
  - *openexr*: Add support for luminance-chroma OpenEXR images. [#4070](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4070) (by jreichel-nvidia) (2.6.0.3)
  - *openexr*: Implement copy_image for OpenEXR [#4004](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4004) (by Andy Chan) (2.6.1.0)
  - *openexr*: Fix out-of-bounds reads when using OpenEXR decreasingY lineOrder. [#4215](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4215) (by Aaron Colwell) (2.6.2.0)
  - *openexr*: Add proxy support for EXR multipart output [#4263](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4263) [#4264](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4264) (by jreichel-nvidia) (2.6.2.0)
  - *openexr*: Modernize dwa compression level setting [#4434](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4434) (3.0.0)
  - *openexr*: Add `htj2k` as a compression option for OpenEXR. Note that this only is supported by OpenEXR 3.4 (or OpenEXR main, after the feature was added). [#4785](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4785) (by LI JI) (3.1.3.0)
  - *ffmpeg*: Add proper detection of new FFmpeg versions [#4394](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4394) (by Darby Johnston) (2.6.3.0)
  - *ffmpeg*: FFmpeg additional metadata [#4396](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4396) (by Darby Johnston) (2.6.3.0)
  - *png*: New output compression mode names recognized: "none", "pngfast".
    Also some minor speedups to PNG writes.
    [#3980](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3980) (2.6.0.0)
  - *png*: Write out proper tiff header version in png EXIF blobs [#3984](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3984) (by Jesse Yurkovich) (2.6.0.0, 2.5.3.1)
  - *png*: A variety of minor optimizations to the PNG writer [#3980](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3980)
  - *png*: Improve png write with alpha is low [#3985](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3985) (2.6.0.1)
  - *png*: Fix crash for writing large PNGs with alpha [#4074](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4074) (2.6.0.2)
  - *png*: Correctly read PNGs with partial alpha [#4315](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4315) (2.6.2.0)
  - *png*: Round dpi resolution to nearest 0.1 [#4347](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4347) (2.6.3.0)
  - *png*: Bug in associateAlpha botched alpha=0 pixels [#4386](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4386) (2.6.3.0)
  - *pnm*: Improvements to pnm plugin [#4253](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4253) (by Vlad (Kuzmin) Erium) (2.6.2.0)
  - *pnm*: Initialize m_pfm_flip before use to avoid UB. [#4446](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4446) (by Bram Stolk) (2.6.6.0)
  - *psd*: Always seek to the beginning of the ioproxy during open for DDS and PSD files [#4048](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4048) (by Jesse Yurkovich) (2.6.0.1)
  - *psd*: Add support for 16- and 32-bit Photoshop file reads [#4208](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4208) (by EmilDohne) (2.6.2.0)
  - *psd*: Various PSD files fail to load correctly [#4302](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4302) (by Jesse Yurkovich) (2.6.2.0)
  - *raw*: LibRaw wavelet denoise options [#4028](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4028) (by Vlad (Kuzmin) Erium) (2.6.0.1)
  - *raw*: Avoid buffer overrun for flip direction cases [#4100](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4100) (2.6.0.3)
  - *raw*: Expose additional white balancing hints: "raw:user_black", "raw:use_auto_wb", "raw:grey_box", "dng:version", "dng:baseline_exposure", "dng:calibration_illuminant#", "dng:color_matrix#", "dng:camera_calibrationX". [#4360](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4360) (by Anton Dukhovnikov) (2.6.3.0)
  - *raw*: Make the crop match in-camera JPEG [#4397](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4397) (by Anton Dukhovnikov) (2.6.3.0)
  - *raw*: Check for nullptr in raw input plugin [#4448](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4448) (by Anton Dukhovnikov) (2.6.6.0)
  - *raw*: Raw reader - exposing max_raw_memory_mb [#4454](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4454) (by Ankit Sinha) (2.6.6.0)
  - *tiff*: Fix TIFF export with EXIF data and I/O proxy [#4300](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4300) (by jreichel-nvidia) (2.6.3.0)
  - *ImageBuf*: Fix crash when mutable Iterator used with read-IB [#3997](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3997) (2.6.0.1)
  - *ImageBuf*: Improve IB::nsubimages and other related fixes [#4228](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4228) (2.6.2.0)
  - *ImageBuf*: Copy/paste error in the ImageBuf iterator copy constructor [#4365](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4365) (by Anton Dukhovnikov) (2.6.3.0)
  - *ImageBufAlgo*: IBA::to_OpenCV fails for ImageCache-backed images [#4013](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4013) (2.6.0.1)
  - *ImageBufAlgo*: Add missing version of warp [#4390](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4390) (2.6.3.0)
  - *ImageBufAlgo*: IBA::transpose() didn't set output image's format to input [#4391](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4391) (2.6.3.0)
  - *ImageBufAlgo*: Fix issue when computing perceptual diff [#4061](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4061) (by Aura Munoz) (2.6.0.1)
  - *ImageInput*: Only check REST arguments if the file does not exist, avoiding problems for filenames that legitimately contain a `?` character. [#4085](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4085) (by AdamMainsTL) (2.6.0.2)
  - *fix*: Certain int->float type conversions in TypeDesc/ParamValueList [#4132](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4132) (2.6.0.3)
  - *color management*: Automatically recognize some additional color space name synonyms: "srgb_texture", "lin_rec709" and "lin_ap1". Also add common permutation "srgb_tx" and "srgb texture" as additional aliases for "srgb". [#4166](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4166)
  - *color management*: Color management nomenclature improvements: "linear"
    is now just a legacy synonym for the preferred "lin_rec709", which is
    used widely where applicable. [#4479](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4479) (3.0.0.0)
  - *security*: Don't use (DY)LD_LIBRARY_PATH as plugin search paths [#4245](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4245) (by Brecht Van Lommel) (2.6.2.0)
  - *fix*: Fix crash when no default fonts are found [#4249](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4249) (2.6.2.0)
  - *TextureSystem*: Fix missing initialization in TextureOptBatch [#4226](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4226) (2.6.2.0)
  - *iv*: Avoid crash with OpenGL + multi-channel images [#4087](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4087) (2.6.0.2)
  - *iv*: If OCIO env is not set or doesn't exist, have iv use built-in config [#4285](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4285) (2.6.2.0)
  - *iv*: Iv should enable the ImageCache [#4326](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4326) (by Jesse Yurkovich) (2.6.3.0)
  - *ImageCache*: Simplify tile cache clearing. [#4292](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4292) (by Curtis Black) (2.6.2.0)

### 🔧  Internals and developer goodies
  - *int*: Prevent infinite loop in bit_range_convert [#3996](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3996) (by Jesse Yurkovich) (2.6.0.1)
  - *int*: More switching fprintf/etc to new style print [#4056](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4056) (2.6.0.1)
  - *int*: Various fixes for memory safety and reduce static analysis complaints [#4128](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4128) (2.6.0.3)
  - *int*: Use OIIO functions for byte swapping to make Sonar happy [#4174](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4174) (2.6.1.0)
  - *int*: More conversion to new string formatting [#4189](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4189) (2.6.1.0) [#4231](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4231) (2.6.2.0) [#4247](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4247) (2.6.2.0) [#4258](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4258) (2.6.2.0)
  - *int*: Added validity checks to PNG, JPEG, and EXR readers to try to catch implausible resolutions or channels that are likely to be corrupted or malicious images. [#4452](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4452) (by Dharshan Vishwanatha) (2.6.6.0)
  - *int*: ImageInput: Initialize pixels of partial tile conversion buffer,
    avoiding possible floating point errors. [#4462](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4462) (by Bram Stolk) (2.6.6.0)
  - *bit.h*: Move bitcast, byteswap, and rotl/rotr to new bit.h [#4106](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4106) (2.6.0.3)
  - *bit.h*: OIIO::bitcast adjustments [#4101](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4101) (2.6.0.3)
  - *filesystem.h*: Filesystem::unique_path wasn't using the unicode rectified string [#4203](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4203) (2.6.1.0)
  - *filesystem.h*: IOProxy const method adjustments [#4415](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4415) (2.6.6.0)
  - *fmath.h*: One more fast_exp fix [#4275](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4275) (2.6.2.0)
  - *fmt.h*: Fix build break from recent fmt change [#4227](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4227) (2.6.2.0)
  - *hash.h*: Mismatched pragma push/pop in hash.h [#4182](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4182) (2.6.1.0)
  - *imagebuf.h*: Add `ImageBuf::wrapmode_name()`, inverse of wrapmode_from_string [#4340](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4340) (2.6.3.0)
  - *oiioversion.h*: Coalesce redundant STRINGIZE macros -> OIIO_STRINGIZE [#4121](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4121) (2.6.0.3)
  - *platform.h*: Belatedly change OIIO_CONSTEXPR14 to constexpr [#4153](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4153) (2.6.0.3)
  - *paramlist.h*: Add ParamValueSpan::get_bool() [#4303](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4303) (2.6.2.0)
  - *platform.h*: In platform.h, define OIIO_DEVICE macro [#4290](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4290) (2.6.2.0)
  - *simd.h*: Fix leaking of Imath.h into public headers [#4062](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4062) (2.6.0.2)
  - *simd.h*: Make all-architecture matrix44::inverse() [#4076](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4076) (2.6.0.2)
  - *simd.h*: AVX-512 round function [#4119](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4119) (by AngryLoki) (2.6.0.3)
  - *simd.h*: Simplify vbool16 casting [#4105](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4105) (2.6.0.3)
  - *simd.h*: Address NEON issues [#4143](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4143) (2.6.0.3)
  - *simd.h*: Gather_mask was wrong for no-simd fallback [#4183](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4183) (2.6.1.0)
  - *simd.h*: For simd types, use default for ctrs and assignment where applicable [#4187](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4187) (2.6.1.0)
  - *simd.h*: Fix longstanding probem with 16-wide bitcast for 8-wide HW [#4268](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4268) (2.6.2.0)
  - *span.h*: Span and range checking enhancements [#4125](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4125) (2.6.0.3)
  - *span.h*: Make span default ctr and assignment be `= default` [#4198](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4198) (2.6.1.0)
  - *span.h*: Span utility improvements [#4398](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4398) (2.6.3.0)
  - *span.h*: Fold span_util.h contents into span.h [#4402](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4402) (2.6.6.0)
  - *span.h*: New utility functions `span_within()`, `check_span()`, and
    macro `OIIO_ALLOCA_SPAN`. [#4426](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4426) (2.6.6.0)
  - *string_view.h*: Deprecate OIIO::string_view::c_str() [#4511](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4511) (3.0.0.1)
  - *strutil.h*: Add `Strutil::eval_as_bool()` [#4250](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4250) (2.6.2.0)
  - *strutil.h*: Add `Strutil::string_is_identifier()` [#4333](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4333) (2.6.3.0)
  - *strutil.h*: Change Strutil::format to default to std::format conventions [#4480](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4480) (3.0.0.0)
  - *sysutil.h*: Deprecate Sysutil::physical_concurrency() [#4034](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4034) (2.6.0.1)
  - *texture.h*: Overload decode_wrapmode to support ustringhash [#4207](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4207) (by Chris Hellmuth) (2.6.1.0)
  - *typedesc.h*: Allow TypeDesc to have all the right POD attributes [#4162](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4162) (by Scott Wilson) (2.6.0.3)
  - *typedesc.h*: Add TypeDesc::Vector3i [#4316](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4316) (2.6.2.0)
  - *ustring.h*: Make sure C++ knows ustring & ustringhash are trivially copyable [#4110](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4110) (2.6.0.3)
  - *ustring.h*: Address ignored annotation nvcc warnings on explicitly-defaulted functions [#4291](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4291) (by Chris Hellmuth) (2.6.2.0)
  - *style*: Update our formatting standard to clang-format 17.0 and C++17 [#4096](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4096) (2.6.0.3)
  - *int*: Use spans to solve a number of memory safety issues [#4148](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4148) (2.6.1.0)
  - *cleanup*: Convert more old errorf() to errorfmt() [#4231](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4231) (2.6.2.0)
  - *fix*: Error retrieval safeguards for recycled objects [#4239](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4239) (2.6.2.0)
  - *fix*: Improve error messages when a font is not found [#4284](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4284) (2.6.2.0)
  - *refactor*: Oiiotool break out expression eval methods into separate file [#4256](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4256) (2.6.2.0)
  - *refactor*: Move most of imageio_pvt.h.in to just a regular .h [#4277](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4277) (2.6.2.0)
  - *refactor*: Simplify openexr includes [#4304](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4304) (2.6.3.0)
  - *fix*: Catch potential OCIO exception that we were missing [#4379](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4379) (2.6.3.0)
  - *fix*: Don't let fmtlib exceptions crash the app [#4400](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4400) (2.6.3.0)
  - *fix*: Beef up some error messages [#4369](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4369) (2.6.3.0)
  - *cleanup*: Remove code disabled as of 3.0 [#4487](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4487) (3.0.0.0)
  - *fix*: Address fmt exceptions for left justification [#4510](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4510) (3.0.0.1)

### 🏗  Build/test/CI and platform ports:
* CMake build system and scripts:
  - Fix Cuda ustring.h warnings [#3978](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3978) (2.6.0.0, 2.5.3.1)
  - Remove unnecessary headers from strutil.cpp causing build trouble [#3976](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3976) (by Jesse Yurkovich) (2.6.0.0, 2.5.3.1)
  - Print build-time warnings for LGPL gotchas [#3958](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3958) (by Danny Greenstein) (2.6.0.0, 2.5.3.1-beta2)
  - *build*: Make C++17 be the default C++ standard for building (C++14 is
    still the minimum for now and can be selected via CMAKE_CXX_STANDARD)
    [#4022](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4022) (2.6.0.1)
  - *build*: Provide compile_commands.json for use by tools [#4014](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4014) (by David Aguilar) (2.6.0.1)
  - *build*: Don't fail for 32 bit builds because of static_assert check [#4006](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4006) (2.6.0.1)
  - *build*: Provide compile_commands.json for use by tools [#4014](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4014) (by David Aguilar) (2.6.0.1)
  - *build*: Don't fail for 32 bit builds because of static_assert check [#4006](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4006) (2.6.0.1)
  - *build*: Better cmake verbose behavior [#4037](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4037) (2.6.0.1)
  - *build*: Fix include guard [#4066](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4066) (2.6.0.2)
  - *build*: Add a way to cram in a custom extra library for iv [#4086](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4086) (2.6.0.2)
  - *build*: Don't fail pybind11 search if python is disabled [#4136](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4136) (2.6.0.3)
  - *build*: Cleanup - get rid of "site" files [#4176](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4176) (2.6.1.0)
  - *build*: Fix buld_ninja.bash to make directories and download correctly [#4192](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4192) (by Sergio Rojas) (2.6.1.0)
  - *build*: Need additional include [#4194](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4194) (2.6.1.0)
  - *build*: Make an OpenImageIO_Util_static library and target [#4190](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4190) (2.6.1.0)
  - *build*: Switch to target-based definitions [#4193](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4193) (2.6.1.0) then mostly revert it [#4273](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4273) (2.6.2.0).
  - *build*: iv build issues with glTexImage3D [#4202](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4202) (by Vlad (Kuzmin) Erium) (2.6.1.0)
  - *build*: Restore internals of strhash to compile correctly on 32 bit architectures [#4213](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4213) (2.6.1.0)
  - *build*: LibOpenImageIO_Util does need DL libs, we removed it incorrectly [#4230](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4230) (2.6.2.0)
  - *build*: Fix missing target_link_options for libraries (by kaarrot) (2.6.2.0)
  - *build*: Disable clang18 warnings about deprecated unicode conversion [#4246](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4246) (2.6.2.0)
  - *build*: More warning elimination for clang18 [#4257](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4257) (2.6.2.0)
  - *build*: Add CMath target for the sake of static libtiff [#4261](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4261) (2.6.2.0)
  - *build*: Add appropriate compiler defines and flags for SIMD with MSVC [#4266](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4266) (by Jesse Yurkovich) (2.6.2.0)
  - *build/windows*: Fix warning on windows [#4272](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4272) (2.6.2.0)
  - *build/windows*: Fix for setenv() on Windows [#4381](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4381) (by Vlad (Kuzmin) Erium) (2.6.3.0)
  - *build*: Gcc-14 support, testing, CI [#4270](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4270) (2.6.2.0)
  - *build*: New set_utils.cmake for various handy "set()" wrappers [#4274](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4274) (2.6.2.0) [#4281](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4281) (2.6.2.0)
  - *build*: Upgrade to more modern python3 finding [#4288](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4288) (2.6.2.0)
  - *build*: Add missing includes to libutil CMake target. [#4306](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4306) (by kaarrot) (2.6.2.0)
  - *build*: Avoid rebuilds due to processing of fmt headers [#4313](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4313) (by Jesse Yurkovich) (2.6.2.0)
  - *build*: Rudimentary CUDA support infrastructure (experimental) [#4293](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4293) (2.6.2.0)
  - *build*: A few cmake cleanups and minor code rearrangements [#4359](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4359) (2.6.3.0)
  - *build*: Don't link libOpenImageIO against OpenCV [#4363](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4363) (2.6.3.0)
  - *build*: Fixed the sign compare causing build failure [#4240](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4240) (by Peter Kovář) (2.6.2.0)
  - *build*: Add a build option for profiling [#4432](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4432) (2.6.6.0)
  - *build*: Don't change CMAKE_XXX_OUTPUT_DIRECTORY when built as subdir [#4417](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4417) (by Luc Touraille) (3.0.0)
  - *build*: Add option for build profiling with clang -ftime-trace [#4475](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4475) (3.0.0)
  - *build*: Reduce compile time by trimming template expansion in IBA. [#4476](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4476) (3.0.0.0)
* Dependency support:
  - *deps/OpenVDB*: Protect against mismatch of OpenVDB vs C++ [#4023](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4023) (2.6.0.1)
  - *deps/OpenVDB*: Adjust OpenVDB version requirements vs C++17 [#4030](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4030) (2.6.0.1)
  - *deps*: Ptex support for static library [#4072](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4072) (by Dominik Wójt) (2.6.0.2)
  - *deps*: Account for header changes in fmt project trunk [#4109](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4109) (2.6.0.3)
  - *deps*: Deal with changes in fmt's trunk [#4114](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4114) (2.6.0.3)
  - *deps*: Remove Findfmt.cmake [#4069](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4069) [#4103](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4103) (by Dominik Wójt) (2.6.0.3)
  - *deps*: Correctly disable OpenVDB when it's incompatible [#4120](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4120) (2.6.0.3)
  - *deps*: Fixes for DCMTK [#4147](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4147) (2.6.0.3)
  - *deps*: Fix warning when Freetype is disabled [#4177](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4177) (2.6.1.0)
  - *deps*: Remove boost from strutil.cpp [#4181](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4181) (by Jesse Yurkovich) (2.6.1.0)
  - *deps*: FindOpenColorIO failed to properly set OpenColorIO_VERSION [#4196](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4196) (2.6.1.0)
  - Use exported targets for libjpeg-turbo and bump min to 2.1
    [#3987](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3987) (2.6.0.1, 2.5.3.1-beta2)
  - *deps*: Support fmt 11.0 [#4441](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4441) (2.6.6.0)
  - *deps*: Support and test against OCIO 2.4 [#4459](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4459) [#4467](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4467)  (2.6.6.0)
  - *deps*: No need for OCIO search to use PREFER_CONFIG [#4425](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4425) (2.6.6.0)
  - *deps*: Raise CMake minimum to 3.18.2 [#4472](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4472) (3.0.0)
  - *deps*: Remove the enforced upper version limit for fmt [#4497](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4497) (3.0.0.1)
  - *deps*: Search for libbz2 only if FFmpeg or FreeType is enabled. [#4505](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4505) (by jreichel-nvidia) (3.0.0.1)
  - *deps/jxl*: Use correct cmake variables for the include directories [#4810](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4810) [#4813](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4813) (by Jesse Yurkovich) (3.1.3.0)
  - *deps*: Adjust pystring finding [#4816](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4816) (3.1.3.0)
  - *deps*: Fixes to build against libheif 1.20[#4822](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4822) (by Rui Chen) (3.1.3.0)
* Testing and Continuous integration (CI) systems:
  - Tests for ABI compliance [#3983](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3983), [#3988](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3988) (2.6.0.0, 2.5.3.1)
  - *tests*: Imagebuf_test add benchmarks for iterator traversal [#4007](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4007) (2.6.0.1)
  - *tests*: Add opencv regression test [#4024](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4024) (2.6.0.1)
  - *tests*: Improve color management test in imagebufalgo_test [#4063](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4063) (2.6.0.2)
  - *tests*: Add one more ref output for python-colorconfig test [#4065](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4065) (2.6.0.2)
  - *tests*: Shuffle some tests between directories [#4091](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4091) (2.6.0.2)
  - *tests*: Fix docs test, used wrong namespace [#4090](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4090) (2.6.0.2)
  - *tests/fixes*: Fixes to reduce problems identified by static analysis [#4113](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4113) (2.6.0.3)
  - *tests*: Add test for filter values and 'filter_list' query [#4140](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4140) (2.6.0.3)
  - *tests*: Add new heif test output [#4262](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4262) (2.6.2.0)
  - *tests*: Fix windows quoting for test [#4271](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4271) (2.6.2.0)
  - *tests*: Remove unused test output ref from old dependency versions [#4370](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4370) (2.6.3.0)
  - *tests*: Add switch to imageinout_test for enabling floating point exceptions. [#4463](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4463) (by Bram Stolk) (3.0.0)
  - *tests*: Fixup after directory refactor of OpenImageIO-images [#4473](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4473) (3.0.0)
  - *tests*: Remove old test reference output we no longer need [#4817](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4817) (3.1.3.0)
  - *ci*: Some straggler repo renames in the workflows [#4025](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4025) (2.6.0.1)
  - *ci*: CI tests on MacOS ARM, and fixes found consequently [#4026](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4026) (2.6.0.1)
  - *ci*: Nomenclature change 'os' to 'runner' for clarity [#4036](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4036) (2.6.0.1)
  - *ci*: Add tiff-misc reference for slightly changed error messages [#4052](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4052) (2.6.0.1)
  - *ci*: Remove MacOS-11 test [#4053](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4053) (2.6.0.1)
  - *ci*: Test against gcc-13 [#4059](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4059) (2.6.0.1)
  - *ci*: Restrict Mac ARM running [#4077](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4077) (2.6.0.2)
  - *ci*: Rename macro to avoid conflict during CI unity builds [#4092](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4092) (2.6.0.2)
  - *ci*: Repair Sonar scanner analysis [#4097](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4097) [#4099](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4099) (2.6.0.2)
  - *ci*: Improve parallel builds by basing on number of cores [#4115](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4115) (2.6.0.3)
  - *ci*: Update all github actions to their latest versions that's compatible [#4129](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4129) (2.6.0.3)
  - *ci*: Bump 'latest' test to newer dep versions, document [#4130](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4130) (2.6.0.3)
  - *ci*: Revert to fix scorecard analysis, try version 2.0.6 (2.6.0.3)
  - *ci*: Start using macos-14 ARM runners, bump latest OCIO [#4134](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4134) (2.6.0.3)
  - *ci*: Switch away from deprecated GHA idiom set-output [#4141](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4141) (2.6.0.3)
  - *ci*: Add vfx platform 2024 [#4163](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4163) (2.6.0.3)
  - *ci*: Fix Windows CI, need to build newer openexr and adjust boost search [#4167](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4167) (2.6.0.3)
  - *ci*: Adjust GHA upload-artifact action version [#4179](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4179) (2.6.1.0)
  - *ci*: Allow triggering CI workflow from web [#4178](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4178) (2.6.1.0)
  - *ci*: Make one of the Mac tests build for avx2 [#4188](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4188) (2.6.1.0)
  - *ci*: Enable Windows 2022 CI tests [#4195](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4195) (2.6.1.0)
  - *ci*: Update scrorecard workflow to fix breakage [#4201](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4201) (2.6.1.0)
  - *ci*: Fix broken Windows CI by building our own libtiff [#4214](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4214) (2.6.2.0)
  - *ci*: Typo in build_libtiff.bash [#4280](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4280) (2.6.2.0)
  - *ci*: For Windows CI, build only release of vcpkg packages [#4282](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4282) (2.6.2.0)
  - *ci*: New tets: oldest, hobbled, localbuilds [#4295](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4295) (2.6.2.0)
  - *ci*: Fix GHA CI after they upgraded nodejs [#4324](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4324) (2.6.3.0)
  - *ci*: Sanitizer new warnings about signed/unsigned offsets in openexr [#4351](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4351) (2.6.3.0)
  - *ci*: Deal with CentOS 7 EOL and disappearance of yum mirrors [#4325](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4325) (2.6.3.0)
  - *ci*: CI sanitizer test improvements [#4374](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4374) (2.6.3.0)
  - *ci*: Add a workflow that builds docs [#4413](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4413) (2.6.6.0)
  - *ci*: Streamline the old MacOS-12 CI test [#4465](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4465) (2.6.6.0)
  - *ci*: Test against OpenEXR 3.3 and deal with its 4.0 bump [#4466](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4466) (2.6.6.0)
  - *ci*: Make scrorecards workflow not fail constantly [#4471](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4471)
  - *ci*: Limit when automatic docs building ci happens [#4496](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4496) (3.0.0.1)
  - *ci*: Retire deprecated macos12 runner, try beta macos15 [#4514](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4514) (3.0.0.1)
  - *ci*: Remove tests on Windows-2019 GitHub runner [#4793](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4793) (3.1.3.0)
  - *ci*: Fix broken bleeding edge CI [#4798](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4798) (3.1.3.0)
  - *ci*: Various ccache save/restore improvements for CI runs [#4797](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4797) (3.1.3.0)
  - *ci*: Simplify gh-win-installdeps, no more vcpkg [#4809](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4809) (3.1.3.0)
  - *ci*: Bump 'latest' test versions [#4819](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4819) (3.1.3.0)
* Platform support:
  - *win*: Fix building failed from source on Windows [#4235](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4235) (by Vic P) (2.6.2.0)
  - *win + arm64*: Add arm_neon.h include on Windows ARM64 with clang-cl [#4691](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4691) (by Anthony Roberts) (3.1.3.0)

### 📚  Notable documentation changes:
  - *docs*: Convert code examples within the docs to tests that are built
    executed as part of the testsuite. [#3977](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3977) [#3994](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3994) (2.6.0.0, 2.5.3.1)
    [#4039](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4039) (by Jeremy Retailleau) [#4444](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4444) (by Ziad Khouri) [#4456](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4456) (by pfranz) [#4455](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4455) (by Ziad Khouri)  [#4460](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4460) (by Lydia Zheng) [#4458](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4458) (by Danny Greenstein) (2.6.6.0) (3.0.0.0) [#4468](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4468) (by pfranz) (3.0.0.1)
  - Spruce up the main README and add "Building_the_docs"
    [#3991](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3991) (2.6.0.1, 2.5.3.1)
  - *docs*: Make an example of doc-to-test in the imagebufalgo chapter [#4012](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4012) (2.6.0.1)
  - *docs*: Convert examples within the imagebufalgo chapter. [#4016](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4016) (by Jeremy Retailleau) (2.6.0.1)
  - *docs*: Added tests for Simple Image input and updated rst [#4019](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4019) (by Calvin) (2.6.0.1)
  - *docs*: Convert make_texture doc examples to tests [#4027](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4027) (by Danny Greenstein) (2.6.0.1)
  - *docs*: Fix RTD configuration for v2 [#4032](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4032) (2.6.0.1)
  - *docs*: Update INSTALL.md to reflect the latest versions we've tested against [#4058](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4058) (2.6.0.1)
  - *docs*: Fix typo [#4089](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4089) (2.6.0.1)
  - *docs*: Minor change to formatting and naming [#4098](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4098) (2.6.0.2)
  - *docs*: Fix link to openexr test images [#4080](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4080) (by Jesse Yurkovich) (2.6.0.2)
  - *security*: Document CVE-2023-42295 (2.6.0.1)
  - *docs*: Fix broken IBA color management documentation [#4104](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4104) (2.6.0.3)
  - *docs*: Update SECURITY and RELEASING documentation [#4138](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4138) (2.6.0.3)
  - *docs*: Fix tab that was missing from the rendering on rtd [#4137](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4137) (2.6.0.3)
  - *docs*: Fix python example [#4139](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4139) (2.6.0.3)
  - *docs*: Fix some typos and add missing oiiotool expression explanations [#4169](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4169) (2.6.1.0)
  - *docs*: Update INSTALL.md for windows [#4279](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4279) (by Mel Massadian) (2.6.2.0)
  - *doc*: Add missing documentation of ImageBuf locking methods [#4267](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4267) (2.6.2.0)
  - *doc*: Fixes to formatting and sphinx warnings [#4301](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4301) (2.6.2.0)
  - *docs*: Clarify that IBA::rotate params are pixel coordinates [#4358](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4358) (2.6.3.0)
  - *docs*: Clarify TextureSystem::create use of imagecache when shared=true [#4399](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4399) (2.6.3.0)
  - *docs*: Fix typo where apostrophe was used for possessive of 'it' [#4383](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4383) (by Joseph Goldstone) (2.6.3.0)
  - *docs/security*: Document CVE-2024-40630 resolution (2.6.3.0)
  - *docs*: IBA::st_warp was missing from the documentation [#4431](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4431) (2.6.6.0)
   - *docs*: Move some docs files around [#4470](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4470) (2.6.6.0)
  - *docs*: Various minor fixes [#4477](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4477) (3.0.0)
  - *docs*: Add documenting comments where missing in string_view and span [#4478](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4478) (3.0.0)
  - *docs*: Fix typo in description of Strutil::parse_values [#4512](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4512) (3.0.0.1)

### 🏢  Project Administration
  - *admin*: Repo rename -- fix all URL references [#3998](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3998) [#3999](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3999)
  - *admin*: Alert slack "release-announcements" channel upon OIIO release [#4002](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4002) [#4046](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4046) [#4047](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4047) [#4079](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4079) (2.6.0.3)
  - *admin*: Relicense more code under Apache 2.0 [#4038](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4038) [#3905](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/3905)
  - *admin*: Account for duplicate emails in the .mailmap [#4075](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4075) (2.6.0.2)
  - *admin*: Add a ROADMAP document [#4161](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4161) (2.6.1.0)
  - *docs*: Better documentation of past CVE fixes in SECURITY.md [#4238](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4238) (2.6.2.0)
  - *admin*: More CLA explanation and how-to links [#4318](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4318) (2.6.2.0)
  - *admin*: Add deprecation updates to the RELEASING checklist [#4345](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4345) (2.6.3.0)
  - *admin*: Document my git-cliff workflow for release notes [#4319](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4319) (2.6.3.0)
  - *admin*: Change docs and comments references master -> main [#4435](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4435) (2.6.6.0)
  - *admin*: Update OpenImageIO Roadmap [#4469](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4469) (by Todica Ionut) (2.6.6.0)
  - *admin*: Update SECURITY.md for 3.0 beta [#4486](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4486) (3.0.0.0)
  - *admin*: Remove stale intake documents [#4815](https://github.com/AcademySoftwareFoundation/OpenImageIO/pull/4815) (3.1.3.0)



--------------

For older release notes, see:
* [CHANGES-2.x](https://github.com/AcademySoftwareFoundation/OpenImageIO/blob/main/docs/CHANGES-2.x.md).
* [CHANGES-1.x](https://github.com/AcademySoftwareFoundation/OpenImageIO/blob/main/docs/CHANGES-1.x.md).
* [CHANGES-0.x](https://github.com/AcademySoftwareFoundation/OpenImageIO/blob/main/docs/CHANGES-0.x.md).


<!-- SPDX-License-Identifier: CC-BY-4.0 -->
<!-- Copyright Contributors to the OpenImageIO Project. -->
