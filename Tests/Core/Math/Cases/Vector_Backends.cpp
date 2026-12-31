#include "Arcspan/Math.h"
#include "SIMD/Scalar/Vec3Scalar.h"
#include "SIMD/Scalar/Vec4Scalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/Vec3SSE2.h"
#include "SIMD/SSE2/Vec4SSE2.h"
#endif
#include "TestSupport.h"

#include <cfenv>
#include <cstdint>
#include <cstring>
#include <limits>
#include <span>
#include <utility>

using namespace Arcspan::Math;

static_assert(sizeof(Vec3) == 16 && alignof(Vec3) == 16);
static_assert(sizeof(Vec4) == 16 && alignof(Vec4) == 16);
static_assert(sizeof(Quat) == 16 && alignof(Quat) == 16);
static_assert(sizeof(Mat4) == 64 && alignof(Mat4) == 16);
static_assert(sizeof(Vec3Proxy) == 12 && alignof(Vec3Proxy) == 4);
static_assert(noexcept(std::declval<const Vec3&>().getNorm()) && noexcept(std::declval<const Vec4&>().getNorm()));

namespace
{
    constexpr float infinity = std::numeric_limits<float>::infinity();
    constexpr float quietNaN = std::numeric_limits<float>::quiet_NaN();

    template<class V, class K>
    void CheckArithmetic(const V& a, const V& b)
    {
        MATH_CHECK(K::Add(a, b).isEqual(a + b, 0));
        MATH_CHECK(K::Subtract(a, b).isEqual(a - b, 0));
        MATH_CHECK(K::Scale(a, -2.5f).isEqual(a * -2.5f, 0));
        MATH_CHECK(K::ScaleLeft(a, -2.5f).isEqual(-2.5f * a, 0));
        MATH_CHECK(K::Negate(a).isEqual(-a, 0));
        MATH_CHECK(K::Dot(a, b) == a.dot(b));
        MATH_CHECK(K::Length(a) == static_cast<float>(a.len()));
        V result = a;
        MATH_CHECK((&(result += b) == &result) && result.isEqual(K::Add(a, b), 0));
        result = a;
        MATH_CHECK((&(result -= b) == &result) && result.isEqual(K::Subtract(a, b), 0));
        result = a;
        MATH_CHECK((&(result *= -2.5f) == &result) && result.isEqual(K::Scale(a, -2.5f), 0));
        result = a;
        MATH_CHECK((result += result).isEqual(K::Add(a, a), 0));
        MATH_CHECK((result -= result).isZero(0));
    }

    template<class V, class K>
    void CheckNorm(const V& input, const V& expected)
    {
        constexpr float rounding = 2 * std::numeric_limits<float>::epsilon();
        MATH_CHECK(K::Normalize(input).isEqual(expected, rounding));
        V result = input;
        MATH_CHECK(result.getNorm().isEqual(expected, rounding));
        MATH_CHECK((&result.norm() == &result) && result.isEqual(expected, rounding));
    }

    template<class V, class M, class K>
    void CheckTransform(const V& input, const M& matrix, const V& expected)
    {
        MATH_CHECK(K::Transform(input, matrix).isEqual(expected, 0));
        MATH_CHECK((input * matrix).isEqual(expected, 0));
        V result = input;
        MATH_CHECK((&(result *= matrix) == &result) && result.isEqual(expected, 0));
    }
}

