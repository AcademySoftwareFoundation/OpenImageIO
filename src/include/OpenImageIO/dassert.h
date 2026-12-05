// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO


#pragma once

//////////////////////////////////////////////////////////////////////////
//
// Assertion summary -- how to use
//
// Use assertions to enforce function contracts and other invariants.
// Assertions in code are used to verify correctness of *code*, never to
// validate input or runtime conditions. Failing a contract assertion will
// generally terminate the program.
//
// *Contract assertions*
//
// - OIIO_CONTRACT_ASSERT(cond) : unconditional check resulting in a call to
//   the contract violation handler and program termination if the condition
//   is false. This is modeled after the C++26 contract_assert statement.
//
// And three wrappers that signal the cost, which are selectively enabled
// at build time by the OIIO_HARDENING control:
//
// - OIIO_CONTRACT_ASSERT_FAST(cond) : "fast" checks that won't degrade
//   performance (default for Release builds).
// - OIIO_CONTRACT_ASSERT_EXTENSIVE(cond) : checks that could degrade
//   performance (for deployment in security-senstive environments).
// - OIIO_CONTRACT_ASSERT_DEBUG(cond) : arbitrarily expensive checks,
//   appropriate for DEBUG builds.
//
// Each of these has a "message" pair: OIIO_CONTRACT_ASSERT(cont,msg),
// OIIO_CONTRACT_ASSERT_FAST_MSG(cond,msg), etc., that allows a custom
// message.
//
// A build-time CMake variable, OIIO_HARDENING, determines which level is
// active. The default is 1 = FAST for Release builds. For Debug builds, the
// default is 3 = DEBUG (and may also be set this way for releases in more
// security-sensitive environments).
//
// *Usage hints*
//
// - Checks that are per-pixel on performance-sensitive code paths should
//   generally use EXTENSIVE -- even if cheap individually, they can add up if
//   done on every value of an image.
// - Most checks that are not performed per pixel in image-wide operations
//   likely can use FAST.
// - The most critical checks preventing memory access violations may use
//   OIIO_CONTRACT_ASSERT directly.
//
// *Obsolete assertion types*
//
// - OIIO_DASSERT (debug only) and OIIO_ASSERT (print and exit for Debug,
//   print only for Release) are considered obsolete. These are somewhat
//   analogous to the old C/C++ assert() call. They don't call the contract
//   violation handler, and don't have the "levels" that signal expense and
//   can be throttled by build-time choices. In general, don't use this; favor
//   the CONTRACT and HARDENING varieties.
// - assert() is the old C/C++ version. Similar to OIIO_DASSERT, but
//   a message formatting that can differ between platforms. Avoid.
//
// *What about static assertions?*
//
// YES, use C++ static_assert for compile-time checks. It's free (at runtime).
//
// Don't use the obsolete OIIO_STATIC_ASSERT, it's a pre-C++11 macro.
// Today, it is equivalent to static_assert, so just use that directly.
//
// General resources about security and hardening for C++:
//
// https://best.openssf.org/Compiler-Hardening-Guides/Compiler-Options-Hardening-Guide-for-C-and-C++.html
// https://www.gnu.org/software/libc/manual/html_node/Source-Fortification.html
// https://gcc.gnu.org/onlinedocs/libstdc++/manual/using_macros.html
// https://libcxx.llvm.org/Hardening.html
// https://cheatsheetseries.owasp.org/cheatsheets/C-Based_Toolchain_Hardening_Cheat_Sheet.html
// https://stackoverflow.com/questions/13544512/what-is-the-most-hardened-set-of-options-for-gcc-compiling-c-c
// https://medium.com/@simontoth/daily-bit-e-of-c-hardened-mode-of-standard-library-implementations-18be2422c372
// https://en.cppreference.com/w/cpp/contract
// https://en.cppreference.com/w/cpp/language/contracts


#include <cassert>
#include <cstdio>
#include <cstdlib>

