<!-- SPDX-License-Identifier: CC-BY-4.0 -->
<!-- Copyright Contributors to the OpenImageIO Project. -->

# Per-format notes from the 2026 audit

Maintained by the `oiio-input-security-audit` agent skill
(`.agents/skills/oiio-input-security-audit/SKILL.md`), which reads it
during audits and updates it after each fix. Humans may edit it too.

What each reader needed, and which checks are deliberately N/A. Formats are
grouped by CLASS: how the reader is built, which decides how the audit is
done and where bugs tend to be. Class is NOT a statement of how important a
format is to users (targa and bmp are class A; raw, dpx, and ffmpeg are
among the most used). Priority is a separate, maintainer-set choice; see
"Choosing the target(s)" in SKILL.md.

What the class implies for effort:

- A: OIIO owns the parsing, so this is where arithmetic, RLE, and
  offset bugs live. Full census and a careful hunt of the size math. Most
  were already well hardened and needed only the bomb guard, but read the math
  anyway.
- B: the library owns decode. Check geometry from the decoder against the
  spec, every return, OIIO-owned buffers, and the metadata routes into the
  shared decoders. Bomb guard may be N/A (library has own limits).
- C: same as B but deeper in someone else's code. Do not hunt inside the
  dependency; log what is out of reach.
- D: audit the OIIO-side parsing only (ico delegates to png/bmp paths; null
  parses filename query args).

Check IDs (C1-C10) are defined in SKILL.md. "OK" = already satisfied.

## Class A. Hand-rolled parser (OIIO or vendored code does the decoding)

