#pragma once

// A deliberately tiny test harness: the camera library's tests only need checks and a
// registry, and this keeps the build free of third-party downloads.

#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace rtc_test {

struct STestCase
{
    char const*           name;
    std::function<void()> body;
};

inline std::vector<STestCase>& registry()
{
    static std::vector<STestCase> tests;
    return tests;
}

inline int& failureCount()
{
    static int failures = 0;
    return failures;
}

struct SRegistrar
{
    SRegistrar(char const* name, std::function<void()> body) { registry().push_back({name, std::move(body)}); }
};

inline void reportFailure(char const* file, int line, std::string const& message)
{
    ++failureCount();
    std::printf("    FAILED %s(%d): %s\n", file, line, message.c_str());
}

} // namespace rtc_test

#define RTC_TEST_CONCAT_INNER(a, b) a##b
#define RTC_TEST_CONCAT(a, b) RTC_TEST_CONCAT_INNER(a, b)

#define RTC_TEST(name)                                                                                                 \
    static void                   name();                                                                              \
    static ::rtc_test::SRegistrar RTC_TEST_CONCAT(name, _registrar)(#name, &name);                                     \
    static void                   name()

#define RTC_CHECK(expression)                                                                                          \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(expression))                                                                                             \
        {                                                                                                              \
            ::rtc_test::reportFailure(__FILE__, __LINE__, #expression);                                                \
        }                                                                                                              \
    } while (false)

#define RTC_CHECK_NEAR(actual, expected, tolerance)                                                                    \
    do                                                                                                                 \
    {                                                                                                                  \
        double const rtcActual_   = static_cast<double>(actual);                                                       \
        double const rtcExpected_ = static_cast<double>(expected);                                                     \
        if (!(std::abs(rtcActual_ - rtcExpected_) <= static_cast<double>(tolerance)))                                  \
        {                                                                                                              \
            ::rtc_test::reportFailure(__FILE__, __LINE__,                                                              \
                                      std::string(#actual " == " #expected ": got ") + std::to_string(rtcActual_) +    \
                                          ", expected " + std::to_string(rtcExpected_));                               \
        }                                                                                                              \
    } while (false)

#define RTC_CHECK_VEC_NEAR(actual, expected, tolerance)                                                                \
    do                                                                                                                 \
    {                                                                                                                  \
        auto const rtcA_ = (actual);                                                                                   \
        auto const rtcE_ = (expected);                                                                                 \
        if (rtcA_.distance(rtcE_) > (tolerance))                                                                       \
        {                                                                                                              \
            char rtcBuffer_[256];                                                                                      \
            std::snprintf(rtcBuffer_, sizeof(rtcBuffer_), "%s: got (%.4f, %.4f, %.4f), expected (%.4f, %.4f, %.4f)",   \
                          #actual, rtcA_.x, rtcA_.y, rtcA_.z, rtcE_.x, rtcE_.y, rtcE_.z);                              \
            ::rtc_test::reportFailure(__FILE__, __LINE__, rtcBuffer_);                                                 \
        }                                                                                                              \
    } while (false)