MATH_TEST(Vector_Backends_ArithmeticAndProducts)
{
    const Vec3 a(1.5f, -2, 0.25f), b(-2, 1.25f, 4);
    const Vec4 c(1.5f, -2, 0.25f, -0.5f), d(-2, 1.25f, 4, 3);
    MATH_CHECK(a.dot(b) == -4.5f && c.dot(d) == -6.0f);
    MATH_CHECK(a.cross(b).isEqual(Vec3(-8.3125f, -6.5f, -2.125f), 0));
    MATH_CHECK(a.cross(b).isEqual(-b.cross(a), 0));
    MATH_CHECK(a.cross(a).isZero(0) && a.cross(2 * a).isZero(0));
    MATH_CHECK(Vec3(1, 0, 0).cross(Vec3(0, 1, 0)).isEqual(Vec3(0, 0, 1), 0));
    MATH_CHECK(std::signbit((-Vec3()).x()) && std::signbit((-Vec4()).w()));
    MATH_CHECK(std::isnan(Vec3(quietNaN, 1, 2).dot(b)) && std::isinf(Vec4(1, 2, 3, infinity).dot(d)));
    CheckArithmetic<Vec3, Detail::Scalar::Vec3Kernel>(a, b);
    CheckArithmetic<Vec4, Detail::Scalar::Vec4Kernel>(c, d);
#ifdef ARCSPAN_MATH_HAS_SSE2
    CheckArithmetic<Vec3, Detail::SSE2::Vec3Kernel>(a, b);
    CheckArithmetic<Vec4, Detail::SSE2::Vec4Kernel>(c, d);
    MATH_CHECK(Detail::SSE2::Vec3Kernel::Cross(a, b).isEqual(a.cross(b), 0));
#endif
}

MATH_TEST(Vector_Backends_LengthAndNormalization)
{
    const float tiny = std::numeric_limits<float>::denorm_min();
    using S3 = Detail::Scalar::Vec3Kernel;
    using S4 = Detail::Scalar::Vec4Kernel;
    for (float scale : {tiny, 1e-30f, 1.0f, 1e30f, std::numeric_limits<float>::max()})
    {
        const Vec3 a(scale, -scale, scale);
        const Vec4 b(scale, -scale, scale, -scale);
        const float unit = static_cast<float>(1.0 / std::sqrt(3.0));
        const Vec3 expected3(unit, -unit, unit);
        const Vec4 expected4(0.5f, -0.5f, 0.5f, -0.5f);
        CheckNorm<Vec3, S3>(a, expected3);
        CheckNorm<Vec4, S4>(b, expected4);
#ifdef ARCSPAN_MATH_HAS_SSE2
        CheckNorm<Vec3, Detail::SSE2::Vec3Kernel>(a, expected3);
        CheckNorm<Vec4, Detail::SSE2::Vec4Kernel>(b, expected4);
#endif
    }
    for (float invalid : {0.0f, infinity, quietNaN})
    {
        CheckNorm<Vec3, S3>(Vec3(invalid, 0, 0), Vec3());
        CheckNorm<Vec4, S4>(Vec4(0, 0, 0, invalid), Vec4());
#ifdef ARCSPAN_MATH_HAS_SSE2
        CheckNorm<Vec3, Detail::SSE2::Vec3Kernel>(Vec3(invalid, 0, 0), Vec3());
        CheckNorm<Vec4, Detail::SSE2::Vec4Kernel>(Vec4(0, 0, 0, invalid), Vec4());
#endif
    }
    Vec3 vector(3, 4, 0);
    const Vec3Proxy snapshot = vector.len();
    vector.set(0, 0, 1);
    MATH_CHECK(snapshot > vector.len() && snapshot != vector.len() && snapshot * vector.len() == 5);
    MATH_CHECK(snapshot == Vec3(0, 0, -5).len() && static_cast<float>(snapshot) == 5);
    MATH_CHECK(static_cast<float>(Vec3(tiny, tiny, tiny).len()) == 0 && Vec4(0, 0, 0, -2).len() == 2);
    MATH_CHECK(std::isinf(static_cast<float>(Vec3(1e30f, 0, 0).len())));
    MATH_CHECK(std::isinf(Vec4(0, 0, 0, 1e30f).len()) && std::isnan(Vec4(0, 0, 0, quietNaN).len()));
}

