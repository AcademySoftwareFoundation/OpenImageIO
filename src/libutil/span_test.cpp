// Copyright Contributors to the OpenImageIO project.
// SPDX-License-Identifier: Apache-2.0
// https://github.com/AcademySoftwareFoundation/OpenImageIO

#include <array>
#include <iostream>
#include <vector>

#include <OpenImageIO/argparse.h>
#include <OpenImageIO/benchmark.h>
#include <OpenImageIO/image_span.h>
#include <OpenImageIO/span.h>
#include <OpenImageIO/strided_ptr.h>
#include <OpenImageIO/unittest.h>

using namespace OIIO;


static int iterations = 100000;
static int ntrials    = 5;

// Intentionally not static so the compiler can't optimize away its value
int Nlen_unknown = 0;



static void
getargs(int argc, char* argv[])
{
    ArgParse ap;
    ap.intro(
          "span_test -- unit test and spans for OpenImageIO/span.h\n" OIIO_INTRO_STRING)
        .usage("span_test [options]");

    ap.arg("--iters %d", &iterations)
        .help(Strutil::fmt::format("Number of iterations (default: {})",
                                   iterations));
    ap.arg("--trials %d", &ntrials).help("Number of trials");

    // Fake option to hide from compiler how big it will be
    ap.arg("--unknown %d", &Nlen_unknown).hidden();

    ap.parse_args(argc, (const char**)argv);
}



void
test_span()
{
    static float A[] = { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 0 };
    cspan<float> a(A);
    OIIO_CHECK_EQUAL(a.size(), 12);
    OIIO_CHECK_EQUAL(std::size(a), size_t(12));
    OIIO_CHECK_EQUAL(std::ssize(a), int(12));
    OIIO_CHECK_EQUAL(a[0], 0.0f);
    OIIO_CHECK_EQUAL(a[1], 1.0f);
    OIIO_CHECK_EQUAL(a[2], 0.0f);
    OIIO_CHECK_EQUAL(a[3], 2.0f);

    OIIO_CHECK_EQUAL(&a.front(), &a[0]);
    OIIO_CHECK_EQUAL(&a.back(), &a[a.size() - 1]);

    OIIO_CHECK_EQUAL(a.begin(), &a[0]);
    OIIO_CHECK_EQUAL(a.begin(), a.data());
    OIIO_CHECK_EQUAL(a.end(), a.data() + a.size());
    OIIO_CHECK_EQUAL(a.end(), &a[a.size() - 1] + 1);
    OIIO_CHECK_EQUAL(a.cbegin(), &a[0]);
    OIIO_CHECK_EQUAL(a.end(), a.data() + a.size());
    OIIO_CHECK_EQUAL(a.cend(), &a[a.size() - 1] + 1);

    span<float>::const_iterator i = a.begin();
    OIIO_CHECK_EQUAL(*i, 0.0f);
    ++i;
    OIIO_CHECK_EQUAL(*i, 1.0f);

    // Test == and !=
    float v12[]  = { 1, 2 };
    float v123[] = { 1, 2, 3 };
    float v124[] = { 1, 2, 4 };
    OIIO_CHECK_ASSERT(cspan<float>(v123) == cspan<float>(v123));
    OIIO_CHECK_ASSERT(false == (cspan<float>(v123) != cspan<float>(v123)));
    OIIO_CHECK_ASSERT(cspan<float>(v123) != cspan<float>(v12));
    OIIO_CHECK_ASSERT(false == (cspan<float>(v123) == cspan<float>(v12)));
    OIIO_CHECK_ASSERT(cspan<float>(v123) != cspan<float>(v124));
}



void
test_span_mutable()
{
    float A[] = { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 0 };
    span<float> a(A);
    OIIO_CHECK_EQUAL(a.size(), 12);
    OIIO_CHECK_EQUAL(std::size(a), size_t(12));
    OIIO_CHECK_EQUAL(std::ssize(a), int(12));
    OIIO_CHECK_EQUAL(a[0], 0.0f);
    OIIO_CHECK_EQUAL(a[1], 1.0f);
    OIIO_CHECK_EQUAL(a[2], 0.0f);
    OIIO_CHECK_EQUAL(a[3], 2.0f);

    OIIO_CHECK_EQUAL(&a.front(), &a[0]);
    OIIO_CHECK_EQUAL(&a.back(), &a[a.size() - 1]);

    a[2] = 42.0f;
    OIIO_CHECK_EQUAL(a[2], 42.0f);
    // span<float>::const_iterator i = a.begin();
    // OIIO_CHECK_EQUAL (*i, 0.0f);
    // ++i;  OIIO_CHECK_EQUAL (*i, 1.0f);
}



