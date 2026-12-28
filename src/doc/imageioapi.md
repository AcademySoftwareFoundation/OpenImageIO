% Copyright Contributors to the OpenImageIO project.
% SPDX-License-Identifier: CC-BY-4.0

# Image I/O API Helper Classes

(sec-typedesc)=

## Data Type Descriptions: `TypeDesc`

There are two kinds of data that are important to OpenImageIO:

- *Internal data* is in the memory of the computer, used by an
  application program.
- *Native file data* is what is stored in an image file itself
  (i.e., on the "other side" of the abstraction layer that OpenImageIO
  provides).

Both internal and file data is stored in a particular *data format*
that describes the numerical encoding of the values. OpenImageIO
understands several types of data encodings, and there is
a special class, `TypeDesc`, that allows their enumeration and
is described in the header file `OpenImageIO/typedesc.h`.
A `TypeDesc` describes a base data format type, aggregation into simple
vector and matrix types, and an array length (if
it's an array).

The remainder of this section describes the C++ API for `TypeDesc`.
See Section {ref}`Python Bindings<chap-pythonbindings>` for the corresponding Python
bindings.

:::{doxygenstruct} OIIO::TypeDesc
:members:
:::

A number of `static constexpr TypeDesc` aliases for common types exist
in the outer OpenImageIO scope:

```
TypeUnknown TypeFloat TypeColor TypePoint TypeVector TypeNormal
TypeMatrix33 TypeMatrix44 TypeMatrix TypeHalf
TypeInt TypeUInt TypeInt32 TypeUInt32 TypeInt64 TypeUInt64
TypeInt16 TypeUInt16 TypeInt8 TypeUInt8
TypeFloat2 TypeVector2 TypeVector2i TypeVector3i TypeFloat4
TypeString TypeTimeCode TypeKeyCode
TypeBox2 TypeBox2i TypeBox3 TypeBox3i
TypeRational TypeURational TypePointer TypeUstringhash
```

The only types commonly used to store *pixel values* in image files
are scalars of `UINT8`, `UINT16`, `float`, and `half`.

Note that the `TypeDesc` (which is also used for applications other than
images) can describe many types not used by OpenImageIO. Please ignore this
extra complexity; only the above simple types are understood by OpenImageIO as
pixel storage data types, though a few others, including `string` and
`MATRIX44` aggregates, are occasionally used for *metadata* for certain
image file formats (see Sections {ref}`sec-imageoutput-metadata`,
{ref}`sec-imageinput-metadata`, and the documentation of individual ImageIO
plugins for details).

(sec-stringview)=

## Non-owning string views: `string_view`

```{eval-rst}
.. cpp:type:: using string_view = basic_string_view<char>;

    `string_view` is a synonym for a non-mutable `string_view<char>`.
```

:::{doxygenclass} OIIO::basic_string_view
:members:
:::

> (sec-ustring)=

## Efficient unique strings: `ustring`

:::{doxygenclass} OIIO::ustring
:members:
:::

(sec-span)=

## Non-owning contiguous array views: `span` / `cspan`

:::{doxygenclass} OIIO::span
:members:
:::

Additionally, there is a convenience template:

```{eval-rst}
.. cpp:type:: template<typename T> cspan = span<const T>

    `cspan<T>` is a synonym for a non-mutable `span<const T>`.
```

(sec-span-1)=

## Non-owning image array views: `image_span`

:::{doxygenclass} OIIO::image_span
:members:
:::

> (sec-roi)=

## Rectangular region of interest: `ROI`

:::{doxygenstruct} OIIO::ROI
:members:
:::

In addition, there are several related helper functions that involve ROI:

:::{doxygenfunction} roi_union
:::

:::{doxygenfunction} roi_intersection
:::

% comment .. doxygenfunction:: get_roi

```{eval-rst}
.. cpp:function:: ROI get_roi (const ImageSpec& spec)
                  ROI get_roi_full (const ImageSpec& spec)

    Return the ROI describing spec's pixel data window (the x, y, z, width,
    height, depth fields) or the full (display) window (the full_x, full_y,
    full_z, full_width, full_height, full_depth fields), respectively.
```

```{eval-rst}
.. cpp:function:: void set_roi (const ImageSpec& spec, const ROI &newroi)
    void set_roi_full (const ImageSpec& spec, const ROI &newroi)

    Alters the `spec` so to make its pixel data window or the full (display)
    window match `newroi`.



 .. _sec-imagespec-orphaned:
```

(sec-imagespec)=

## Image Specification: `ImageSpec`

An `ImageSpec` is a structure that describes the complete
format specification of a single image. It contains:

- The image resolution (number of pixels) and origin. This specifies
  what is often called the "pixel data window."
- The full size and offset of an abstract "full" or "display" window.
  Differing full and data windows can indicate that the pixels are a crop
  region or a larger image, or contain overscan pixels.
- Whether the image is organized into *tiles*, and if so, the tile size.
- The *native data format* of the pixel values (e.g., float, 8-bit
  integer, etc.).
- The number of color channels in the image (e.g., 3 for RGB images), names
  of the channels, and whether any particular channels represent *alpha*
  and *depth*.
- A user-extensible (and format-extensible) list of any other
  arbitrarily-named and -typed data that may help describe the image or
  its disk representation.

The remainder of this section describes the C++ API for `ImageSpec`.
See Section {ref}`sec-pythonimagespec` for the corresponding Python
bindings.

:::{doxygenclass} OIIO::ImageSpec
:members:
:::

> (sec-deepdata)=

## "Deep" pixel data: `DeepData`

:::{doxygenclass} OIIO::DeepData
:members:
:::

> (sec-globalattribs)=

## Global Attributes

These helper functions are not part of any other OpenImageIO class, they
just exist in the OpenImageIO namespace as general utilities. (See
{ref}`sec-pythonmiscapi` for the corresponding Python bindings.)

:::{doxygengroup} OIIO_attribute
:::

%

:::{doxygengroup} OIIO_getattribute
:::

%

> (sec-miscutils)=

## Miscellaneous Utilities

These helper functions are not part of any other OpenImageIO class, they
just exist in the OIIO namespace as general utilities. (See
{ref}`sec-pythonmiscapi` for the corresponding Python bindings.)

:::{doxygenfunction} openimageio_version
:::

```{eval-rst}
.. cpp:function:: bool OIIO::has_error ()

    Is there a pending global error message waiting to be retrieved?
```

```{eval-rst}
.. cpp:function:: std::string OIIO::geterror (bool clear = true)

    Returns any error string describing what went wrong if
    `ImageInput::create()` or `ImageOutput::create()` failed (since in such
    cases, the ImageInput or ImageOutput itself does not exist to have its
    own `geterror()` function called). This function returns the last error
    for this particular thread, and clear the pending error message unless
    `clear` is false; separate threads will not clobber each other's global
    error messages.


```

:::{doxygenfunction} declare_imageio_format
:::

:::{doxygenfunction} is_imageio_format_name
:::

:::{doxygenfunction} get_extension_map
:::

:::{doxygenfunction} OIIO::set_colorspace
:::

:::{doxygenfunction} OIIO::set_colorspace_rec709_gamma
:::

:::{doxygenfunction} OIIO::is_colorspace_srgb
:::

:::{doxygenfunction} OIIO::get_colorspace_icc_profile
:::

:::{doxygenfunction} OIIO::get_colorspace_cicp
:::

:::{doxygenfunction} OIIO::equivalent_colorspace
:::

(sec-colorspaceproperties)=

## Color space properties

`ColorConfig::get_chromaticities()` and
`ColorConfig::get_transfer_function_gamma()` report a color space's primaries
and transfer function. See {ref}`sec-pythoncolorconfig` for the Python
bindings.

:::{doxygenfunction} OIIO::ColorConfig::get_chromaticities
:::

:::{doxygenfunction} OIIO::ColorConfig::get_transfer_function_gamma
:::

> (sec-startupshutdown)=

## Startup and Shutdown

:::{doxygenfunction} shutdown
:::

> (sec-envvars)=

## Environment variables

There are a few special environment variables that can be used to control
OpenImageIO at times that it is not convenient to set options individually from
inside the source code.

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_FONTS

    A searchpath for finding fonts (for example, when using by
    `ImageBufAlgo::render_text` or `oiiotool --text`). This may contain a
    list of directories separated by ":" or ";".
```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_OPTIONS

    Allows you to seed the global OpenImageIO-wide options.

    The value of the environment variable should be a comma-separated list
    of *name=value* settings. If a value is a string that itself needs to
    contain commas, it may be enclosed in single or double quotes.

    Upon startup, the contents of this environment variable will be passed
    to a call to::

        OIIO::attribute ("options", value);
```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_IMAGECACHE_OPTIONS

    Allows you to seed the options for any ImageCache created.

    The value of the environment variable should be a comma-separated list
    of *name=value* settings. If a value is a string that itself needs to
    contain commas, it may be enclosed in single or double quotes.

    Upon creation of any ImageCache, the contents of this environment
    variable will be passed to a call to::

        imagecache->attribute ("options", value);

```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_PLUGIN_PATH

    A colon-separated list of directories to search for OpenImageIO plugins
    (dynamically loadable libraries that implement image format readers
    and writers).

    This is a new name beginning with OpenImageIO 2.6.3. The old name
    ``OIIO_LIBRARY_PATH`` is still supported, but deprecated.

```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_TEXTURE_OPTIONS

    Allows you to seed the options for any TextureSystem created.

    The value of the environment variable should be a comma-separated list of
    ``name=value`` settings. If a value is a string that itself needs to
    contain commas, it may be enclosed in single or double quotes.

    Upon creation of any TextureSystem, the contents of this environment variable
    will be passed to a call to::

        texturesys->attribute ("options", value);
```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_THREADS
             CUE_THREADS

    Either of these sets the default number of threads that OpenImageIO will
    use for its thread pool. If both are set, ``OPENIMAGEIO_THREADS`` will
    take precedence. If neither is set, the default will be 0, which means
    to use as many threads as there are physical cores on the machine.
```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_METADATA_HISTORY

    If set to a nonzero integer value, `oiiotool` and `maketx` will by default
    write the command line into the ImageHistory and Software metadata fields of any
    images it outputs. The default if this is not set is to only write the
    name and version of the software and an indecipherable hash of the command
    line, but not the full human-readable command line. (This was added in
    OpenImageIO 2.5.11.)
```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_ENABLE_HWY

    Controls whether to use Google Highway SIMD library optimizations for
    ImageBufAlgo operations. If set to "1" (the default), Highway SIMD
    optimizations will be enabled for supported operations, providing
    significant performance improvements (typically 3-12x faster) on integer
    image types. If set to "0", these optimizations will be disabled and fall
    back to scalar implementations.

    This can also be controlled at runtime via::

        OIIO::attribute("enable_hwy", 1);  // enable (default)
        OIIO::attribute("enable_hwy", 0);  // disable

    Note: Highway SIMD optimizations are particularly beneficial for integer
    image formats (uint8, uint16, int8, int16, uint32, int32, etc.) and provide
    additional speedup for scale-invariant operations (add, sub, min, max,
    absdiff) that can operate directly on integer data without float conversion.

    This was added in OpenImageIO 3.2.

    NOTE: This is currently disabled by default while we are testing!
```

```{eval-rst}
.. cpp:var:: OPENIMAGEIO_PYTHON_LOAD_DLLS_FROM_PATH

    Windows only. Mimics the DLL-loading behavior of Python 3.7 and earlier.
    If set to "1", all directories under ``PATH`` will be added to the DLL load
    path before attempting to import the OpenImageIO module. (This was added in
    OpenImageIO 3.0.3.0)

    Note: This "opt-in-style" behavior replaces and inverts the "opt-out-style"
    Windows DLL-loading behavior governed by the now-defunct `OIIO_LOAD_DLLS_FROM_PATH`
    environment variable (added in OpenImageIO 2.4.0/2.3.18).

    In other words, to reproduce the default Python-module-loading behavior of
    earlier versions of OIIO, set ``OPENIMAGEIO_PYTHON_LOAD_DLLS_FROM_PATH=1``.
```


## Selecting an ABI

Starting with OpenImageIO 3.1, we ensure that an application or plugin built
against one version (say, 3.2) can be safely relinked against a newer minor
release of the library (say, 3.3) without recompilation. In general, it can
also be recompiled from source against the newer version of the headers with
no source modifications (though there are a few rarely encountered edge cases
where minor modifications may be needed).

To allow minor releases to introduce new functionality that would break
ABI/link backward-compatibility, some classes or functions may exist in more
than one version, so that programs compiled against an older release keep
working when linked with with a newer minor release of the library, while
allowing recompiled versions to use the updated functionality.

When compiling your application, you can choose which versions the plain
`OIIO::` names refer to:

- **To use the latest ABI (the default):** Do nothing special. As an example,
  `OIIO::ImageInput` get the newest version (at the time you compile), with
  all the newest features. Note that on rare occasions, moving to a new minor
  release of OpenImageIO may need very minor changes to your source code.

- **To Lock to an older ABI.** Define `OIIO_DEFAULT_ABI` as 100 * major +
  minor of the release your code was written for (301 or later, and no newer
  than the OpenImageIO you are compiling against). Your code should then keep
  compiling without changes as you upgrade to later 3.x releases. Newer or
  older versions of the classes are still available by naming them explicitly,
  such as `OIIO::v3_3::ImageInput`.

It is best to set it for your whole project, so that all source files agree.
For example, to lock to the 3.2 API using CMake:

```cmake
target_compile_definitions (myapp PRIVATE OIIO_DEFAULT_ABI=302)
```

or else define it before including any OpenImageIO header:

```cpp
#define OIIO_DEFAULT_ABI 302
#include <OpenImageIO/imageio.h>
```

This was added in OpenImageIO 3.3. Earlier releases ignore it.