- targa: already hardened (check_open + bespoke plausibility guard); added seed.
- bmp: C2; INT32_MIN height negation; scanline y==height.
- dds: C2; propagate failed `readimg_*` returns (truncated decoded to black).
- psd: check_open + bomb guard; uint32 overflow undersized ZIP layer buffer;
  signed overflow in layer/mask rect; thumbnail/color-data/layer-channel
  length underflows; assert on layer-info length aborted debug builds;
  layer missing a required channel id gave a null ChannelInfo (#5594);
  >4-channel multichannel composite read past the 4-float background color
  in alpha conversion, and unassociate overflowed integer types;
  `read_native_scanline` does not seek, so helpers must not use `m_spec`
  (RLE byte swap did); PackBits 0x80 no-op was decoded as a repeat run.
- dpx: C2; 10-bit filled 1-channel swap overran a group of 3; UserData short
  read published uninitialized tail; large origin overflow in generic read
  paths (origin must be set before `check_open`). Out-of-range
  `x/yOriginalSize` (display window) dropped, or error if strict
  (GHSA-pp9q-5jh6-grj5). libdpx RLE unimplemented.
- cineon: C2 via `Filesystem::file_size` (no ioproxy); valid_file delegates to
  base open(). libcineon per-row reads ignored short reads (A5); UserSize
  unbounded and its short read ignored (A4); hard error, matching dpx.
  2026-10 re-audit: unterminated header strings (E4), negative TypeDesc
  arraylen for UserData, mixed channel bit depths (uninit output), 10-bit
  read-size rounding, EOL padding per block row not file row (D8), padding
  over INT_MAX, 64-bit offsets and Seek, missing close() on a reject path.
- sgi: C2; RLE16 short scanline (#5321); RLE run value byte past buffer for
  8-bit data (#5513).
- rla: corrupt RLE; `NextOffset` must advance; offset table indexed unchecked
  (field-rendered images halve height but not table); channel type 3 (gap
  in the CT_ enum) passed the range check and hit an assert (B6).
- iff: C2 open-time guard ahead of bespoke readimg check; heavily hardened.
  readimg offset/index math was still 32-bit after the dim caps rose to
  65536^2; promoted the flip-pass and tile indices to size_t (#5593). Raising
  a cap means re-auditing downstream offset math.
- pnm: two int-overflow OOB (nsamples write, scanline numbytes read) +
  C2. Bomb fixture must stay <= 65535/dim.
- hdr: C2 only (RGBE RLE decode bounds-checked). `.hdr` extension conflict
  with raw.
- fits: NAXIS count unvalidated -> `resize` OOM; no check_open (empty 0x0 HDU
  is legal); unknown BITPIX.
- softimage: C2 only; uses FILE* (no ioproxy), use `Filesystem::file_size`.
- zfile: reader lacked check_open (signed 16-bit dims -> gzread OOB write);
  unchecked gzread; C2.

## Class B. Glue over a mature codec/container library

OIIO validates geometry, checks returns, bounds its own buffers.

- tiff: raw-strip path ignored `TIFFReadRawStrip` csize<0 (bail like the tiled
  path); scratch sizing in 64-bit; CMYK/odd bit depths in the TILED path
  overflowed (`nchannels` 3 vs `m_inputchannels` 4); bad subimage left reader
  current. libtiff's own allocations are capped at `limits:imagesize_MB` via
  TIFFOpenOptions (single 4.5+, cumulative 4.6.1+); the IOProxy path must use
  `TIFFClientOpenExt` or the options are silently skipped; InkNames read with
  wrong `TIFFGetField` convention (stack smash, catalog C-6);
  `read_native_tiles` copied whole edge tiles into a rect-sized buffer
  (catalog A9); RGBA-interface fallback kept SamplesPerPixel > 4 as
  nchannels, over-reading the 4-byte/pixel buffer (catalog C-4); parallel
  tile path's MinIsWhite `tilevals` in `int` (catalog B1); ColorMap pointers
  null when libtiff's copy exceeds the memory cap (absent or malformed
  ColorMap is handled inside libtiff); 6/10/12/14-bit palette accepted but
  never unpacked (catalog C-1). Deferred:
  `iptcsize *= 4` int overflow (>0.5 GB field); `compressBound((uLong)...)` on
  LLP64.
- jpeg: C2 added; checks must precede `jpeg_start_decompress` /
  `jpeg_read_coefficients` (progressive). Exif/ICC/XMP routes go to the shared
  decoders. Writer (C10): 2-channel non-Y is written as 3 components; any
  buffer handed to `jpeg_write_scanlines` must be `input_components` wide
  (close() padding got this wrong, GHSA-r845-rvjx-cm2w).
- png: C2 added; rest OK. Chunk-borne eXIf/zTXt/iTXt are the routes into
  shared decoders (and unbounded size: PNG chunks have no small cap).
- gif: C2; short graphics-control extension OOB read; subimage stream position
  tracked separately from index. Writer (C10): canvas pixels capped at
  `INT_MAX/4` (gif.h int math) and row offset 64-bit (GHSA-4263-cfpj-85m5).
- openexr: C2 on BOTH the C++ and C-API readers; tile/display-window limits
  were missing from `check_open`; library bounds its own framebuffer (C6 left).
  Deep paths: pixel-count math must be 64-bit in BOTH readers (classic
  deep scanline + partial-tile tmpbuf, core `realloc_deepdata`); dims go to
  2^30, so `int` products wrap within the imagesize limit.
  Flat core-reader entry points must reject deep parts (C-7).
- jpeg2000: two codepaths (OpenJPEG, OpenJPH/HTJ2K) - guard both before
  decode; HTJ2K error handling continued after failure; zero components read
  past an array; OpenJPH global error handler needs static lifetime;
  sYCC conversion ran on 1-channel images (OpenJPEG sets SYCC from the
  `colr` box alone); subsampled components (OpenJPH path assumed
  full-res; hung in `pull`) now decoded at per-component size. Keep
  OpenJPH's pull order: it decodes the color transform (MCT) when
  component 0 is pulled, so MCT files must stay interleaved (needs
  equal subsampling; else rejected). Empty components hang `pull`;
  rejected. A tile-component with no columns (tiles narrower than the
  subsampling) crashes OpenJPH < 0.27 (`tile::pull` got its zero-width
  guard in 0.27.0); rejected only when built against those. Tile rows
  with no samples are skipped by every version. Don't fall back to
  OpenJPEG for HTJ2K: < 2.5 can't decode HT
  at all, and 2.5.4 mis-decodes odd-size subsampled HT.
  Open: truncated codestream decodes silently
  (no completeness signal from OpenJPH).
  OpenJPH 0.32.0 NLT heap overflow is a library bug fixed in 0.33.0;
  handled by version bumps only (C-8). OpenJPEG path: file
  smaller than 14 bytes per declared tile rejected before `opj_decode`.
- webp: check_open + C2 moved before the decoded-image allocation; no real
  bomb reachable (libwebp caps canvas, demux cross-validates). Canvas
  cleared before a frame 0 smaller than the canvas (A12; was uninitialized
  heap). Compositing of later frames is still approximate (deferral log).
  Fuzz timeout: full-canvas premult per frame, even on failed decode, then
  retried (D11); failed frame seek wiped the live iterator (D3).
- heif: had NO check_open; C2 N/A (libheif has its own limits); `irot` +
  `oiio:reorient=0` transposed dims => OOB read; subimage-to-item-id off by
  one.
- jpegxl: uint32 size check, unchecked `m_io->read()`, null `m_buffer` after
  basic-info-only; C2 N/A (extreme legit ratios). Writer: close-time failures
  must propagate. open() is header-only (streams the file in chunks); pixels
  decode on first read; libjxl allocations capped at 5x
  `limits:imagesize_MB` + 64 MB via `JxlMemoryManager` (catalog A10;
  libjxl 0.13 requests up to ~4.2x output for uint8, ~3x for 16-bit).
- raw: bomb guard before `unpack()`; `raw_bps` 0/format-code collapsed the
  guard; undebayered flip table covered 4 of 8 codes (returned true without
  writing: heap disclosure); 64-bit index bounded by the real allocation
  (`raw_width*raw_height`, not header geometry: Fuji rotated sensors).
  The pre-unpack guard sizes sensor data, not the output image, so C2 also
  runs on `m_spec` after `check_open` (A8). Open: Fuji unrotation,
  FilterPattern vs flip, LibRaw internals.
- dicom: null `getInterData()`/`getOutputData()` (DASSERT only); C2 N/A; no
  local samples or writer, so verified by inspection.
- ptex: header validator (#5265) good; null `getData`/`getTile` after lazy-read
  errors; fixtures generated by script, run.py expects clean rejection.

## Class C. Heavy or proprietary external framework

Glue-check only; log library internals as deferrals.

- ffmpeg: heap bounds (gray nchannels), mid-stream frame-size change,
  uninitialized AVPacket, unbounded loop on bad stream, check_open +
  C2 (1 GB floor stays: a valid one-frame movie reaches 13000:1). Open:
  extension-only `valid_file`, single-frame delay-capable codecs, all
  libavcodec internals.
- r3d: ignored `DecodeVideoFrame` status; unchecked clip geometry; failed
  `InitializeSdk` double-finalize; silent open failures. Not compile-verified
  (SDK proprietary). Open: ioproxy ignored, dead scaffolding.
- openvdb: check_open from grid bbox; C2 deliberately NOT added (sparse
  format: extent vs file size unrelated); unguarded `gridPtrCast`, tree walk,
  readGrid; exception text clamped; state not reset on re-open; header,
  file metadata and grid descriptors pre-walked in `open_vdb_file()` with every
  declared length/count bounded by file size (fuzz OOM in `MetaMap::readMeta`
  via `valid_file`); file versions >= 300 rejected; for stream-written files
  (no grid offsets) only the grid count and first descriptor are bounded.
  Open: OpenVDB `readGrid`, and grid data plus later descriptors of
  no-offset files, still read declared string lengths unbounded;
  `TypedMetadata::readValue` leaves value uninitialized.

## Class D. Container of other readers, or no file input

- ico: C2 on embedded-PNG path; DIB path capped 256x256.
- null: filename-query args unvalidated (see bug catalog A6).
- term: output-only, no ImageInput: N/A by construction.

## Shared decoders (audit units of their own)

- exif (`src/libOpenImageIO/exif.cpp`): short blob into TIFF header (#5322);
  recursive IFD count overread at size-1; `size_t(-1)` unknown-type sentinel
  wrapping bounds math (also made Exif 3.0 UTF-8 decode); IFD depth cap 32;
  alloca with file count; Canon MakerNote shares the outer IFD seen-set
  (fresh set + fan-out was exponential). Open: unbounded RATIONAL arrays.
- xmp (`xmp.cpp`): unbounded decode recursion (2.5 KB PNG segfaulted Release);
  quadratic list append and attribute scan; encoder did not escape values.
  Open: double materialization of packet; `decode_xmp` never reports failure;
  `string_is_rational(xmlname)` likely meant the value.
- iptc (`iptc.cpp`): repeatable-tag join re-stored per record (quadratic
  time and retained ustring memory), also across JPEG APP13 segments; now
  joined locally and stored once per tag; the JPEG reader gathers all
  APP13 segments' records and decodes them in one public-API call.
  No TIFF fixture: libtiff 4.1 reads tag 33723 only as LONG, 4.2-4.4
  only as UNDEFINED, so no static file reads on every supported libtiff.
- icc (`icc.cpp`): OOB pointer formation, misaligned loads, uint32 pointer
  math; all through memcpy and 64-bit `range_in_bounds`. Later: quadratic
  time/memory from tags sharing data (D7): mluc nrecords bounded by tag
  size, 1024-tag cap, decoded-bytes budget of 2x profile size.

## Cross-cutting sweeps that paid off

- check_open + check_compression_ratio in every reader lacking them (one
  batched commit, with bomb fixtures).
- Failed-seek state leak across 8 readers after the TIFF report.
- Callers: oiiotool failed-read deref, idiff/--diff comparing garbage.
- ImageSpec/ImageBuf constructors allocating from unvalidated counts.
- ImageCache trusts per-subimage summaries of per-level geometry (catalog
  D10); readers that vary tiling per MIP level reach it (tiff).