void
test_span_initlist_called(cspan<float> a)
{
    OIIO_CHECK_EQUAL(a.size(), 12);
    OIIO_CHECK_EQUAL(a[0], 0.0f);
    OIIO_CHECK_EQUAL(a[1], 1.0f);
    OIIO_CHECK_EQUAL(a[2], 0.0f);
    OIIO_CHECK_EQUAL(a[3], 2.0f);
}



void
test_span_initlist()
{
    // Exercise the span syntax with initializer_list.
    test_span_initlist_called({ 0.0f, 1.0f, 0.0f, 2.0f, 0.0f, 3.0f, 0.0f, 4.0f,
                                0.0f, 5.0f, 0.0f, 0.0f });
}



void
test_span_vector()
{
    // Try the span syntax with a view of a std::vector
    std::vector<float> arr { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 0 };

    span<float> a(arr);
    OIIO_CHECK_EQUAL(a.size(), 12);
    OIIO_CHECK_EQUAL(a[0], 0.0f);
    OIIO_CHECK_EQUAL(a[1], 1.0f);
    OIIO_CHECK_EQUAL(a[2], 0.0f);
    OIIO_CHECK_EQUAL(a[3], 2.0f);
}



void
test_span_stdarray()
{
    // Try the span syntax with a view of a std::vector
    std::array<float, 12> arr { { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5, 0, 0 } };

    span<float> a(arr);
    OIIO_CHECK_EQUAL(a.size(), 12);
    OIIO_CHECK_EQUAL(a[0], 0.0f);
    OIIO_CHECK_EQUAL(a[1], 1.0f);
    OIIO_CHECK_EQUAL(a[2], 0.0f);
    OIIO_CHECK_EQUAL(a[3], 2.0f);
}



void
test_const_strided_ptr()
{
    static const float A[] = { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5 };

    // Make sure it works with unit stride
    strided_ptr<const float> a(A);
    OIIO_CHECK_EQUAL(*a, 0.0f);
    OIIO_CHECK_EQUAL(a[0], 0.0f);
    OIIO_CHECK_EQUAL(a[1], 1.0f);
    OIIO_CHECK_EQUAL(a[2], 0.0f);
    OIIO_CHECK_EQUAL(a[3], 2.0f);

    // All the other tests are with stride of 2 elements
    a = strided_ptr<const float>(&A[1], 2);
    OIIO_CHECK_EQUAL(*a, 1.0f);
    OIIO_CHECK_EQUAL(a[0], 1.0f);
    OIIO_CHECK_EQUAL(a[1], 2.0f);
    OIIO_CHECK_EQUAL(a[2], 3.0f);
    OIIO_CHECK_EQUAL(a[3], 4.0f);

    ++a;
    OIIO_CHECK_EQUAL(*a, 2.0f);
    a++;
    OIIO_CHECK_EQUAL(*a, 3.0f);
    ++a;
    OIIO_CHECK_EQUAL(*a, 4.0f);
    --a;
    OIIO_CHECK_EQUAL(*a, 3.0f);
    a--;
    OIIO_CHECK_EQUAL(*a, 2.0f);
    a += 2;
    OIIO_CHECK_EQUAL(*a, 4.0f);
    a -= 2;
    OIIO_CHECK_EQUAL(*a, 2.0f);
    a = a + 2;
    OIIO_CHECK_EQUAL(*a, 4.0f);
    a = a - 2;
    OIIO_CHECK_EQUAL(*a, 2.0f);
}