#include <OpenImageIO/oiioversion.h>
#include <OpenImageIO/platform.h>


// Define hardening levels for OIIO: which checks should we do?
// NONE - YOLO mode, no extra checks (not recommended)
// FAST - Minimal checks that have low performance impact
// EXTENSIVE - More thorough checks, may impact performance
// DEBUG - Maximum checks, for debugging purposes
#define OIIO_HARDENING_NONE      0
#define OIIO_HARDENING_FAST      1
#define OIIO_HARDENING_EXTENSIVE 2
#define OIIO_HARDENING_DEBUG     3

// OIIO_HARDENING_DEFAULT defines the default hardening level we actually use.
// By default, we use FAST for release builds and DEBUG for debug builds. But
// it can be overridden:
// - For OIIO internals, at OIIO build time with the `OIIO_HARDENING` CMake
//   variable.
// - For other projects using OIIO's headers, any translation unit may
//   override this by defining OIIO_HARDENING_DEFAULT before including any
//   OIIO headers. But note that this only affects calls to inline functions
//   or templates defined in the headers. Non-inline functions compiled into
//   the OIIO library itself will have been compiled with whatever hardening
//   level was selected when the library was built.
#ifndef OIIO_HARDENING_DEFAULT
#    ifdef NDEBUG
#        define OIIO_HARDENING_DEFAULT OIIO_HARDENING_FAST
#    else
#        define OIIO_HARDENING_DEFAULT OIIO_HARDENING_DEBUG
#    endif
#endif


// Choices for what to do when a contract assertion fails.
// This mimics the C++26 standard's std::contract behavior.
#define OIIO_ASSERTION_RESPONSE_IGNORE        0
#define OIIO_ASSERTION_RESPONSE_OBSERVE       1
#define OIIO_ASSERTION_RESPONSE_ENFORCE       2
#define OIIO_ASSERTION_RESPONSE_QUICK_ENFORCE 3

// OIIO_ASSERTION_RESPONSE_DEFAULT defines the default response to failed
// contract assertions. By default, we enforce them, UNLESS we are a release
// mode build that has set the hardening mode to NONE.  But any translation
// unit (including clients of OIIO) may override this by defining
// OIIO_ASSERTION_RESPONSE_DEFAULT before including any OIIO headers. But note
// that this only affects calls to inline functions or templates defined in
// the headers. Non-inline functions compiled into the OIIO library itself
// will have been compiled with whatever response was selected when the
// library was built.
#ifndef OIIO_ASSERTION_RESPONSE_DEFAULT
#    if OIIO_HARDENING_DEFAULT == OIIO_HARDENING_NONE && defined(NDEBUG)
#        define OIIO_ASSERTION_RESPONSE_DEFAULT OIIO_ASSERTION_RESPONSE_IGNORE
#    else
#        define OIIO_ASSERTION_RESPONSE_DEFAULT OIIO_ASSERTION_RESPONSE_ENFORCE
#    endif
#endif



// `OIIO_CONTRACT_ASSERT(condition)` checks if the condition is met, and if
// not, calls the contract violation handler with the appropriate response.
// `OIIO_CONTRACT_ASSERT_MSG(condition, msg)` is the same, but allows a
// different message to be passed to the handler.
#if OIIO_ASSERTION_RESPONSE_DEFAULT == OIIO_ASSERTION_RESPONSE_IGNORE
#    define OIIO_CONTRACT_ASSERT_MSG(condition, message) (void)0
#elif OIIO_ASSERTION_RESPONSE_DEFAULT == OIIO_ASSERTION_RESPONSE_QUICK_ENFORCE
#    define OIIO_CONTRACT_ASSERT_MSG(condition, message) \
        (OIIO_LIKELY(condition) ? ((void)0) : (std::abort(), (void)0))
