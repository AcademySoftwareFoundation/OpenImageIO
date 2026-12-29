# Known issues from past audits of OIIO (update this list)

Problems found by `check-dependency-minmax` audits, with the date found,
their status, and the right fix once known. Mark resolved items instead of
deleting them while the lesson is still useful (for example, a fix that was
tried and had to be reverted).

From the 2026-12-29 audit (open unless noted):
- `linux-aswf` did not pass `oiio_python_bindings_backend` in its `with:`
  block (the other three job groups do), so its jobs all used `both`,
  whatever their matrix entry said. Line added 2026-12-29; confirm on the
  next audit that VFX2023-2025 use pybind11 and VFX2027 uses nanobind.
- RESOLVED (2026-12-29, pins removed): `fmt_ver` had no effect in the
  VFX2024 and ABI check jobs because their containers already have fmt
  (11.2.0). `WEBP_VERSION` had no effect in `all local builds` because
  `build_local_deps: all` builds the `build_WebP.cmake` default.
- `latest releases` pins fall behind quickly; recheck each audit. libjxl
  there comes from the `build_JXL.cmake` default, not a pin.

From the 2026-09-29 audit (all still to be resolved unless noted):
- `oldest` jobs used to set `BUILD_PNG_VERSION=1.6.0`, which nothing reads,
  so system libpng is used. Renaming it to `LIBPNG_VERSION=v1.6.0` made
  CI fail (building libpng 1.6.0 broke other dependencies on those
  machines), so the useless line was just deleted (2026-10). libpng in
  oldest/hobbled stays the system version (1.6.37); do not try to pin it.
- RESOLVED (seen 2026-12-29): `hobbled` showed libjpeg-turbo in spite of
  `USE_JPEGTURBO=0`. The switch that works is
  `OIIO_CMAKE_FLAGS="-DUSE_libjpeg-turbo=0"`.
- RESOLVED (seen 2026-12-29): ASWF container jobs used libtiff 4.0.9, below
  INSTALL's minimum of 4.1. Now 4.4.0 or 4.7.1.
- Latest-release jobs use apt ffmpeg/giflib/libheif/TBB/OpenCV/zlib/Python
  that are far older than the newest releases. (Their apt Imath 3.1.9 is
  RESOLVED, now 3.2.3.)
- RESOLVED (seen 2026-12-29): `bleeding edge` really builds OpenEXR and
  Imath from `main`.
- Imath: `build_openexr.bash` (used when a job sets `openexr_ver`) now
  builds the Imath that OpenEXR prefers (`OPENEXR_FORCE_INTERNAL_IMATH=ON`,
  installed next to OpenEXR) and exports `Imath_ROOT` so OIIO uses it.
  What "prefers" means varies: v3.1.0 -> Imath v3.1.1, v3.4.x -> v3.2.2,
  v3.5.x and main -> Imath `main` (override with
  `-DOPENEXR_IMATH_TAG=...` in `OPENEXR_CMAKE_FLAGS`). Imath main reports
  its version as 3.2.0. Jobs with no `openexr_ver` (ASWF containers) still
  use the container's Imath. Added 2026-09-30, confirmed working
  2026-12-29. A separate `IMATH_VERSION`
  selector was tried and dropped as unnecessary for now.
- OIIO's own OpenEXR auto-build (`build_OpenEXR.cmake`) passes
  `-D Imath_DIR=...` so OpenEXR uses the same Imath as OIIO.
- RESOLVED (seen 2026-12-29): OpenJPH was always the `build_openjph.cmake`
  default. Jobs now test 0.21.2 (the minimum) through master.
- Minimums not tested by any job: libjpeg 9, libjpeg-turbo 2.1, zlib
  1.2.7 to 1.2.10, OpenJPEG below 2.4, OpenVDB 9, TBB 2018 to 2019,
  giflib 5.0, libheif below 1.19, libjxl below 0.11.1, DCMTK below 3.7,
  Qt5 below 5.15, ffmpeg below 4.4, clang 10, MSVS 2017/2019.
- INSTALL.md documents maximums newer than any CI job tests: clang 22,
  jpeg-10. Left as is unless the user asks to lower them (SKILL.md step
  7). (ffmpeg was on this list; RESOLVED, CI tests 9.1.)