MATH_TEST(Vector_Backends_MatrixProducts)
{
    const Vec3 a(2, -1, 0.5f), expected3(-3, -7.5f, 12.75f);
    const Vec4 b(a, -1.5f), expected4(-7.5f, -6, 6.75f, -3);
    const Mat3 m3(Mat4(Vec4(1, -2, 3, quietNaN), Vec4(4, 5, -6, infinity),
        Vec4(-2, 3, 1.5f, -infinity), Vec4(quietNaN, quietNaN, quietNaN, quietNaN)));
    const Mat4 m4(Vec4(1, -2, 3, 2), Vec4(4, 5, -6, 3), Vec4(-2, 3, 1.5f, -2), Vec4(3, -1, 4, 2));
    CheckTransform<Vec3, Mat3, Detail::Scalar::Vec3Kernel>(a, m3, expected3);
    CheckTransform<Vec4, Mat4, Detail::Scalar::Vec4Kernel>(b, m4, expected4);
#ifdef ARCSPAN_MATH_HAS_SSE2
    CheckTransform<Vec3, Mat3, Detail::SSE2::Vec3Kernel>(a, m3, expected3);
    CheckTransform<Vec4, Mat4, Detail::SSE2::Vec4Kernel>(b, m4, expected4);
#endif
    MATH_CHECK((a * Mat3(Identity)).isEqual(a, 0) && (b * Mat4(Identity)).isEqual(b, 0));
    MATH_CHECK((a * Mat3(Scale(2, 3, 4))).isEqual(Vec3(4, -3, 2), 0));
    const Rot rotation(Rot1::Z, MATH_PI2);
    MATH_CHECK((Vec3(1, 0, 0) * Mat3(rotation)).isEqual(Vec3(0, 1, 0)));
    MATH_CHECK((Vec4(1, 0, 0, -0.25f) * rotation).isEqual(Vec4(0, 1, 0, -0.25f)));
}

#if defined(_MSC_VER) && !defined(__clang__)
#pragma fenv_access(on)
#endif
MATH_TEST(Vector_Backends_Vec3Padding)
{
    Vec3 a(1, 2, 3);
    auto bytes = std::as_writable_bytes(std::span(&a, 1));
    const std::uint32_t poison = 0x7f800001u;
    std::memcpy(bytes.data() + 3 * sizeof(float), &poison, sizeof(poison));
    const Vec3 b(2, 3, 4);
    MATH_CHECK((a + b).isEqual(Vec3(3, 5, 7), 0) && a.dot(b) == 20);
    MATH_CHECK((a += b).isEqual(Vec3(3, 5, 7), 0));
    std::uint32_t after;
    std::memcpy(&after, bytes.data() + 3 * sizeof(float), sizeof(after));
    MATH_CHECK(after == poison);
#ifdef ARCSPAN_MATH_HAS_SSE2
    using K = Detail::SSE2::Vec3Kernel;
    volatile float unbounded = infinity;
    std::feclearexcept(FE_ALL_EXCEPT);
    const Vec3 scaled = K::Scale(a, unbounded);
    const int scaleExceptions = std::fetestexcept(FE_INVALID);
    MATH_CHECK(scaleExceptions == 0 && std::isinf(scaled.x()) && std::isinf(scaled.y()) && std::isinf(scaled.z()));
    const Mat3 matrix(Vec3(1, 2, 3), Vec3(2, 1, 3), Vec3(3, 2, 1));
    MATH_CHECK((a *= matrix).isEqual(Vec3(34, 25, 31), 0));
    std::memcpy(&after, bytes.data() + 3 * sizeof(float), sizeof(after));
    MATH_CHECK(after == poison);
    std::feclearexcept(FE_ALL_EXCEPT);
    const Vec3 transformed = K::Transform(Vec3(unbounded, 2, 3), matrix);
    const int transformExceptions = std::fetestexcept(FE_INVALID);
    MATH_CHECK(transformExceptions == 0 && std::isinf(transformed.x()) && std::isinf(transformed.y()) &&
        std::isinf(transformed.z()));
    std::feclearexcept(FE_ALL_EXCEPT);
    const Vec3 invalidScale = K::Scale(Vec3(0, 2, 3), unbounded);
    const int realInvalid = std::fetestexcept(FE_INVALID);
    MATH_CHECK(realInvalid != 0 && std::isnan(invalidScale.x()));
#endif
}
#if defined(_MSC_VER) && !defined(__clang__)
#pragma fenv_access(off)
#endif
