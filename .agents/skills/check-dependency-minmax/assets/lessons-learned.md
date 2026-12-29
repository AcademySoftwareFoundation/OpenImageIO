# Lessons learned running the audit on OIIO (update this list)

Project-specific tips. Lessons that apply equally to OSL belong in
`SKILL.md` instead (see its "Project-specific files" section).

- Confirming "bleeding edge" builds main/master (method in SKILL.md step 2
  notes): a reported version equal to the last release is normal
  (2026-12-29: pugixml, libtiff, Freetype, OpenJPEG, OpenJPH, WebP, Ptex,
  libuhdr). Never pinned to main there: libjxl, robin-map (defaults).
- Some tags misreport their own version, so the pin is not being ignored:
  OpenEXR v3.1.13 says 3.1.11, fmt 10.1.1 says 10.1.0.
- NumPy is not in buildinfo, but `numpy-X.Y.Z` in the job logs (pip) shows
  it for the Windows, macOS, and oldest/hobbled jobs.
- The local `build/` may be from a release branch; compare
  `oiiotool --version` to main before trusting it for analysis I.
- Naive `sort -V | tail` on the tag lists of libjpeg-turbo, freetype,
  openjpeg, ffmpeg, and nanobind returns non-release tags; use the filters
  in `project.md`.