void
test_strided_ptr()
{
    static float A[] = { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5 };

    // Make sure it works with unit stride
    strided_ptr<float> a(A);
    OIIO_CHECK_EQUAL(*a, 0.0f);
    OIIO_CHECK_EQUAL(a[0], 0.0f);
    OIIO_CHECK_EQUAL(a[1], 1.0f);
    OIIO_CHECK_EQUAL(a[2], 0.0f);
    OIIO_CHECK_EQUAL(a[3], 2.0f);

    // All the other tests are with stride of 2 elements
    a = strided_ptr<float>(&A[1], 2);
    OIIO_CHECK_EQUAL(*a, 1.0f);
    OIIO_CHECK_EQUAL(a[0], 1.0f);
    OIIO_CHECK_EQUAL(a[1], 2.0f);
    OIIO_CHECK_EQUAL(a[2], 3.0f);
    OIIO_CHECK_EQUAL(a[3], 4.0f);

    ++a;
    OIIO_CHECK_EQUAL(*a, 2.0f);
    a++;
    OIIO_CHECK_EQUAL(*a, 3.0f);
    ++a;
    OIIO_CHECK_EQUAL(*a, 4.0f);
    --a;
    OIIO_CHECK_EQUAL(*a, 3.0f);
    a--;
    OIIO_CHECK_EQUAL(*a, 2.0f);
    a += 2;
    OIIO_CHECK_EQUAL(*a, 4.0f);
    a -= 2;
    OIIO_CHECK_EQUAL(*a, 2.0f);
    a = a + 2;
    OIIO_CHECK_EQUAL(*a, 4.0f);
    a = a - 2;
    OIIO_CHECK_EQUAL(*a, 2.0f);

    *a = 14.0;
    OIIO_CHECK_EQUAL(*a, 14.0f);
}



void
test_span_strided()
{
    static const float A[] = { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5 };
    span_strided<const float> a(&A[1], 5, 2);
    OIIO_CHECK_EQUAL(a.size(), 5);
    OIIO_CHECK_EQUAL(a[0], 1.0f);
    OIIO_CHECK_EQUAL(a[1], 2.0f);
    OIIO_CHECK_EQUAL(a[2], 3.0f);
    OIIO_CHECK_EQUAL(a[3], 4.0f);
    // span_strided<const float>::const_iterator i = a.begin();
    // OIIO_CHECK_EQUAL (*i, 1.0f);
    // ++i;  OIIO_CHECK_EQUAL (*i, 2.0f);
}



void
test_span_strided_mutable()
{
    static float A[] = { 0, 1, 0, 2, 0, 3, 0, 4, 0, 5 };
    span_strided<float> a(&A[1], 5, 2);
    OIIO_CHECK_EQUAL(a.size(), 5);
    OIIO_CHECK_EQUAL(a[0], 1.0f);
    OIIO_CHECK_EQUAL(a[1], 2.0f);
    OIIO_CHECK_EQUAL(a[2], 3.0f);
    OIIO_CHECK_EQUAL(a[3], 4.0f);
    // span_strided<float>::iterator i = a.begin();
    // OIIO_CHECK_EQUAL (*i, 1.0f);
    // ++i;  OIIO_CHECK_EQUAL (*i, 2.0f);
}



void
test_make_span()
{
    print("testing make_span\n");
    std::vector<float> vec { 1, 2, 3, 4 };
    float c_arr[] = { 1, 2, 3, 4 };
    {
        auto s1 = make_span(vec);
        auto s2 = make_span(c_arr);
        OIIO_CHECK_EQUAL(s1.size(), 4);
        OIIO_CHECK_EQUAL(s1.data(), vec.data());
        OIIO_CHECK_EQUAL(s2.size(), 4);
        OIIO_CHECK_EQUAL(s2.data(), c_arr);
    }
    {
        auto s1 = make_cspan(vec);
        auto s2 = make_cspan(c_arr);
        OIIO_CHECK_EQUAL(s1.size(), 4);
        OIIO_CHECK_EQUAL(s1.data(), vec.data());
        OIIO_CHECK_EQUAL(s2.size(), 4);
        OIIO_CHECK_EQUAL(s2.data(), c_arr);
    }
    {
        auto s1 = make_cspan(vec[1]);
        OIIO_CHECK_EQUAL(s1.size(), 1);
        OIIO_CHECK_EQUAL(s1.data(), vec.data() + 1);
        OIIO_CHECK_EQUAL(s1[0], vec[1]);
    }
}



