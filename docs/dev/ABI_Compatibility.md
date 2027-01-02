<!-- SPDX-License-Identifier: CC-BY-4.0 -->
<!-- Copyright Contributors to the OpenImageIO Project. -->

# Maintaining ABI compatibility across minor releases

This document explains how OpenImageIO stays source and link compatible from
one minor release to the next (for example, 3.2 to 3.3), and gives step by
step instructions for changing a public class in a way that breaks its ABI
without breaking the programs and plugins that already use it.

The running example is the change that added `v3_3::ImageInput` and
`v3_3::ImageOutput` next to the existing `v3_1` classes.

- [What we promise](#what-we-promise)
- [Staying with an older API](#staying-with-an-older-api)
- [Keeping source compatibility](#keeping-source-compatibility)
- [How it works](#how-it-works)
- [Do I need a new class?](#do-i-need-a-new-class)
- [Instructions: making a new-ABI class](#instructions-making-a-new-abi-class)
- [Testing](#testing)
- [Pitfalls](#pitfalls)
- [Retiring an old ABI](#retiring-an-old-abi)

## What we promise

Within one major version family, for any M > N:

- **Source (API)**, for a program or plugin written for release 3.N, when
  compiled against 3.M:
  - If it [asks for the 3.N API](#staying-with-an-older-api) by defining
    `OIIO_DEFAULT_ABI`, it compiles with no changes to its source code, and
    behaves the same, except for bug fixes.
  - If it doesn't, it "floats": plain `OIIO::` names mean the newest version of
    everything. On rare occasions it may need very minor source changes to
    move to a new minor release. We work to minimize these.
- **Programs, without recompiling (ABI)**: an application compiled against 3.N
  finds every public symbol it needs, with the same meaning, in the libraries
  of 3.M.
- **Plugins, without recompiling (ABI)**: a format reader or writer compiled
  against 3.N can be loaded by a 3.M library, for the plugin versions we
  choose to accept.

Both kinds of promise apply to every change, but they are kept in different
ways. Link compatibility comes from keeping the old symbols. Source
compatibility comes from the new declarations accepting everything that the
old ones did.

This covers only what the public headers expose. It does not cover anything in
`imageio_pvt.h` or another header that is not installed, nor `main` between
releases, where new things may change until they ship.

In particular, it does not cover OIIO's own command line tools and format
plugins, some of which use internals. They are distributed with the library,
and must be the same version. (Eventually, we want our own plugins to use only
the public API.)

The library's soname includes the minor version. So an existing binary does
not pick up a newer minor release by itself: somebody has to arrange for the
old name to resolve to the new library, for example with a symlink. We do not
install such symlinks. The ABI promise is what makes it safe to do.

## Staying with an older API

A downstream project can choose which release's API it gets by default. For
example, to be compiled as if for 3.2, define this before including any OIIO
header:

```cpp
#define OIIO_DEFAULT_ABI 302
```

It is better to define it for a whole project than in individual files, since
`OIIO::ImageInput` must mean the same thing on both sides of a call from one
file to another:

```cmake
target_compile_definitions (myapp PRIVATE OIIO_DEFAULT_ABI=302)
```

The value is 100 * major + minor, from 301 up to the version of the headers,
which is the default. Older releases that don't know about this symbol ignore
it. When it is less than 303:

- `OIIO::ImageInput`, `OIIO::ImageOutput`, and `OIIO::declare_imageio_format`
  are the `v3_1` versions, and `OIIO_PLUGIN_VERSION` is 27 to match.
- Nothing in namespace `v3_3` is visible without naming that namespace, as in
  `OIIO::v3_3::ImageInput`.
- `ImageBuf::write(ImageOutput*)` and `ImageCache::add_file()` have only the
  overload for the `v3_1` type. So no call to them can be ambiguous, but they
  can't be used with the `v3_3` types.

It does not hide additions that conflict with nothing older, such as a new
`ImageBufAlgo` function in namespace `v3_1`.

OIIO itself is always built with the default.

## Keeping source compatibility

Code that doesn't define `OIIO_DEFAULT_ABI` uses the newest version of
everything when recompiled, so the new version of a class or function should be
a drop-in replacement in source code. Its *ABI* is
free to differ, because the old symbols are still there for old binaries. For
example, the new version may:

- Be inline where the old one was compiled into the library, or vice versa.
- Have additional parameters, if they have default values.
- Add a new overload that takes a different type, beside the existing one.
- Have new methods, virtual methods (but not pure virtual ones, which would
  break existing subclasses), or data members.

It must not:

- Remove or rename anything public, or change what an existing call means.
  Deprecate it instead, and remove it at the next major release.
- Change the type of an existing parameter, or the return type, of a function.
  (A type like `OIIO::ImageInput` that has a new ABI version is still the same
  type as far as source code is concerned.)
- Make an existing call ambiguous. This is the usual danger of a new overload,
  including when a function has one for each ABI: an argument such as
  `nullptr`, `NULL`, or `0` matches all of them. See [step
  4](#4-find-everything-that-uses-the-type).
- Change a virtual method so that an existing subclass no longer overrides it.

The goal is that ordinary use is unaffected: a call such as `x = foo()` still
compiles, and still returns the same type. We accept breaking unusual code,
because it has the alternative of defining `OIIO_DEFAULT_ABI`. Known cases:

- Code that depends on the type of `&foo`, or on `foo` having only one
  overload. The type of the function may differ between `v3_1::foo` and
  `v3_3::foo`, for example because of an added parameter.
- Passing `{}` for a parameter that has an overload for each ABI, such as
  `imagecache->add_file(name, {})`, which is ambiguous. Use `nullptr`.

## How it works

### Versioned namespaces

Everything is in the outer namespace `OpenImageIO` (always aliased as `OIIO`),
and inside that, in an inner namespace named for a version:

| Namespace | Macros | Contents |
| --- | --- | --- |
| Current version | `OIIO_NAMESPACE_BEGIN` / `END` | Internals, and new things not yet assigned a permanent home |
| `v3_1` | `OIIO_NAMESPACE_3_1_BEGIN` / `END` | Things whose ABI dates from 3.1, and later additions related to them. This is most of the library. |
| `v3_3` | `OIIO_NAMESPACE_3_3_BEGIN` / `END` | Things that replace a `v3_1` item with an incompatible ABI |

The current namespace is `inline`, so its names are visible directly in
`OIIO::`. It is named `vMAJ_MIN_PATCH` during development in `main` (such as
`v3_3_0`), and `vMAJ_MIN` in a release (such as `v3_3`).

When a client sets `OIIO_DEFAULT_ABI` to less than 303, the inline namespace is
`v3_2` instead, because in a 3.3 release the current namespace is `v3_3`, which
must not be visible by default. This works because public headers declare
nothing in the current namespace that is exported from the library.

The inner namespace is part of every mangled symbol name. That is what allows
`v3_1::ImageInput` and `v3_3::ImageInput` to be unrelated classes that exist
in the same library.

A namespace says when an ABI was *introduced*, not which release it is for:

- An existing item stays in its namespace for as long as its ABI is unchanged.
- A new item usually joins the older namespace where related items already
  are. Adding to a namespace doesn't affect anything that is already there.
- An item goes in a newer namespace only when it would interfere with
  something in the older one, typically because it changes or replaces an item
  of the same name.

For example, a new `ImageBufAlgo` function that is added in 3.3 would go in
`v3_1`, with the rest of `ImageBufAlgo`. But if 3.3 needs to change an
`ImageBufAlgo` function that is already in `v3_1` in a way that breaks its
ABI, the new version of that function goes in `v3_3`, and the old one stays in
`v3_1`.

### Aliases choose the default

Client code says `OIIO::ImageInput`. A `using` declaration in the current
namespace, in `nsversions.h`, decides which class that is:

```cpp
OIIO_NAMESPACE_BEGIN
#if OIIO_DEFAULT_ABI >= 303
using v3_3::ImageInput;
#else
using v3_1::ImageInput;
#endif
using v3_1::ImageBuf;      // unchanged since 3.1
OIIO_NAMESPACE_END
```

Source code that is recompiled gets the new class. Binaries compiled earlier
contain references to `v3_1::ImageInput` symbols, which are still there. Code
that wants a particular ABI may name it explicitly.

The long comment in `nsversions.h` describes the categories of declarations
and where each belongs.

### Adapters connect the two

For most classes, having both versions is enough. `ImageInput` and
`ImageOutput` need more, because the two sides of the interface can be
compiled separately: an application using one ABI can be handed an object that
was made by a plugin using the other.

`ImageInput_abi_wrapper<Facade, Wrapped>` and
`ImageOutput_abi_wrapper<Facade, Wrapped>`, in `imageioplugin.cpp`, solve
this. Each derives from `Facade`, the class that the caller expects, owns a
`Wrapped`, and forwards every virtual method to it. They are templates, so the
same code adapts old to new and new to old.

|                            | Plugin uses v3_1 | Plugin uses v3_3 |
| -------------------------- | ---------------- | ---------------- |
| `v3_1::ImageInput::create` | direct           | wrapped          |
| `v3_3::ImageInput::create` | wrapped          | direct           |

An object is wrapped only when the ABIs differ, so code that is entirely up to
date pays nothing.

### Plugins declare their ABI

Plugin entry points are `extern "C"`, so their symbol names say nothing about
the ABI. The only evidence is the integer `<format>_imageio_version`:

| Value | Constant | Classes |
| --- | --- | --- |
| 27 | `OIIO_PLUGIN_VERSION_3_1` | `v3_1::ImageInput`, `v3_1::ImageOutput` |
| 303 | `OIIO_PLUGIN_VERSION_3_3` | `v3_3::ImageInput`, `v3_3::ImageOutput` |

Any other value is rejected. The loader casts the creation function to the
type that the version implies, and stores it in the format registry as an
`InputCreator` or `OutputCreator`, which can hold a function of any supported
ABI.

## Do I need a new class?

Avoid it if you can. A new ABI for a class costs a second set of symbols,
possibly adapters, and tests, until the next major release.

| Change to a public class | Breaks ABI? |
| --- | --- |
| Add a non-virtual method, static method, or overload | No |
| Add a constructor | No |
| Change the body of a function that is not inline | No |
| Change the contents of a private `Impl` that only the library sees | No (but see [Pitfalls](#pitfalls)) |
| Add, remove, or reorder virtual methods | **Yes** |
| Add, remove, reorder, or change the type of data members | **Yes** |
| Change the parameters or return type of an exported function | **Yes**, unless the old one is kept as well |
| Remove an exported function | **Yes** |
| Change the base classes | **Yes** |
| Change existing enum values that callers pass | **Yes** |

Alternatives to consider first:

- Add a non-virtual method, or a new overload beside the old one.
- Put new state in the `Impl`.
- Use a string-keyed mechanism that already exists, such as `supports()`,
  `attribute()`, or a hint in the open configuration `ImageSpec`.

If a new class is unavoidable, batch the work: look for other ABI-breaking
improvements wanted for that class, and make them in the same release. Once a
release ships with the class, its ABI is frozen too.

A new class still aims for [source compatibility](#keeping-source-compatibility).

## Instructions: making a new-ABI class

Suppose that class `Foo` is in `v3_1`, the next release is 3.4, and you need
to break its ABI. Substitute your own names and versions.

Keep the tree building at each step. Steps 1 to 4 add the new class while the
default is still the old one. Step 5 switches the default.

### 0. Save a baseline

Before changing anything, build, and save the list of exported symbols:

```bash
# Linux: use  nm -D --defined-only  on the .so files
nm -gU build/lib/libOpenImageIO.dylib | awk '{print $NF}' | sort > before.txt
```

### 1. Set up the version namespace

Skip this if the namespace for the release already exists.

- In `nsversions.h`, define `OIIO_NAMESPACE_3_4_BEGIN` and `END`, copying the
  3.3 ones.
- In `CMakeLists.txt` and `oiioversion.h.in`, define `OIIO_NS_3_4_INLINE`,
  copying `OIIO_NS_3_3_INLINE`. When the current namespace is named exactly
  `v3_4`, as in a release, C++ requires that every reopening of it also say
  `inline`.
- Also in `oiioversion.h.in`, add a case to the `#if OIIO_DEFAULT_ABI` that
  chooses the inline namespace: 304 or more gets the current one, and 303 gets
  `v3_3`. Declare nothing exported from the library in the current namespace
  in a public header, because its symbol would not match for clients that
  select an older ABI.

### 2. Declare the new class

In `nsversions.h`, forward declare `v3_4::Foo`. Leave the `using` alone.

**If the class is already split by ABI**, as `ImageInput` and `ImageOutput`
are, there is one definition, in `imageinput.h` or `imageoutput.h`.
`imageio.h` includes it once for each supported version, with
`OIIO_IMAGEIO_ABI` set to 301, 303, and so on. To add a version:

- In `imageio.h`, add another pass with `OIIO_IMAGEIO_ABI` set to 304.
- In the class header, add 304 to the choice of namespace.
- In `src/doc/Doxyfile`, set `OIIO_IMAGEIO_ABI` to 304, the version to
  document.
- Put only the differences in `#if` blocks:

  ```cpp
  #if OIIO_IMAGEIO_ABI >= 304
      virtual bool newmethod(int x);
  #endif
  ```

Look again at every existing `==` comparison, which may need to become a range.

**If this is the first new ABI for the class**, move its definition to a
header of its own, following that model. For a small class, it may be simpler
to copy it into an `OIIO_NAMESPACE_3_4_BEGIN` block.

Either way:

- What an older version sees must not change, including the order of virtual
  methods and data members.
- Get everything working with *identical* classes before you make the actual
  improvements. This separates mistakes in the mechanism from mistakes in the
  new design.
- Only the newest class should be visible to Doxygen.
- Repeat any related declarations that name the type, such as the
  specializations `pvt::heapsize<Foo>` and `pvt::footprint<Foo>`.

### 3. Implement both

The old class needs a complete implementation, not only forwarding, if anybody
can derive from it: a user's subclass calls the base class methods on itself.

- **If the implementations are mostly the same**, compile one source file once
  for each version, so that a bug fix applies to all of them. `imageinput.cpp`
  implements the newest version. `imageinput_v3_1.cpp` only sets
  `OIIO_BUILD_ABI` to 301 and includes `imageinput.cpp`. `imageio_abi.h` turns
  that symbol into namespace macros. For a new version:
  - Add it to `imageio_abi.h`, and make it the default.
  - Add a small file like `imageinput_v3_1.cpp` for the version that was the
    default until now, and list it in `CMakeLists.txt`.
  - Use `#if OIIO_BUILD_ABI >= 304` around what differs.
- **If the old class is small and nobody derives from it**, write the full
  implementation for the new class, and make the old one a thin layer over it.

### 4. Find everything that uses the type

Search for each public function that takes or returns `Foo`, a pointer or
reference to it, or a function pointer type that involves it. Each one has the
type in its mangled name, so each needs **both** versions:

```bash
grep -rnw Foo src/include
```

- Keep the old function, and add an overload for the new type. Examples:
  `ImageBuf::write`, `ImageCache::add_file`, `declare_imageio_format`.
- Public headers should use versioned names only for legacy ABIs, and hide
  those declarations from Doxygen.
- In the header, declare the newest overload with the unversioned name, such
  as `OIIO::Foo`, which is what users should see in the documentation. (Plain
  `Foo` is not enough inside `namespace v3_1`.) Use the versioned name for the
  older overloads, and for *all* the definitions in the .cpp file. Then, when
  the default changes, a definition that lacks a matching declaration is a
  compile error, rather than a symbol that silently disappears.
- In a header, choose what is visible with `#if OIIO_DEFAULT_ABI >= 304`. For an
  older default, only the older overload should exist, and it gets the default
  arguments, exactly as it was declared in that release.
- To share the implementation, use a private function template, as
  `ImageBuf::write` does.
- Every call that compiled before must still compile, and choose the newest
  version unless its arguments have an older type:
  - Give a default value for the versioned parameter to only the newest
    overload.
  - For a free function, declare the old one in its own namespace, with no
    `using` for it. Then `OIIO::` has only the newest, and code that wants the
    old one names it, as in `v3_1::declare_imageio_format`.
  - For a class method, the old overload has to be a member of the same class.
    Add a template that accepts a literal `nullptr`, `NULL`, or `0`, using
    `pvt::is_null_literal_v`, as `ImageCache::add_file` does.
  - Add such calls to `check_source_compatibility()` in
    `imageio_abi_test.cpp`.

Then look for code that is itself inside `namespace v3_1`, such as `ImageBuf`
and `ImageCache`. There, plain `Foo` always means `v3_1::Foo`, whatever the
default is. Name `v3_4::Foo` explicitly in the internals.

### 5. Switch the default

These changes must land together:

- In `nsversions.h`, change to `using v3_4::Foo` when `OIIO_DEFAULT_ABI >= 304`,
  leaving what older values get. Do likewise for functions, in the header that
  has the `using` for them.
- For `ImageInput` and `ImageOutput`, also do step 6, because our own plugins
  change ABI at the moment the alias changes. The version they report has to
  change with it.

Our own code that says plain `Foo` now uses the new class after recompiling,
with no edits.

### 6. For ImageInput and ImageOutput only

- In `oiioversion.h.in`:
  - Add `OIIO_PLUGIN_VERSION_3_4` (304), and make it the value of
    `OIIO_PLUGIN_VERSION` when `OIIO_DEFAULT_ABI >= 304`.
  - Extend the version history comment.
  - Never change the older constants.
- In `imageio_pvt.h`, add the new creator type to `AnyCreator`,
  `InputCreator`, and `OutputCreator`.
- In `imageioplugin.cpp`:
  - `catalog_plugin`: accept the new version, and map it to the new type.
  - `create_input` and `create_output`: handle the new creator type.
  - Add `create()` and `declare_imageio_format()` for the new namespace. They
    only call the shared implementations.
  - Add any new virtual methods to the adapters, as described below.
- With three ABIs, there are more pairs of `Facade` and `Wrapped`. Creation
  handles every pair with the same templates, but check the adapter's
  `copy_image`, which recognizes only an input with the same pair of types as
  itself. Others are still correct, but take the slower generic path.

#### Adding a virtual method to an adapter

Every virtual method of the class **must** be in the adapter. If one is
missing, it compiles without complaint, and calls run the base class default
on the adapter instead of reaching the real object.

For a method that exists in every ABI, forward it and mark it `override`:

```cpp
bool close() override
{
    auto r = synced()->close();
    propagate_errors();
    return r;
}
```

For a method that only some ABIs have, use neither `virtual` nor `override`.
It overrides if `Facade` has the method. If not, nothing calls it, and since
this is a template, it is never instantiated. The body has to handle a
`Wrapped` that lacks the method, normally by using the base class behavior:

```cpp
// Detect whether T has newmethod(int)
template<class T, class = void> struct has_newmethod : std::false_type {};
template<class T>
struct has_newmethod<T, std::void_t<decltype(std::declval<T&>().newmethod(0))>>
    : std::true_type {};

// In the adapter:
bool newmethod(int x)
{
    if constexpr (has_newmethod<Wrapped>::value) {
        auto r = synced()->newmethod(x);
        propagate_errors();
        return r;
    } else {
        return Facade::newmethod(x);
    }
}
```

Non-virtual methods can't be forwarded, because the call never reaches the
adapter. Any state they touch has to be synchronized instead:

- **Errors**: `propagate_errors()` moves them from the wrapped object to the
  adapter. Call it after anything that might set an error.
- **`threads()`**: `synced()` passes the setting on before each call.
- **`lock()`** of an input: the adapter's constructor makes its own `lock()`,
  `unlock()`, and `try_lock()` use the wrapped object's mutex, so a caller that
  holds the lock excludes the methods of the real reader. The forwarding
  methods should not lock anything themselves, because that would serialize
  reads that the plugin is able to do concurrently.
- **`spec()`** of an output: the adapter copies the wrapped object's spec
  after `open()`.

If the new class has a new non-virtual method with state, decide how the
adapter keeps it synchronized.

### 7. Documentation

- Update the public documentation of the class.
- For plugins, update the version table in `src/doc/writingplugins.md`.
- Update the tables in this file.

## Testing

### Tests in the testsuite

| Test | What it covers |
| --- | --- |
| `unit_imageio_abi` | Every combination of API and format ABI, in one process, and source compatibility of calls that have an overload for each ABI. Runs in every build. |
| `abi-plugins` | The same checks, with real plugins built as each version, plus one with an unsupported version. |
| `abi-v3_1` | A program that explicitly uses the v3_1 API, and must keep working. Also a program that gets the API of 3.1 and of 3.2 by defining `OIIO_DEFAULT_ABI`. |

The first two share `testsuite/abi-plugins/src/abitest.h`. For a new ABI, add
a struct like `Old` and `New` there, then add the new combinations to
`imageio_abi_test.cpp` and to the plugins project. `abi-plugins` and
`abi-v3_1` build against an *installed* OIIO, so install before running them.

Add an `abi-v3_3` test when `v3_3` stops being the default, modeled on
`abi-v3_1`. Such a test names its ABI explicitly, and has a `static_assert`
that it isn't the default, so that it can't quietly start testing something
else.

### Checks to do by hand

1. **No symbol was lost.** Repeat the `nm` command from step 0 and compare.
   Any lost symbol must be one that no public header exposes.

   ```bash
   comm -23 before.txt after.txt | c++filt
   ```

2. **Add a trial virtual method** to the new class, temporarily. The old class
   and the adapters should compile unchanged. Then add it to the adapter and
   verify that it forwards in the direction where both have it, and falls back
   where one doesn't.
3. **Build with `-DEMBEDPLUGINS=0`** and run the full testsuite.
4. **Build with the release style namespace**,
   `-DOIIO_INNER_NAMESPACE_INCLUDE_PATCH=OFF`. This catches missing `inline`
   and conflicting aliases that a development build hides.
5. **Run old binaries with the new library.** Build the previous version
   separately, then run programs that use only its public API, such as
   `iconvert`, `idiff`, `igrep`, `maketx`, and `testtex` (but not `oiiotool` or
   `iinfo`), with `LD_LIBRARY_PATH` (`DYLD_LIBRARY_PATH` on macOS) set to the new
   library. Also load plugins from the new tools, by setting
   `OPENIMAGEIO_PLUGIN_PATH`. Our own plugins from the old version are useful for
   this if they use nothing in `pvt`, such as bmp, jpeg, and pnm. Confirm that
   the library you intended is the one that was loaded (`LD_DEBUG=libs` or `DYLD_PRINT_LIBRARIES=1`).
6. **Compile old source code with the new headers.** Take programs and plugins
   from the previous release, such as `src/iconvert` and the examples and
   custom plugins in `testsuite`, and build them unmodified against the new
   version, both with and without `OIIO_DEFAULT_ABI` set to the old version.
7. **Check for needless wrapping.** Object files for internals such as
   `imagebuf.cpp` should have no undefined reference to the old class's
   `create` or `open`.

### CI

The "ABI check" jobs in `.github/workflows/ci.yml` build an older release and
compare it with the current code, using `src/build-scripts/ci-abicheck.bash`.
They must report 100% compatibility. `ABI_SKIP_SYMBOLS_RE` and
`ABI_SKIP_TYPES_RE` can exclude things, but use them only for what is truly
private, and explain why in a comment. When a new minor release ships, add a
job that compares against it.

## Pitfalls

- **The alias has no effect inside an older namespace.** Code within
  `namespace v3_1` finds `v3_1::Foo` first. It compiles and works, but through
  needless adapters.
- **Two versions of a source file can't share a translation unit.** Their
  static helper functions would conflict, or be ambiguous because of
  argument-dependent lookup. Exclude such files from unity builds.
- **The class headers have no include guard**, on purpose. Including one
  directly is the same as including `imageio.h`.
- **`dynamic_cast` fails on an adapter.** Code that casts an `ImageInput*` to
  a specific reader, usually in `copy_image`, must check the result and have a
  fallback. A matching `format_name()` is not proof of the type.
- **The old `Impl` is not entirely private.** If a plugin brings along its own
  older OIIO library, that library may allocate an `Impl` that ours then uses.
  Treat the layout of `v3_1::ImageInput::Impl` and `v3_1::ImageOutput::Impl`
  as frozen. A new field may be added only at the end, and must never be used
  for an object that came from a plugin.
- **Two OIIO libraries in one process** do not share error messages or global
  state. An old plugin works fully only if its OIIO dependency resolves to the
  same library that the application uses.
- **A wrong plugin version is undefined behavior.** The loader can't verify
  it. Use `OIIO_PLUGIN_VERSION`, which always matches plain `OIIO::ImageInput`.
  A plugin that declares 27 but derives from `v3_3::ImageInput` will crash.
- **Plugins must use only the public API.** With `EMBEDPLUGINS=0`, internal
  symbols may not be exported, and any that are would become part of the ABI.
- **Moving a class between namespaces is an ABI break**, even if nothing else
  about it changes, because the symbol names change.

## Retiring an old ABI

Old ABIs are removed only at a major release. At that time:

- Delete the old class, its implementation, and the overloads that exist only
  for it.
- Remove its plugin version from `catalog_plugin`, and its member from
  `AnyCreator`.
- Remove the pass for it in `imageio.h`, its `_v3_1.cpp` source files, and the
  `#if` blocks that mention it.
- Remove the tests that name the old ABI.
- Keep the adapters if there is still more than one ABI to support.
