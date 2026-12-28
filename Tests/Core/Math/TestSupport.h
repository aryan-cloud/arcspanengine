#pragma once

#include "Arcspan/Math/Constants.h"
#include "Arcspan/Math/Util.h"

#include <cmath>

namespace Arcspan::Math::Testing
{
    struct TestCase
    {
        TestCase(const char* name, void (*run)()) noexcept;

        const char* name;
        void (*run)();
        const TestCase* next;
    };

    void Check(bool passed, const char* expression, const char* file, int line);
}

inline bool EqualFloat(float actual, float expected)
{
    return Arcspan::Math::Util::isEqual(actual, expected, Arcspan::Math::MATH_TOLERANCE);
}

inline bool EqualFloatStrict(float actual, float expected)
{
    return std::fabs(actual - expected) < Arcspan::Math::MATH_TOLERANCE;
}

#define MATH_TEST(name) \
    static void name(); \
    static const ::Arcspan::Math::Testing::TestCase registration_##name{#name, &name}; \
    static void name()

#define MATH_CHECK(expression) \
    ::Arcspan::Math::Testing::Check(static_cast<bool>(expression), #expression, __FILE__, __LINE__)
