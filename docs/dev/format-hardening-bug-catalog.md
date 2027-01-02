<!-- SPDX-License-Identifier: CC-BY-4.0 -->
<!-- Copyright Contributors to the OpenImageIO Project. -->

# Bug catalog for OIIO input readers

Maintained by the `oiio-input-security-audit` agent skill
(`.agents/skills/oiio-input-security-audit/SKILL.md`), which reads it
during audits and updates it after each fix. Humans may edit it too.

Each entry: pattern, how to find it, fix shape, a real example. Grep from the
repo root; narrow to the plugin dir under audit.

Append new classes at the end of their section (see "Feeding new lessons
back" in SKILL.md). Keep entries short.


## A. Size, extent, and allocation

### A1. Allocation before validation
Header dims drive an allocation or an expensive library call before
`check_open()`/`check_compression_ratio()` runs.
- Find: `grep -n "check_open\|check_compression_ratio" <plugin>`; compare line
  numbers with the first `resize|reserve|new |malloc|make_unique|vector<` and
  the first decode call (`jpeg_start_decompress`, `jpeg_read_coefficients`,
  `opj_decode`, `heif_decode_image`, `WebPDecode`, `JxlDecoder`).
- Fix: validate right after the header is parsed, before the call.
- Seen: jpeg (progressive: checks ran after `jpeg_read_coefficients`), webp
  (check after the decoded-image alloc), jpeg2000 (check after `opj_decode`),
  HTJ2K path (no check at all; plugin had TWO codepaths, guard both).
- Also: plugins with two decode paths (C++ and C API in openexr, OpenJPEG and
  OpenJPH in jpeg2000, DIB and embedded PNG in ico) need the guard on each.

### A2. Reader with no check_open at all
- Find: plugins where `check_open` is absent (heif, fits, zfile were).
- Gotcha: formats that allow an empty image (FITS 0x0 HDU) must guard
  `width>0 && height>0` before calling check_open.

### A3. Limits applied to only part of the spec
`check_open` once applied `limits:resolution` only to the data window; a tiny
EXR declaring a 2^28-wide tile or 838M display window got through and later
`read_tiles`/maketx tried to allocate terabytes. Check tile dims, display
window, z/depth, subimage count, mip levels, frame counts, and the
"ImageBuf allocation failed" path (ImageBuf ctor zeroed missing pixels).
- Also order checks so deterministic ones (resolution) run before
  memory-dependent ones (`limits:imagesize_MB`): a corrupt file should fail the
  same way on every machine.
- Also check every `full_*` assignment comes BEFORE `check_open`, or is
  bounded by hand. DPX set the display window from `xOriginalSize` after
  `check_open` (GHSA-pp9q-5jh6-grj5); a 715M-wide display window then
  overflowed the `int` tap-buffer size in `IBA::resize`. A bad display window
  cannot change pixels, so drop it unless `imageinput:strict` (fuzz fixtures
  carried junk like 0x7FC00000 there). Sweep: for each reader, awk for
  `full_(width|height|x|y) =` lines after the first `check_open(` line.

### A4. Declared length used to size a buffer without a file-size bound
- Find: `resize(` / `reserve(` / `assign(` / `vector<..>(n)` where n comes
  from the file (ICC length, thumbnail length, UserSize, layer channel length,
  string length prefix).
- Fix: compare against bytes remaining (not whole file size: the block starts
  after earlier headers), and use unsigned comparison for 64-bit fields (PSB
  data_length cast to int64 wraps negative and slips past a `<` guard).
- Seen: psd thumbnail (`length - 28` underflow), psd color data, psd layer
  channel data, dpx and cineon UserSize (compared to total file size, not
  remaining).
- Inside a dependency that opens the file by path (no IOProxy, no hook): if
  the layout it reads first is simple, pre-walk it in OIIO and bound every
  length/count by bytes remaining before calling the library. Remember
  `valid_file()` runs during format probing of ANY input, so a fuzzer on one
  format reaches every probing reader. Seen: openvdb `MetaMap::readMeta`
  via `valid_file` (found by the raw fuzz job). The pre-walk must follow
  every branch the library takes (openvdb no-grid-offsets files skipped the
  descriptor walk and OOMed in `GridDescriptor::read`), and must not assume
  the library rejects what the newest version rejects (OpenVDB < 14 only
  warns on a future file version, then keeps parsing).

### A5. Default-initialized buffer published after short read
A failed or short read leaves the tail of a buffer uninitialized, then the
buffer is published as metadata or pixels (disclosure of stale heap).
- Find: every `read(`/`gzread`/`ioread`/`ReadUserData`/`fread` whose return
  is ignored or only partially checked; `default_init_vector`, `resize` then
  read.
- Fix: treat short read as error (pixel => always hard error; metadata =>
  strict rule), never publish the unread tail.
- Seen: dpx UserData, zfile gzread (header and scanline), jpegxl input read,
  raw undebayered flips that returned true without writing the buffer,
  libcineon per-row reads (libdpx had been fixed, its sibling had not: when
  fixing a vendored lib, check its twin).

### A6. Pathological counts in names/vectors
- Find: loops generating one string/ustring per channel, `default_channel_names`
  style `reserve(nchannels)`, procedural readers parsing query args.
- Fix: bound the count BEFORE generating names. Even ImageSpec construction
  allocates, so `check_open` is too late for it; validate in the constructor
  path too.
- Seen: null reader (CHANNELS=-1 sign-extended into a vector resize and
  aborted with length_error; huge CHANNELS hung), ImageSpec::default_channel_names.

### A7. Unbounded resource use from metadata
Linear-in-input work or memory that is not a safety defect but amplifies:
XMP packet materialized twice (8.7x RSS), huge RATIONAL arrays, quadratic list
re-join. Fix with per-call budgets (xmp: 4096 attributes / 1 MB payload, depth
64). If a cap risks dropping legitimate metadata, it is a policy call: log as
P2 deferral and ask the maintainer.
- Re-storing a growing joined string per item is quadratic twice over: the
  copy, and every intermediate value interned as a never-freed ustring, so the
  memory outlives the ImageInput. Join locally, store once. Watch for the
  same accumulation across repeated decoder calls (one per JPEG APP13
  segment): gather the blocks and decode once. Plugins must do that with
  public API only, never `pvt::` helpers, since DSO plugins would make
  those a de facto ABI. Grep:
  `get_string_attribute(` followed by `spec.attribute(` of the same name.
  Example: iptc.cpp decode_iptc_iim.

### A8. Ratio guard run only on a proxy, never on the declared spec
A reader that sizes its ratio check from something other than the output
spec (sensor samples, compressed-stream geometry) can stay under the 1 GB
floor while the spec it then publishes is well over it.
- Find: `check_compression_ratio(` calls whose first argument is not
  `m_spec`/`spec`.
- Fix: keep the early proxy check if it guards an earlier allocation, and also
  call `check_compression_ratio(m_spec, filesize)` next to `check_open`.
- Seen: raw (pre-`unpack()` guard used `raw_width*raw_height*raw_bps/8`; RGB
  uint16 output was 4-6x that).
- Not this: a fuzz OOM where the spec passes `check_open` and is under the
  ratio floor, but the reader legitimately needs a multiple of the spec size
  (e.g. tiff RGBA fallback, 4 bytes/pixel). Valid files of that size need the
  same memory; it is a harness-limit issue (`docs/dev/fuzzing.md`), not a
  reader bug.

### A9. Whole-tile copy into a rectangle-sized buffer
A format override of `read_native_tiles` computes destination strides from
the requested rectangle but copies `tile_width x tile_height` per tile, so a
partial edge tile overruns the caller's buffer (and scrambles earlier rows).
Internal callers pass only whole-tile ranges, so it shows only through the
public API with a rectangle-sized buffer.
- Find: overrides of `read_native_tiles`; `copy_image(` passed
  `m_spec.tile_width`/`tile_height` with a rect-derived `ystride`.
- Fix: per tile, `xw = min(xend - x, tile_width)` (same for y, z), copy that
  extent and step by it, as the base-class `ImageInput::read_native_tiles`.
- Seen: exr (#5295); tiff serial and parallel-decompress paths.


### A10. Full decode in open(); library working memory outside the limits
A reader that decodes all pixels inside `open()` makes header-only callers
(`iinfo`, ImageCache spec queries) pay full time and memory, and a small valid
file with a large flat image becomes a cheap DoS. Separately, a decoder
library's internal working memory can be several times the output buffer, so
`limits:imagesize_MB` (checked by `check_open` on the spec) understates peak
use. Neither is a ratio-guard problem when the format legitimately reaches
extreme ratios (C2 N/A).
- Find: `open()` loops that run to a full-image/success event, or allocate the
  pixel buffer; library decoders that accept a custom allocator but get none.
- Fix: `open()` decodes headers only and releases the decoder; decode lazily
  on first pixel read, under the ImageInput lock, freeing the decoder after.
  Hand the library a counting allocator capped at a measured multiple of
  `limits:imagesize_MB` (the limit promises the decoded size, not peak
  decode memory); on refusal, report which limit to raise. The cap counts
  requested bytes, which can exceed touched (RSS) bytes, so measure the
  library's worst valid case before picking the multiple.
- Seen: jpegxl (`JxlMemoryManager`, lazy decode).

### A11. Channel-subset tile indexed with the file's channel count
ImageCache tiles for files with more than `max_tile_channels` channels hold
only the requested channel range, but a sampler steps texels by the file's
`nchannels`, reading up to `nchannels/subset - 1` tiles past the buffer.
Reachable from any file whose type routes to that sampler (volume FITS,
2D file tagged "Volume Texture"); returns heap bytes as texel values.
- Find: `grep -n "dims.nchannels \*\|pixelsize(" src/libtexture/`; any texel
  offset or stride near a `TileID` built with `tile_chbegin/tile_chend`.
- Fix: stride by `id.nchannels()` (or `tile->pixelsize()`), as the 2D
  samplers do.
- Seen: texture3d closest and bilinear samplers (GHSA-4fr9-9vp6-r84m).

### A12. Canvas not cleared before a partial first frame
Animated formats define a canvas and frames that may cover only a
sub-rectangle. Decoding frame 0 straight into an uninitialized (or reused)
canvas buffer publishes the uncovered pixels: stale heap on first read, a
later frame's pixels after a backtrack re-read.
- Find: `new T[]`/`default_init_vector` canvas buffers in readers with
  frame offsets (`x_offset`, `left`, ANMF/fcTL/GCE rectangles); check what
  frame 0 does outside its rectangle.
- Fix: clear the canvas (transparent black) before decoding a frame 0 that
  does not cover it.
- Seen: webp (GHSA-777x-c5pw-w3wf). gif already clears at subimage 0.

## B. Integer arithmetic

### B1. 32-bit product feeding a 64-bit use
`width*height*bytes` or `width*nchannels` computed in `int`/`uint32_t`, then
used for allocation, indexing, or loop count.
- Find: `grep -nE "width *\* *|height *\* *|nchannels *\* *|\* *(depth|bps|bits)"`
  and check each operand's type; look for `int`/`uint32_t` locals and struct
  fields; `(int)` casts; `size_t(a*b)` where the multiply happens before the
  cast; LLP64 `uLong` (Windows) in zlib calls (`compressBound`).
- Fix: promote one operand first (`imagesize_t(w) * h * ...`), validate factors
  against format caps pre-multiply, make allocation and indexing use the same
  width.
- Seen: pnm (nsamples int wrap => OOB WRITE; per-scanline numbytes int trunc
  => OOB READ), psd ZIP layer buffer (uint32 undersized, 64-bit row offset
  => OOB read), jpegxl out-buffer sanity check (also false-rejected valid >4 GB
  images), raw (offsets int), openvdb dense-window math, tiff scratch,
  r3d scanline offset, scanline chunk size > 2 GB truncating to 0 then
  dividing by zero; iff (row-flip `(height-y-1)*width*bytespp` and tile
  `(iy*w+x)` indices in `int`; the open-time guard admits 65536^2, so image
  bytes exceed INT_MAX, the index wraps negative, and the flip memcpy does an
  OOB read+write -- #5593).
  openexr deep (classic `npixels = (yend-ybegin)*width` and core-reader
  per-chunk `w*h*chans` in `int`; a deep window of >= 2^32 pixels sizes the
  sample-count/pointer arrays from the wrapped value, then OpenEXR writes the
  real count past the end). Same function's tiled
  sibling was already widened; diff sibling paths for the same expression.
  gif writer (C10: canvas allocated with 64-bit size but `write_scanline`
  row offset `y*width*4` in `int`; 65535x16385 from a TGA bomb wraps
  negative => OOB write before the canvas. Vendored gif.h also counts
  pixels in `int`, so the writer caps pixels at `INT_MAX/4` like the reader
  -- GHSA-4263-cfpj-85m5). A correctly sized allocation does not clear the
  indexing math; check both.
- Note: when a dimension or plausibility cap is raised, re-audit every
  downstream offset/index multiply. The iff flip overflow (#5593) was exactly
  that -- #5284 raised the caps to 65536^2 without revisiting the 32-bit math.
- Note: widening a callee's parameter to 64-bit fixes nothing if a caller
  still computes the argument in `int`; grep every call site. tiff
  `invert_photometric(imagesize_t)` was widened, but the parallel tile path
  still passed `int tilevals = tile_pixels() * nchannels`; a >= 2 GB tile
  wrapped it negative, then sign-extended to a huge count (OOB write,
  GHSA-36m5-fqvv-3xgp).

### B2. Signed overflow / negation UB
- Find: `abs(`, unary `-x` on file-controlled signed fields, `right - left`
  with `(int)` casts, struct fields typed unsigned that really hold signed
  values.
- Fix: retype fields to what they hold, widen to int64 before subtracting,
  negate in 64-bit; then let `check_open` reject the range.
- Seen: bmp INT32_MIN height negation, psd layer rect `abs((int)r-(int)l)`.

### B3. Origin/offset overflow in generic read paths
A file-supplied data-window origin makes `y + spec.y + chunk` overflow `int`
in the generic `read_image`/`read_scanlines`/`read_tiles`; the wrapped range
writes past the caller's buffer. `check_open` now rejects origin+size overflow
and zero tile height/depth (which looped forever). When touching generic read
paths, step by 64-bit offsets and clamp partial edge tiles.
- Seen: DPX (origin must be set BEFORE `check_open` so it can see it); PSD
  applies the check per layer.

### B4. Off-by-one in range tests
- Find: `y > height`, `x > width`, `<= size`, `offset >= size` followed by a
  multi-byte read at that offset.
- Seen: bmp `read_native_scanline` allowed y==height; exif recursive IFD
  checked `offset < size` but then read a 2-byte count at `size-1`; sgi RLE
  loop read the run value byte one past the buffer when a scanline ended in a
  run count (the literal-copy branch had the check, the run branch did not).
  Sibling branches should have symmetric checks: compare them.

### B5. Sentinel values entering arithmetic
`size_t(-1)` "unknown type" from a size table multiplied by a count wraps the
bounds check (exif `tiff_data_size`). Find tables with -1/0 "unknown" returns
and every caller that multiplies the result.

### B6. Range test on a sparse enum
`v < 0 || v > LAST` lets the gaps through when the enum is not contiguous,
and the unlisted value then hits a `default:` that asserts or falls back.
- Find: range tests against an enum's last member; then check the enum for
  gaps (`= 4` after `= 2`).
- Fix: test membership explicitly; have the mapping's `default:` return a
  "bad" value (e.g. `TypeUnknown`), not `OIIO_ASSERT`.
- Seen: rla `ColorChannelType` etc. checked `<= CT_FLOAT` (4), so type 3
  reached `OIIO_ASSERT` in `get_channel_typedesc`.


## C. Library and IO return handling

### C-1. Ignored or unchecked returns
- Find: calls as bare statements; `bool ok = ...` never read; `(void)` casts;
  `OIIO_DASSERT`/`assert` standing in for a runtime check (compiled out in
  Release).
- Seen: dds `readimg_*` (truncated file decoded to black), r3d
  `DecodeVideoFrame` (undecoded buffer returned as success), raw
  `do_unpack`, jpeg2000 HTJ2K decode loops (logged error but continued), dicom
  `getInterData()` null (only DASSERT-guarded), ptex `getData`/`getTile` null
  once the library enters an error state, openvdb `readGrid` null,
  `gridPtrCast` null, jpegxl output close-time failures.

### C-2. Success returned after error logged
A function logs `errorfmt` but does not `return false`, or a later call
overwrites the failure. Callers then copy from an empty buffer. Check each
`errorfmt` is followed by an exit.

### C-3. Library state that is not exception/longjmp safe
- libjpeg/libpng use setjmp error managers; a `longjmp` over C++ objects with
  destructors leaks or is UB. Keep C++ objects out of the setjmp scope.
- OpenVDB/OpenJPH use exceptions; wrap in try/catch with catch-all; clamp
  exception text (OpenVDB embedded a multi-GB file-supplied string in the
  message; clamp to 1 KB).
- Process-global handlers: install once with static lifetime from a
  thread-safe static initializer (OpenJPH stored a pointer to a freed stack
  handler; later error => stack-use-after-return). Do not reinstall per
  `open()`: the globals are plain non-atomic and read from decode threads.

### C-4. Decoder-provided geometry disagreeing with the spec
Streams and rotated images can change geometry after the header.
- Seen: ffmpeg frame size/pix_fmt changes mid-stream (smaller frame read past
  its end); ffmpeg gray movies set one plane but nchannels=3 (3x over-read);
  heif `irot` with `oiio:reorient=0` (spec swapped w/h, libheif returned the
  stored plane); raw returned channel count vs spec; tiff CMYK->RGB
  (`m_spec.nchannels`=3 while `m_inputchannels`=4: tile path unpacked 4
  values into 3-channel buffer); tiff libtiff RGBA fallback (JPEG with
  SamplesPerPixel != 3) kept header nchannels while the RGBA buffer holds
  4 bytes/pixel, so spp > 4 over-read the heap (clamp to 4 and drop an
  alpha index past the clamp); jpeg2000 OpenJPH path assumed every
  component full-res, so subsampled ones hung `codestream::pull()` and read
  `w` samples from shorter lines (now pulled per component at its own
  size and replicated). Fix: compare decoder-reported dims, channel
  count, and stride against the spec before every copy-out; size scratch
  buffers from the decoder-reported values, not the header.
- Colorspace tag selecting a fixed-width conversion: a file-supplied tag
  picks a converter that touches N samples per pixel with no check that
  nchannels >= N. Find: per-pixel `p[i+1]`/`p[i+2]` in `*_to_rgb` helpers;
  trace what gates the call. Seen: jpeg2000 sYCC (`colr` EnumCS 18) on a
  1-channel image, 2 samples OOB read+write past every scanline.
  Fix: gate on channel count too (`nc >= 3`).
- Uninitialized packet structs: `av_packet_alloc()`, not stack AVPacket,
  because `av_read_frame` does not init on failure.

### C-5. Null model state after "success"
open() returns true with a member still null (jpegxl basic-info without an
image-out buffer => null deref in read_native_scanline). After the decode
loop, assert every member later dereferenced.

### C-6. Varargs getter called with the wrong argument convention
`TIFFGetField` is unchecked varargs. Field metadata (`TIFFFieldPassCount`,
`TIFFFieldReadCount`) describes custom/Exif tags, but standard tags use the
hand-written `_TIFFVGetField` cases, which can differ. Extra or wrong-width
pointers get written through: stack smash on any file carrying the tag.
- Find: generic helpers that pick `TIFFGetField(tif, tag, &count, &ptr)` from
  field metadata; check each standard tag routed there against libtiff's
  `tif_dir.c` getter case.
- Seen: tiff `TIFFTAG_INKNAMES` (passcount=1 in the field table, getter takes
  only `const char**`) via `safe_tiffgetfield`: 8-byte pointer into a 4-byte
  count on every multi-ink file (#5595). Fix: call the getter directly with
  libtiff's documented arguments. Ink walk also trusted `NumberOfInks`, which
  older libtiff (4.3.0) does not reconcile with the string: clamp to `nchannels`.

### C-7. Flat read entry point not gated on a variant storage mode
A reader that supports a second storage mode (deep) through separate entry
points must reject that mode in the flat ones. Otherwise the decoder is set up
for the wrong layout and writes per-sample data into a per-pixel buffer.
- Find: every flat `read_native_*` that reaches the decode call; check it
  tests `spec.deep` (or equivalent) first. Overloads that only delegate need
  no check.
- Seen: openexr core reader flat scanline/tile paths ran `exr_decoding_run`
  on deep parts; OpenEXR's deep unpacker wrote every sample, overrunning the
  caller's buffer with file bytes (`iconvert` on any dense deep file).
  The classic reader was safe by accident (no flat
  part object for deep). Fix: `errorfmt` + `false` on `spec.deep`.
- Also check the callers: a reader-side guard only turns the overrun into a
  failure. The `ImageInput` base flat `read_*` wrappers now reject deep for
  every format; `iconvert` lacked a deep path and needed one. ImageBuf,
  oiiotool, maketx, idiff were already deep-aware.

### C-8. Memory bug in an older release of a dependency
Fuzz stack ends inside the library; reproduces only with the version CI
builds. Confirm with a few-line harness against that version's source (ASan
build, no OIIO), then check the latest release.
- Per SECURITY.md, a bug that needs anything but the latest dependency
  release is not an OIIO vulnerability. If the latest release fixes it, the
  fix is version bumps only: the auto-builder (`src/cmake/build_<dep>.cmake`,
  plus `src/build-scripts/build_<dep>.bash`), and, since the fuzz CI takes
  most deps from the ASWF container (check the job log for the version it
  found), add the dep to `OpenImageIO_BUILD_LOCAL_DEPS` in `fuzz.yml`. Also
  build locally anything that links the dep (OpenEXR links openjph), else
  two copies get linked. Add an OIIO-side workaround only if exceptionally
  simple. If the latest release still has it, report upstream.
- Seen: OpenJPH 0.32.0 `param_nlt::read` overflowed a heap buffer on
  LUT-style NLT markers with 8-bit points; fixed in 0.33.0.
- Before settling for a bump, find out why the new release rejects the file
  and try variants. libtiff 4.7.2 rejected the fuzzer's file, but not the
  same defect with slightly different tag counts (C-9).

### C-9. Library repairs a corrupt index and "reads" absent data
A lenient library patches up a bad offset/size table, so reads of blocks that
are not in the file succeed with made-up pixels. A tiny file then costs the
full declared image, which can sit under the 1 GB floor of the ratio guard.
- Find: warnings such as "ignoring and calculating"; a fuzz timeout whose
  stack is ordinary per-pixel work.
- Fix: check the library's offset for each block before reading it. Do not
  reject at open: the blocks that are present stay readable.
- Seen: tiff, uncompressed with a short TileOffsets/StripOffsets. libtiff
  zero-fills the offsets, and estimates the byte counts if the first two
  differ, so each missing tile or strip decoded from offset 0, the file
  header (`check_strile_offset`).


## D. Structure walking: loops, recursion, state

### D1. Self-referential or non-advancing chains
- Find: loops that follow a next-offset/next-IFD/next-subimage/next-chunk.
- Fix: require strict forward progress (rla `NextOffset` must point past the
  current header) and/or a seen-set; plus a depth cap for recursion (exif IFD
  depth 32, xmp nesting 64).
- Watch: a fresh seen-set per nested handler re-walks IFDs. A depth cap does
  NOT make that safe: it bounds height, not fan-out, so K pointers per level
  give K^depth work (exif Canon MakerNote, 140 bytes hung for seconds,
  GHSA-v6gq-pf2c-3w4x). Every re-entry path must share one visited set.

### D2. Stack exhaustion
- Find: recursion over file nesting; `alloca`/`OIIO_ALLOCA` with a
  file-controlled count (assert compiled out under NDEBUG). Use
  `OIIO_ALLOCATE_STACK_OR_HEAP`.

### D3. Failed seek leaves a half-switched reader
Readers that parse the target subimage header into `m_spec` before deciding to
accept it, then return false without undoing it, leave `m_subimage`/state
mismatching the decoder. Then `seek_subimage()`'s "already there" early-out lies.
- Fix: on rejection, reset to "no current subimage" (index -1), and put the
  early-out AFTER the range check so `seek_subimage(-1, ...)` cannot match the
  sentinel. Also check subimage-to-item-id style lookups for off-by-one.
- Seen: tiff, then dds, dpx, fits, gif, heif (id lookup off by one), ico,
  openexr, ptex (adopted face res before checking mip level), rla.
- Library variant: `WebPDemuxGetFrame` clears the caller's iterator on
  failure, so probing one past the last frame wiped the live one. Seek into a
  temporary and commit it on success. Seen: webp (hidden by a decode retry).
- Note: reopening an ImageInput after a SUCCESSFUL close() is not a supported
  contract; don't report that as a defect. Only argue per-file state reset on
  its own merits.

### D4. Wrong chain: caller of the reader
The reader may be safe but the tool using it is not: oiiotool dereferenced
specs of a failed read (no subimages); idiff/`--diff` compared uninitialized
lazy ImageCache tiles after a failed pixel read and could report a false PASS.
Check callers that go through ImageCache (lazy reads: header opens, pixels
fail later) and procedural readers that claim `supports("procedural")`.
A cache in between must remember the failure: ImageCache autotiling entered
the neighbors of a failed tile as valid, and a repeat request for a failed
tile found it in cache and returned success, both with uninitialized pixels.
Test the second request and the neighbors, not only the first failure.

### D5. Lookup that inserts a default
`std::map::operator[]` on a file-derived key silently inserts a null pointer
(or zero) for an id the file never declared, which is later dereferenced.
- Find: `grep -nE "std::(unordered_)?map<.*\*>"` in readers, then each
  non-const `[...]` read on it.
- Fix: `find()`; a missing required id is a hard error.
- Seen: psd layer channel ids (#5594).

### D6. Explicit-subimage read using the current `m_spec`
`read_*(subimage, miplevel, ...)` must lock and `seek_subimage()` before
reading any geometry from `m_spec`/`spec()`. Otherwise another thread (or an
earlier seek) leaves `m_spec` on a different, wider level and the row stride
overruns a buffer sized for the requested one.
- Find: in each `read_native_*`/`read_*` overload taking `subimage`, any
  `m_spec.`/`spec().` before `lock_guard` + `seek_subimage`, or with no seek.
  Single-thread repro: `seek_subimage(0,0)` then read a smaller mip.
- Fix: lock, seek, then use `m_spec`; or use `spec_dimensions()`.
- Seen: base `ImageInput::read_native_scanlines` loop (every reader without
  its own override: dds, ico, ...); classic openexr all-channel wrapper
  (`m_spec.nchannels`); psd RLE byte swap, in a helper (`decompress_packbits`)
  called from a `read_native_scanline` that does not seek.

### D7. Shared or overlapping sub-blocks re-decoded per reference
A table of entries each holding (offset, size) lets many entries point at the
same or overlapping data. Each is cheap alone, but T entries times an
N-element block is O(size^2) time; distinct overlapping string suffixes are
O(size^2) memory (strings become ustrings and are never freed). Distinct
attribute names also make `ImageSpec::attribute` (linear find) quadratic.
- Find: per-entry loops that seek to `entry.offset` and loop on a count read
  from there; per-entry `spec.attribute` with file-derived names.
- Fix: bound inner counts by the entry's own size; cap the entry count; charge
  decoded bytes against a budget proportional to the blob size.
- Seen: icc mluc/text/desc tags (GHSA-m4j3-vvxr-9jp7).

### D8. Block-relative row index in a file offset
A per-row file offset built from the row's index within the requested block
(`line`) instead of its absolute row (`line + y1`) is right only when the
block starts at row 0. Whole-image reads (oiiotool force-reads files under
50 MB) hide it; one-row scanline reads or ImageCache autotiles expose it.
- Find: in multi-row read loops, each term of the offset; padding/stride terms
  are the usual culprit.
- Test: read one scanline at a time, or a block not starting at row 0.
- Seen: libcineon and libdpx end-of-line padding.

### D9. Loop bound re-read while the body grows the container
`for (i = 0; i < count(); ++i)` whose body inserts elements re-visits the new
ones, and each insert that shifts or regrows storage is itself O(n). A few KB
of input can then cost O(n^3)-O(n^4) time. Snapshotting the count is NOT a fix
when inserts shift indices (it skips originals).
- Find: loop bounds that call a size getter (`samples(`, `size()`) where the
  body calls `insert*`/`split`/`set_samples`; per-element `set_capacity(+1)`
  or `vector::insert` in a loop; O(n^2) pairwise "precount" loops.
- Fix: compute the full result size first, allocate once, fill in one pass
  (back to front for in-place expansion); compact deletions in one pass; bound
  the result by `limits:imagesize_MB`.
- Seen: `DeepData::merge_deep_pixels` / `IBA::deep_merge`
  (GHSA-984v-h3xp-jfg2), also `sort()` alloca (D2) and `merge_overlaps`
  per-sample erase.

### D10. Per-subimage decision applied to per-level geometry
Each MIP level of a file may differ in tiling (TIFF re-reads it per
directory), but a flag computed in the level loop and stored once per
subimage reflects only some levels. A read of another level then takes the
wrong path with that level's buffer size and stride.
- Find: in `ImageCacheFile::open`'s per-level loop, assignments to `si.*`;
  any per-subimage flag consulted with a `miplevel` in hand.
- Fix: store the flag per level (`LevelInfo`); check the buffer covers the
  read before a whole-level read into a tile buffer.
- Test: two-level TIFF texture, one level tiled and the other striped, both
  orders, read through ImageCache/testtex.
- Seen: ImageCache `untiled`/`autotiled` (GHSA-68mp-2mf7-656h): whole level
  read into one tile's buffer.

### D11. Whole-canvas work per small or failed frame
A tiny frame on a huge declared canvas costs a full-canvas pass (premult,
composite) per frame, and again per retry, even when the frame didn't decode.
A 144-byte file can then take a minute. Re-running an in-place premult over
the whole canvas also corrupts pixels left by earlier frames.
- Find: `ImageBufAlgo` calls or full-canvas loops in per-frame decode with no
  ROI; decode status checked only after post-processing; decode retries.
- Fix: check the decode result first, limit the work to the frame's
  rectangle, and don't retry a deterministic failure.
- Seen: webp (fuzz timeout).


## E. Alignment and pointer formation

### E1. Misaligned typed loads from a byte blob
`*(const T*)(ptr + off)` at a file-controlled offset: UB and a fault on
strict-alignment CPUs. Use `memcpy` into a local. Same for `char16_t*`
reinterpretation of UTF-16 strings at odd offsets.
- Find: `grep -nE "\*\(const [a-z_0-9:]+ ?\*\)|reinterpret_cast<const"`.
- Seen: icc (header, tag table, mluc fields), exif interop IFD.

### E2. Out-of-bounds pointer formation
`base + file_offset` formed before the range check is UB even if never
dereferenced, and on 32-bit the uint32 sum can wrap past the check. Check
`range_in_bounds(offset, len, size)` in 64-bit FIRST, then form the pointer.
- Seen: icc tag/mluc ranges.

### E3. SIMD partial loads
Public-header helpers that read the full vector then mask (NEON
`vfloat4::load(values, n)` read 12 bytes past the buffer). Check `n<width`
branches in `simd.h`.

### E4. Unterminated fixed-width header strings
`char field[N]` read straight from the file, then passed as `const char*`
(attribute, `"{}"` format). A full-width field with no NUL makes strlen run
into later fields and past the struct, leaking adjacent heap (pointers) into
metadata. ASan is silent while the read stays inside the enclosing object.
- Find: `grep -nE "attribute\([^,]+, *m_[a-z]+\.header\.[a-zA-Z]+\)"` and
  `#define .*_SET_ATTRIB_STR`; any header `char[N]` used without a length.
- Fix: `Strutil::safe_string_view(field, sizeof(field))`.
- Seen: cineon slateInfo + reserved tail (pointer bytes in SlateInfo); dpx
  `DPX_SET_ATTRIB_STR` and Copyright/Software/DocumentName.


## F. Format-specific patterns worth re-checking everywhere

- RLE decoders: run count vs remaining output AND vs remaining input; zero
  length runs; run byte read at end of buffer; literal vs run branch symmetry;
  16-bit variants with half-width lengths.
- Packed-sample unpackers (DPX 10/12-bit methods A/B, 1-channel swap
  workaround): the group-of-N loop must confirm a full group remains.
  Check read-size rounding with N = 1 mod 3 (cineon `n += n % 3` dropped the
  last word).
- Per-channel fields the decoder ignores: the spec built from the max of all
  channels while the decoder uses channel 0 (cineon bit depth) leaves part of
  the output buffer unwritten. Reject mixes the decoder cannot handle.
- Palette/color-map indexing: bounds-check every index case, including
  bits-per-pixel variants.
- Container sub-block / extension lengths (GIF graphics control extension):
  confirm length before reading its fields.
- Metadata thumbnails, userdata, makernotes: length fields are attacker input.
- Headers whose count fields feed `resize` (FITS NAXIS: valid range 0-999).
- Channel naming before `check_open`: `default_channel_names()` names only
  up to `limits:channels`, so `channelnames[c]` for `c < nchannels` can write
  past the list. Grep `channelnames\[` in readers; loop over
  `channelnames.size()` or check it first. Seen: fits STOKES/BANDn, tiff
  shadow maps.
- Fixed-size per-channel arrays (`float m_bg[4]`, shifts/masks) indexed by
  a channel loop bounded by the file's channel count. Modes with arbitrary
  counts (PSD multichannel) overrun; ASan is silent while the read stays
  inside the object, so the symptom is corrupted pixels. Grep
  `m_\w+\[[0-9]+\];` and check each index. Seen: psd background color in
  alpha conversion.
- Zero-valued denominators from headers: bit depth 0 (raw_bps) collapsed
  declared_bytes to 0 and disabled the bomb guard; floor it. Check every
  divisor and every "declared size" that can legitimately evaluate to 0.
- Format identification: `valid_file` that only matches the extension, or that
  conflicts with another plugin (`.hdr` claimed by both hdr and raw).
- Writers that echo read metadata into XML/headers (xmp `encode_xmp` did not
  escape values from a hostile file: markup injection into every output file).
  Thumbnail metadata leaking to formats that can't hold a thumbnail.
- Writers that remap channel count for the library (jpeg 2ch -> 3 RGB):
  every buffer handed to the library, including close()-time padding of
  unwritten rows, must be sized from the library's row width, not
  `spec().scanline_bytes()`. Overread got compressed into the output (heap
  disclosure). Grep: `scanline_bytes()` near library write calls in
  `close()`. Example: GHSA-r845-rvjx-cm2w.
