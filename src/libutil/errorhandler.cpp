// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>

#include <OpenImageIO/errorhandler.h>
#include <OpenImageIO/strutil.h>
#include <OpenImageIO/thread.h>



OIIO_NAMESPACE_3_1_BEGIN



namespace {
static ErrorHandler default_handler_instance;
static mutex err_mutex;
}  // namespace


ErrorHandler&
ErrorHandler::default_handler()
{
    return default_handler_instance;
}



void
ErrorHandler::operator()(int errcode, const std::string& msg)
{
    lock_guard guard(err_mutex);
    switch (errcode & 0xffff0000) {
    case EH_INFO:
        if (verbosity() >= VERBOSE)
            print("INFO: {}\n", msg);
        break;
    case EH_WARNING:
        if (verbosity() >= NORMAL)
            print(stderr, "WARNING: {}\n", msg);
        break;
    case EH_ERROR: print(stderr, "ERROR: {}\n", msg); break;
    case EH_SEVERE: print(stderr, "SEVERE ERROR: {}\n", msg); break;
    case EH_DEBUG:
#ifdef NDEBUG
        break;
#endif
    default:
        if (verbosity() > QUIET)
            print("{}", msg);
        break;
    }
    fflush(stdout);
    fflush(stderr);
}



static bool violation_throws = false;



// Declared in unittest.h
OIIO_UTIL_API bool
contract_violation_throws(bool enable)
{
    bool previous    = violation_throws;
    violation_throws = enable;
    return previous;
}



void
contract_violation_handler(const char* location, const char* function,
                           const char* msg)
{
    Strutil::print(stderr, "{} ({}): Contract assertion failed: {}\n", location,
                   function, msg ? msg : "");
    fflush(stderr);
    // The unit test sees the cleared flag as proof that we got here
    if (contract_violation_throws(false))
        throw std::runtime_error("Contract assertion failed");
}

OIIO_NAMESPACE_3_1_END