void
test_as_bytes()
{
    print("testing as_bytes, as_writable_bytes\n");

    float c_arr[] = { 1, 2.5, 3, 4 };
    span<float> aspan(c_arr);
    OIIO_CHECK_ASSERT(aspan.size() == 4 && aspan[1] == 2.5f);

    auto ab  = as_bytes(aspan);
    auto awb = as_writable_bytes(aspan);
    OIIO_CHECK_EQUAL(ab.size(), aspan.size() * sizeof(float));
    OIIO_CHECK_EQUAL(ab.size_bytes(), aspan.size_bytes());
    OIIO_CHECK_EQUAL(ab.data(), reinterpret_cast<std::byte*>(aspan.data()));
    OIIO_CHECK_EQUAL(awb.size(), aspan.size() * sizeof(float));
    OIIO_CHECK_EQUAL(awb.size_bytes(), aspan.size_bytes());
    OIIO_CHECK_EQUAL(awb.data(), reinterpret_cast<std::byte*>(aspan.data()));
}



void
test_span_cast()
{
    print("testing span_cast\n");

    float c_arr[] = { 1, 2.5, 3, 4 };
    span<float> aspan(c_arr);
    OIIO_CHECK_ASSERT(aspan.size() == 4 && aspan[1] == 2.5f);

    auto cast = span_cast<uint16_t>(aspan);
    OIIO_CHECK_EQUAL(cast.size_bytes(), aspan.size_bytes());
    OIIO_CHECK_EQUAL(cast.size(), 8);
    OIIO_CHECK_EQUAL(cast.data(), reinterpret_cast<uint16_t*>(aspan.data()));
}



void
test_spancpy()
{
    print("testing spancpy\n");
    std::vector<float> vec { 1, 2, 3, 4 };
    float c_arr[] = { 1, 2, 3, 4 };

    {  // copy an array into an array
        float dst[5] = { 0, 0, 0, 0, 0 };
        auto r       = spancpy(make_span(dst), 1, make_cspan(c_arr), 2, 2);
        OIIO_CHECK_EQUAL(dst[0], 0);
        OIIO_CHECK_EQUAL(dst[1], 3);
        OIIO_CHECK_EQUAL(dst[2], 4);
        OIIO_CHECK_EQUAL(dst[3], 0);
        OIIO_CHECK_EQUAL(dst[4], 0);
        OIIO_CHECK_EQUAL(r, 2);
    }
    {  // try to copy too many items from the input into an array
        float dst[5] = { 0, 0, 0, 0, 0 };
        auto r       = spancpy(make_span(dst), 0, make_cspan(c_arr), 2,
                               5);  // too big!
        OIIO_CHECK_EQUAL(dst[0], 3);
        OIIO_CHECK_EQUAL(dst[1], 4);
        OIIO_CHECK_EQUAL(dst[2], 0);
        OIIO_CHECK_EQUAL(dst[3], 0);
        OIIO_CHECK_EQUAL(dst[4], 0);
        OIIO_CHECK_EQUAL(r, 2);
    }
    {  // copy a vector into a vector
        std::vector<float> dst { 0, 0, 0, 0, 0 };
        auto r = spancpy(make_span(dst), 1, make_cspan(vec), 2, 2);
        OIIO_CHECK_EQUAL(dst[0], 0);
        OIIO_CHECK_EQUAL(dst[1], 3);
        OIIO_CHECK_EQUAL(dst[2], 4);
        OIIO_CHECK_EQUAL(dst[3], 0);
        OIIO_CHECK_EQUAL(dst[4], 0);
        OIIO_CHECK_EQUAL(r, 2);
    }
    {  // try to copy too many items from the input into a vector
        std::vector<float> dst { 0, 0, 0, 0, 0 };
        auto r = spancpy(make_span(dst), 0, make_cspan(vec), 2, 5);  // too big!
        OIIO_CHECK_EQUAL(dst[0], 3);
        OIIO_CHECK_EQUAL(dst[1], 4);
        OIIO_CHECK_EQUAL(dst[2], 0);
        OIIO_CHECK_EQUAL(dst[3], 0);
        OIIO_CHECK_EQUAL(dst[4], 0);
        OIIO_CHECK_EQUAL(r, 2);
    }
#ifdef NDEBUG
    // Offset past the end must copy nothing, not wrap size()-offset. Only
    // exercised when asserts are compiled out; otherwise OIIO_DASSERT
    // (intentionally) aborts on this caller error.
    {
        float dst[5] = { 0, 0, 0, 0, 0 };
        auto r       = spancpy(make_span(dst), 99, make_cspan(c_arr), 0, 2);
        OIIO_CHECK_EQUAL(r, 0);
        OIIO_CHECK_EQUAL(dst[0], 0);
        r = spancpy(make_span(dst), 0, make_cspan(c_arr), 99, 2);
        OIIO_CHECK_EQUAL(r, 0);
        OIIO_CHECK_EQUAL(dst[0], 0);
    }
#endif
}



