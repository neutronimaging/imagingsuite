// SPDX-License-Identifier: GPL-3.0-only
//
// Shared helpers for the GoogleTest unit tests (migration from Qt Test).
//
// NICORE_COMPARE(actual, expected) reproduces QCOMPARE's comparison rules, so that a converted test is exactly as
// strict as before:
//   * float/double (and mixed float/double, compared as double): Qt's fuzzy comparison. If `expected` is +-inf,
//     `actual` must be the same infinity; if it is NaN, `actual` must be NaN; if it is fuzzily zero (|x| <= 1e-12
//     double, 1e-5 float, subnormals included), `actual` must be fuzzily zero; otherwise
//     |a - e| * 1e12 <= min(|a|, |e|) (double) or |a - e| * 1e5 <= min(|a|, |e|) (float).
//   * two integers: std::cmp_equal (no signed/unsigned surprises).
//   * two C strings (char * / const char *): strcmp; a null pointer only equals a null pointer.
//   * everything else: operator==.
// Like QCOMPARE it ends the test function on failure (ASSERT semantics). The table in
// testsupport/tests/tst_compare.cpp was produced by running QCOMPARE itself (Qt 6.10.3) on the same values.
//
// nicore::test::dataPath() returns the TestData folder (NICORE_TEST_DATA_DIR, set by the testsupport CMake target),
// replacing the "../../../../../../TestData" paths of the Qt Test versions.
//
// NICORE_TIMED("label") { ... } replaces QBENCHMARK { ... }: the block runs exactly once and its wall time
// (std::chrono::steady_clock) is printed as "[timing] Suite.test label: <ms> ms (wall, single run)". It is information
// only: nothing is checked, and a single run includes first-run effects (caches, thread start-up), so the numbers are
// for spotting gross changes, not for comparing small differences (README, "Unit tests").
#ifndef NICORE_TEST_H
#define NICORE_TEST_H

#include <gtest/gtest.h>

#include <chrono>
#include <cmath>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <string>
#include <type_traits>
#include <utility>

namespace nicore::test {

namespace detail {

template <typename T>
inline constexpr bool is_integer_v = std::is_integral_v<T> && !std::is_same_v<T, bool> &&
                                     !std::is_same_v<T, char> && !std::is_same_v<T, wchar_t> &&
                                     !std::is_same_v<T, char8_t> && !std::is_same_v<T, char16_t> &&
                                     !std::is_same_v<T, char32_t>;

template <typename T>
inline constexpr bool is_cstring_v = std::is_same_v<std::decay_t<T>, char *> ||
                                     std::is_same_v<std::decay_t<T>, const char *>;

template <typename T>
bool fuzzyIsNull(T x)
{
    return std::fabs(x) <= (std::is_same_v<T, float> ? T(1e-5f) : T(1e-12));
}

template <typename T>
bool fuzzyEqual(T actual, T expected)
{
    switch (std::fpclassify(expected)) {
    case FP_INFINITE:
        return std::isinf(actual) && ((expected < 0) == (actual < 0));
    case FP_NAN:
        return std::isnan(actual);
    case FP_NORMAL:
        if (!fuzzyIsNull(expected)) {
            const T scale = std::is_same_v<T, float> ? T(100000.f) : T(1000000000000.);
            return std::fabs(actual - expected) * scale <= std::fmin(std::fabs(actual), std::fabs(expected));
        }
        [[fallthrough]];
    default:   // FP_ZERO, FP_SUBNORMAL, fuzzily zero
        return fuzzyIsNull(actual);
    }
}

}   // namespace detail

/// QCOMPARE's equality rule for the operand types (see the file comment).
template <typename A, typename E>
bool qcompareEqual(const A &actual, const E &expected)
{
    using DA = std::decay_t<A>;
    using DE = std::decay_t<E>;
    if constexpr (std::is_same_v<DA, float> && std::is_same_v<DE, float>) {
        return detail::fuzzyEqual<float>(actual, expected);
    } else if constexpr (std::is_floating_point_v<DA> && std::is_floating_point_v<DE> &&
                         (std::is_same_v<DA, float> || std::is_same_v<DA, double>) &&
                         (std::is_same_v<DE, float> || std::is_same_v<DE, double>)) {
        return detail::fuzzyEqual<double>(static_cast<double>(actual), static_cast<double>(expected));
    } else if constexpr (detail::is_integer_v<DA> && detail::is_integer_v<DE>) {
        return std::cmp_equal(actual, expected);
    } else if constexpr (detail::is_cstring_v<A> && detail::is_cstring_v<E>) {
        if (actual == nullptr || expected == nullptr)
            return actual == expected;
        return std::strcmp(actual, expected) == 0;
    } else {
        return actual == expected;
    }
}

/// gtest predicate-formatter behind NICORE_COMPARE.
template <typename A, typename E>
::testing::AssertionResult qcompareFormat(const char *actualExpr, const char *expectedExpr, const A &actual,
                                          const E &expected)
{
    if (qcompareEqual(actual, expected))
        return ::testing::AssertionSuccess();
    return ::testing::AssertionFailure() << "Compared values are not the same (QCOMPARE rules)\n"
                                         << "   Actual   (" << actualExpr << "): " << ::testing::PrintToString(actual)
                                         << "\n   Expected (" << expectedExpr
                                         << "): " << ::testing::PrintToString(expected);
}

/// Wall-clock timer behind NICORE_TIMED: started on construction, prints once when finish() is called.
class TimedBlock
{
public:
    explicit TimedBlock(const char *label) : m_label(label), m_start(std::chrono::steady_clock::now()) {}

    bool done() const { return m_done; }

    void finish()
    {
        const double ms =
            std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - m_start).count();
        const ::testing::TestInfo *info = ::testing::UnitTest::GetInstance()->current_test_info();
        std::cout << "[timing] " << (info ? std::string(info->test_suite_name()) + "." + info->name() : std::string("-"))
                  << " " << m_label << ": " << std::fixed << std::setprecision(3) << ms
                  << " ms (wall, single run)" << std::endl;
        m_done = true;
    }

private:
    const char *m_label;
    std::chrono::steady_clock::time_point m_start;
    bool m_done = false;
};

/// Folder with the test data (NICORE_TEST_DATA_DIR), with a trailing '/'.
inline std::string dataPath()
{
#ifdef NICORE_TEST_DATA_DIR
    return std::string(NICORE_TEST_DATA_DIR) + "/";
#else
    return "TestData/";
#endif
}

}   // namespace nicore::test

/// QCOMPARE replacement: same comparison rules, ends the test on failure.
#define NICORE_COMPARE(actual, expected) ASSERT_PRED_FORMAT2(::nicore::test::qcompareFormat, actual, expected)

/// QBENCHMARK replacement: runs the following block once and prints its wall time (see the file comment). If the
/// block ends early (a failed ASSERT returns from the test), no time is printed.
#define NICORE_TIMED(label)                                                                           \
    for (::nicore::test::TimedBlock nicore_timed_block_(label); !nicore_timed_block_.done();         \
         nicore_timed_block_.finish())

#endif   // NICORE_TEST_H