#elif OIIO_ASSERTION_RESPONSE_DEFAULT == OIIO_ASSERTION_RESPONSE_OBSERVE
#    define OIIO_CONTRACT_ASSERT_MSG(condition, message)                      \
        (OIIO_LIKELY(condition) ? ((void)0)                                   \
                                : (OIIO::contract_violation_handler(          \
                                       __FILE__ ":" OIIO_STRINGIZE(__LINE__), \
                                       OIIO_PRETTY_FUNCTION, message),        \
                                   (void)0))
#elif OIIO_ASSERTION_RESPONSE_DEFAULT == OIIO_ASSERTION_RESPONSE_ENFORCE
#    define OIIO_CONTRACT_ASSERT_MSG(condition, message)                      \
        (OIIO_LIKELY(condition) ? ((void)0)                                   \
                                : (OIIO::contract_violation_handler(          \
                                       __FILE__ ":" OIIO_STRINGIZE(__LINE__), \
                                       OIIO_PRETTY_FUNCTION, message),        \
                                   std::abort(), (void)0))
#else
#    error "Unknown OIIO_ASSERTION_RESPONSE_DEFAULT"
#endif

#define OIIO_CONTRACT_ASSERT(condition) \
    OIIO_CONTRACT_ASSERT_MSG(condition, #condition)

// Macros to use to select whether or not to do a contract check, based on the
// hardening level:
// - OIIO_CONTRACT_ASSERT_FAST : only checks contract for >= FAST hardening.
// - OIIO_CONTRACT_ASSERT_EXTENSIVE : only checks contract for >= EXTENSIVE.
// - OIIO_CONTRACT_ASSERT_DEBUG : only checks contract for DEBUG hardening.
#if OIIO_HARDENING_DEFAULT >= OIIO_HARDENING_FAST
#    define OIIO_CONTRACT_ASSERT_FAST_MSG(condition, message) \
        OIIO_CONTRACT_ASSERT_MSG(condition, message)
#else
#    define OIIO_CONTRACT_ASSERT_FAST_MSG(...) (void)0
#endif

#if OIIO_HARDENING_DEFAULT >= OIIO_HARDENING_EXTENSIVE
#    define OIIO_CONTRACT_ASSERT_EXTENSIVE_MSG(condition, message) \
        OIIO_CONTRACT_ASSERT_MSG(condition, message)
#else
#    define OIIO_CONTRACT_ASSERT_EXTENSIVE_MSG(...) (void)0
#endif

#if OIIO_HARDENING_DEFAULT >= OIIO_HARDENING_DEBUG
#    define OIIO_CONTRACT_ASSERT_DEBUG_MSG(condition, message) \
        OIIO_CONTRACT_ASSERT_MSG(condition, message)
#else
#    define OIIO_CONTRACT_ASSERT_DEBUG_MSG(...) (void)0
#endif

#define OIIO_CONTRACT_ASSERT_FAST(condition) \
    OIIO_CONTRACT_ASSERT_FAST_MSG(condition, #condition)
#define OIIO_CONTRACT_ASSERT_EXTENSIVE(condition) \
    OIIO_CONTRACT_ASSERT_EXTENSIVE_MSG(condition, #condition)
#define OIIO_CONTRACT_ASSERT_DEBUG(condition) \
    OIIO_CONTRACT_ASSERT_DEBUG_MSG(condition, #condition)


// OLD names -- for compatibility. For a while we used
// OIIO_HARDENING_ASSERT_*, but now we prefer OIIO_CONTRACT_ASSERT_*.
// These are all DEPRECATED(3.3).
#define OIIO_HARDENING_ASSERT_NONE(condition) (void)0
#define OIIO_HARDENING_ASSERT_FAST(condition) \
    OIIO_CONTRACT_ASSERT_FAST_MSG(condition, #condition)
#define OIIO_HARDENING_ASSERT_EXTENSIVE(condition) \
    OIIO_CONTRACT_ASSERT_EXTENSIVE_MSG(condition, #condition)
#define OIIO_HARDENING_ASSERT_DEBUG(condition) \
    OIIO_CONTRACT_ASSERT_DEBUG_MSG(condition, #condition)
#define OIIO_HARDENING_ASSERT_NONE_MSG(condition, message) (void)0
#define OIIO_HARDENING_ASSERT_FAST_MSG(condition, message) \
    OIIO_CONTRACT_ASSERT_FAST_MSG(condition, message)
#define OIIO_HARDENING_ASSERT_EXTENSIVE_MSG(condition, message) \
    OIIO_CONTRACT_ASSERT_EXTENSIVE_MSG(condition, message)
#define OIIO_HARDENING_ASSERT_DEBUG_MSG(condition, message) \
    OIIO_CONTRACT_ASSERT_DEBUG_MSG(condition, message)


OIIO_NAMESPACE_3_1_BEGIN
// Internal contract assertion handler
OIIO_UTIL_API void contract_violation_handler(const char* location,
                                              const char* function,
                                              const char* msg = "");
OIIO_NAMESPACE_3_1_END

OIIO_NAMESPACE_BEGIN
#ifndef OIIO_DOXYGEN
using v3_1::contract_violation_handler;
#endif
OIIO_NAMESPACE_END


/// OIIO_ABORT_IF_DEBUG is a call to abort() for debug builds, but does
/// nothing for release builds.
#ifndef NDEBUG
#    define OIIO_ABORT_IF_DEBUG abort()
#else
#    define OIIO_ABORT_IF_DEBUG (void)0
#endif


/// OIIO_ASSERT(condition) checks if the condition is met, and if not,
/// prints an error message indicating the module and line where the error
/// occurred, and additionally aborts if in debug mode. When in release
/// mode, it prints the error message if the condition fails, but does not
/// abort.
///
/// OIIO_ASSERT_MSG(condition,msg,...) lets you add formatted output (a la
/// printf) to the failure message.
#define OIIO_ASSERT(x)                                                  \
    (OIIO_LIKELY(x)                                                     \
         ? ((void)0)                                                    \
         : (std::fprintf(stderr, "%s:%u: %s: Assertion '%s' failed.\n", \
                         __FILE__, __LINE__, OIIO_PRETTY_FUNCTION, #x), \
            OIIO_ABORT_IF_DEBUG))
#define OIIO_ASSERT_MSG(x, msg, ...)                                            \
    (OIIO_LIKELY(x)                                                             \
         ? ((void)0)                                                            \
         : (std::fprintf(stderr, "%s:%u: %s: Assertion '%s' failed: " msg "\n", \
                         __FILE__, __LINE__, OIIO_PRETTY_FUNCTION, #x,          \
                         __VA_ARGS__),                                          \
            OIIO_ABORT_IF_DEBUG))


/// OIIO_DASSERT and OIIO_DASSERT_MSG are the same as OIIO_ASSERT for debug
/// builds (test, print error, abort), but do nothing at all in release
/// builds (not even perform the test). This is similar to C/C++ assert(),
/// but gives us flexibility in improving our error messages. It is also ok
/// to use regular assert() for this purpose if you need to eliminate the
/// dependency on this header from a particular place (and don't mind that
/// assert won't format identically on all platforms).
#ifndef NDEBUG
#    define OIIO_DASSERT     OIIO_ASSERT
#    define OIIO_DASSERT_MSG OIIO_ASSERT_MSG
#else
#    define OIIO_DASSERT(x)          ((void)sizeof(x)) /*NOLINT*/
#    define OIIO_DASSERT_MSG(x, ...) ((void)sizeof(x)) /*NOLINT*/
#endif


// OIIO_STATIC_ASSERT(cond) is a wrapper around static_assert(cond).
// DEPRECATED(3.3) -- just use static_assert
#define OIIO_STATIC_ASSERT(cond) static_assert(cond)

// Deprecated synonym:
// DEPRECATED(3.3) -- just use static_assert
#define OIIO_STATIC_ASSERT_MSG(cond, msg) static_assert(cond, msg)