void
test_spanset()
{
    print("testing spanset\n");
    {  // write into a vector
        std::vector<float> vec { 1, 2, 3, 4, 5 };
        auto r = spanset(make_span(vec), 2, 42.0f, 2);
        OIIO_CHECK_EQUAL(vec[0], 1);
        OIIO_CHECK_EQUAL(vec[1], 2);
        OIIO_CHECK_EQUAL(vec[2], 42);
        OIIO_CHECK_EQUAL(vec[3], 42);
        OIIO_CHECK_EQUAL(vec[4], 5);
        OIIO_CHECK_EQUAL(r, 2);
    }
    {  // write into an array
        float vec[] = { 1, 2, 3, 4, 5 };
        auto r      = spanset(make_span(vec), 2, 42.0f, 2);
        OIIO_CHECK_EQUAL(vec[0], 1);
        OIIO_CHECK_EQUAL(vec[1], 2);
        OIIO_CHECK_EQUAL(vec[2], 42);
        OIIO_CHECK_EQUAL(vec[3], 42);
        OIIO_CHECK_EQUAL(vec[4], 5);
        OIIO_CHECK_EQUAL(r, 2);
    }
    {  // write too many items into a vector
        std::vector<float> vec { 1, 2, 3, 4, 5 };
        auto r = spanset(make_span(vec), 2, 42.0f, 10);
        OIIO_CHECK_EQUAL(vec[0], 1);
        OIIO_CHECK_EQUAL(vec[1], 2);
        OIIO_CHECK_EQUAL(vec[2], 42);
        OIIO_CHECK_EQUAL(vec[3], 42);
        OIIO_CHECK_EQUAL(vec[4], 42);
        OIIO_CHECK_EQUAL(r, 3);
    }
#ifdef NDEBUG
    {  // offset past the end must write nothing, not wrap size()-offset
        std::vector<float> vec { 1, 2, 3, 4, 5 };
        auto r = spanset(make_span(vec), 99, 42.0f, 2);
        OIIO_CHECK_EQUAL(r, 0);
        OIIO_CHECK_EQUAL(vec[0], 1);
    }
#endif
}



void
test_spanzero()
{
    print("testing spanzero\n");
    {  // write into a vector
        std::vector<float> vec { 1, 2, 3, 4, 5 };
        auto r = spanzero(make_span(vec), 2, 2);
        OIIO_CHECK_EQUAL(vec[0], 1);
        OIIO_CHECK_EQUAL(vec[1], 2);
        OIIO_CHECK_EQUAL(vec[2], 0);
        OIIO_CHECK_EQUAL(vec[3], 0);
        OIIO_CHECK_EQUAL(vec[4], 5);
        OIIO_CHECK_EQUAL(r, 2);
    }
    {  // write into an array
        float vec[] = { 1, 2, 3, 4, 5 };
        auto r      = spanzero(make_span(vec), 2, 2);
        OIIO_CHECK_EQUAL(vec[0], 1);
        OIIO_CHECK_EQUAL(vec[1], 2);
        OIIO_CHECK_EQUAL(vec[2], 0);
        OIIO_CHECK_EQUAL(vec[3], 0);
        OIIO_CHECK_EQUAL(vec[4], 5);
        OIIO_CHECK_EQUAL(r, 2);
    }
    {  // write too many items into a vector
        std::vector<float> vec { 1, 2, 3, 4, 5 };
        auto r = spanzero(make_span(vec), 2, 10);
        OIIO_CHECK_EQUAL(vec[0], 1);
        OIIO_CHECK_EQUAL(vec[1], 2);
        OIIO_CHECK_EQUAL(vec[2], 0);
        OIIO_CHECK_EQUAL(vec[3], 0);
        OIIO_CHECK_EQUAL(vec[4], 0);
        OIIO_CHECK_EQUAL(r, 3);
    }
#ifdef NDEBUG
    {  // offset past the end must write nothing, not wrap size()-offset
        std::vector<float> vec { 1, 2, 3, 4, 5 };
        auto r = spanzero(make_span(vec), 99, 2);
        OIIO_CHECK_EQUAL(r, 0);
        OIIO_CHECK_EQUAL(vec[0], 1);
    }
#endif
}



