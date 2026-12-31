#include "SIMD/Scalar/QuatScalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/QuatSSE2.h"
#endif
#include "TestSupport.h"

#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>

using namespace Arcspan::Math;

namespace
{
    using Scalar = Detail::Scalar::QuatKernel;
#ifdef ARCSPAN_MATH_HAS_SSE2
    using SSE2 = Detail::SSE2::QuatKernel;
#endif
    constexpr float huge = std::numeric_limits<float>::max();
    constexpr float tiny = std::numeric_limits<float>::denorm_min();
    constexpr float inf = std::numeric_limits<float>::infinity();
    constexpr float quietNaN = std::numeric_limits<float>::quiet_NaN();

    bool Same(float a, float b)
    {
        return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b) || (std::isnan(a) && std::isnan(b));
    }

    bool Same(const Quat& a, const Quat& b)
    {
        return Same(a.x(), b.x()) && Same(a.y(), b.y()) && Same(a.z(), b.z()) && Same(a.w(), b.w());
    }

    bool Same(const Vec3& a, const Vec3& b)
    {
        return Same(a.x(), b.x()) && Same(a.y(), b.y()) && Same(a.z(), b.z());
    }

    bool Same(const Mat4& a, const Mat4& b)
    {
        using Bits = std::array<std::uint32_t, 16>;
        return std::bit_cast<Bits>(a) == std::bit_cast<Bits>(b);
    }
}

MATH_TEST(Quat_Backends_ProductAndDot)
{
    const Quat a(1, 2, 3, 4), b(-2, 1, 4, 3);
    MATH_CHECK(Same(a * b, Quat(-10, 20, 20, 0)));
    Quat compound = a;
    MATH_CHECK(&(compound *= b) == &compound && Same(compound, a * b));
    MATH_CHECK(&(compound *= compound) == &compound && Same(compound, (a * b) * (a * b)));

    const Quat edge(huge, 0, 0, 1), offset(0x1p100f, 0, 0, 1);
    // A result above FLT_MAX but below the cast overflow midpoint still narrows to infinity.
    MATH_CHECK(Same((edge * offset).x(), inf));
    MATH_CHECK(Same(((-edge) * offset).x(), -inf));
    const Quat cancellation(0x1p60f, 1, 1, 0x1p60f), weights(1, 3, 1, -1);
    MATH_CHECK(Same((cancellation * weights).x(), 2.0f));
    MATH_CHECK(Quat(0x1p60f, 1, -0x1p60f, 2).dot(Quat(1, 1, 1, 1)) == 2.0f);

    const std::array fixtures{
        std::array{a, b}, std::array{edge, offset}, std::array{cancellation, weights},
        std::array{Quat(-0.0f, 0, -0.0f, 0), Quat(-1, 0, -1, -0.0f)},
        std::array{Quat(inf, quietNaN, 1, 0), Quat(1, 0, -1, 1)}, std::array{Quat(tiny, -tiny, 1, tiny), -b}
    };
    for (const auto& [lhs, rhs] : fixtures)
    {
        const Quat product = Scalar::Multiply(lhs, rhs);
        const double dot = Scalar::Dot(lhs, rhs);
        MATH_CHECK(Same(lhs * rhs, product));
        MATH_CHECK(Same(lhs.dot(rhs), Detail::NarrowFloat(dot)));
#ifdef ARCSPAN_MATH_HAS_SSE2
        MATH_CHECK(Same(SSE2::Multiply(lhs, rhs), product));
        MATH_CHECK(SSE2::Dot(lhs, rhs) == dot || (std::isnan(SSE2::Dot(lhs, rhs)) && std::isnan(dot)));
#endif
    }
}

#if defined(_MSC_VER) && !defined(__clang__)
#pragma fenv_access(on)
#endif
MATH_TEST(Quat_Backends_RotationAndNormalization)
{
    Vec3 input(4, -2, 9);
    const std::uint32_t poison = 0x7f800001u;
    auto bytes = std::as_writable_bytes(std::span(&input, 1));
    std::memcpy(bytes.data() + 3 * sizeof(float), &poison, sizeof(poison));
    const Quat a(2, -3, 7, 5), b(1, 3, -4, 2);
    constexpr float tolerance = 6e-6f;
    MATH_CHECK((a * b).toMatrix().isEqual(a.toMatrix() * b.toMatrix(), tolerance));
    MATH_CHECK(b.rotate(a.rotate(input)).isEqual((a * b).rotate(input), tolerance));
    MATH_CHECK(a.rotate(input).isEqual(Vec3(Vec4(input, 0) * a.toMatrix()), tolerance));

    for (const Quat& q : {a, -a, Quat(0, 0, 0, 0), Quat(-0.0f, 0, -0.0f, -1),
        Quat(tiny, tiny, -tiny, 0), Quat(huge, huge / 2, 0, 0), Quat(inf, 0, quietNaN, 1)})
    {
        const Quat normalized = Scalar::Normalize(q);
        Quat inPlace = q;
        MATH_CHECK(&inPlace.norm() == &inPlace && Same(normalized, inPlace));
        const Mat4 matrix = Scalar::ToMatrix(q);
        MATH_CHECK(Same(q.toMatrix(), matrix));
#ifdef ARCSPAN_MATH_HAS_SSE2
        MATH_CHECK(Same(SSE2::Normalize(q), normalized));
        MATH_CHECK(Same(SSE2::ToMatrix(q), matrix));
#endif
        for (const Vec3& v : {input, Vec3(0, 0, huge), Vec3(huge, -huge, tiny), Vec3(inf, quietNaN, 1)})
        {
            const Vec3 rotated = Scalar::Rotate(q, v);
            MATH_CHECK(Same(q.rotate(v), rotated));
#ifdef ARCSPAN_MATH_HAS_SSE2
            MATH_CHECK(Same(SSE2::Rotate(q, v), rotated));
#endif
        }
    }
#ifdef ARCSPAN_MATH_HAS_SSE2
    std::feclearexcept(FE_ALL_EXCEPT);
    const Vec3 rotated = SSE2::Rotate(a, input);
    MATH_CHECK(std::fetestexcept(FE_INVALID) == 0);
    MATH_CHECK(Same(rotated, Scalar::Rotate(a, input)));
#endif
}
#if defined(_MSC_VER) && !defined(__clang__)
#pragma fenv_access(off)
#endif