void
benchmark_span()
{
    Benchmarker bench;
    bench.iterations(iterations).trials(ntrials);
    const size_t N = 1000;
    // bench.work(N);
    std::array<float, N> fstdarr;
    std::fill(fstdarr.begin(), fstdarr.end(), 1.0f);
    size_t Nlen = Nlen_unknown ? size_t(Nlen_unknown) : N;
    bench("pointer operator[]", [&]() {
        float* fptr(fstdarr.data());
        float t = 0.0f;
        for (size_t i = 0; i < Nlen; ++i)
            DoNotOptimize(t += fptr[i]);
    });
    bench("std::array operator[]", [&]() {
        float t = 0.0f;
        for (size_t i = 0; i < Nlen; ++i)
            DoNotOptimize(t += fstdarr[i]);
    });
    bench("span operator[]", [&]() {
        span<float> fspan(fstdarr);
        float t = 0.0f;
        for (size_t i = 0; i < Nlen; ++i)
            DoNotOptimize(t += fspan[i]);
    });
    bench("span unsafe indexing", [&]() {
        span<float> fspan(fstdarr);
        float t = 0.0f;
        for (size_t i = 0; i < Nlen; ++i)
            DoNotOptimize(t += fspan.data()[i]);
    });
    bench("span range", [&]() {
        span<float> fspan(fstdarr);
        float t = 0.0f;
        for (auto x : fspan)
            DoNotOptimize(t += x);
    });
}



void
test_contract_violations()
{
#if OIIO_TESTING_CONTRACT_VIOLATIONS
    Strutil::print("Testing contract violations\n");
    // Only a contract violation counts, and the mode is always reset
    OIIO_CHECK_ASSERT(violates_contract([]() { OIIO_CONTRACT_ASSERT(false); }));
    OIIO_CHECK_FALSE(violates_contract([]() { OIIO_CONTRACT_ASSERT(true); }));
    OIIO_CHECK_FALSE(violates_contract([]() { throw 1; }));
    OIIO_CHECK_FALSE(contract_violation_throws(false));

    float A[] = { 0, 1, 2, 3 };
    span<float> a(A);
    OIIO_CHECK_CONTRACT_VIOLATION(a[4]);
    OIIO_CHECK_CONTRACT_VIOLATION(a(4));
    OIIO_CHECK_CONTRACT_VIOLATION(a.first(5));
    OIIO_CHECK_CONTRACT_VIOLATION(a.first<5>());
    OIIO_CHECK_CONTRACT_VIOLATION(a.last(5));
    OIIO_CHECK_CONTRACT_VIOLATION(a.last<5>());
    OIIO_CHECK_CONTRACT_VIOLATION(a.subspan(5));
    OIIO_CHECK_CONTRACT_VIOLATION(a.subspan(2, 3));
    OIIO_CHECK_CONTRACT_VIOLATION(a.subspan<2, 3>());
#endif
}



int
main(int argc, char* argv[])
{
    // For the sake of test time, reduce the default number of benchmarking
    // trials and iterations for DEBUG, CI, and code coverage builds. Explicit
    // use of --iters or --trials will override this, since it comes before
    // the getargs() call.
    if (Strutil::eval_as_bool(Sysutil::getenv("OpenImageIO_CI"))
#if !defined(NDEBUG) || defined(OIIO_CODE_COVERAGE)
        || true
#endif
    ) {
        iterations /= 10;
        ntrials = 1;
    }

    getargs(argc, argv);

    test_span();
    test_span_mutable();
    test_span_initlist();
    test_span_vector();
    test_span_stdarray();
    test_const_strided_ptr();
    test_strided_ptr();
    test_span_strided();
    test_span_strided_mutable();
    test_make_span();
    test_as_bytes();
    test_span_cast();
    test_spancpy();
    test_spanset();
    test_spanzero();
    test_contract_violations();
    benchmark_span();

    return unit_test_failures;
}
