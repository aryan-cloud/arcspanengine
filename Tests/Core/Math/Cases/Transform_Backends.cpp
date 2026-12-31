#include "SIMD/Scalar/TransformScalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/TransformSSE2.h"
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
    using ScalarKernel = Detail::Scalar::TransformKernel;
#ifdef ARCSPAN_MATH_HAS_SSE2
    using SSE2Kernel = Detail::SSE2::TransformKernel;
#endif
    constexpr float inf = std::numeric_limits<float>::infinity();
    constexpr float max = std::numeric_limits<float>::max();

    bool Same(float a, float b)
    {
        return std::bit_cast<std::uint32_t>(a) == std::bit_cast<std::uint32_t>(b) || (std::isnan(a) && std::isnan(b));
    }

    bool Same(const Vec3& a, const Vec3& b)
    {
        return Same(a.x(), b.x()) && Same(a.y(), b.y()) && Same(a.z(), b.z());
    }

    bool Same(const Mat4& a, const Mat4& b)
    {
        using Components = std::array<float, 16>;
        const auto left = std::bit_cast<Components>(a), right = std::bit_cast<Components>(b);
        for (std::size_t i = 0; i < left.size(); ++i)
            if (!Same(left[i], right[i]))
                return false;
        return true;
    }

    Mat4 MatrixReference(const Transform& transform)
    {
        const Mat4 r = transform.rotation.toMatrix();
        const float x = transform.scale.x(), y = transform.scale.y(), z = transform.scale.z();
        return Mat4(Vec4(r.m0() * x, r.m1() * x, r.m2() * x, 0.0f),
            Vec4(r.m4() * y, r.m5() * y, r.m6() * y, 0.0f),
            Vec4(r.m8() * z, r.m9() * z, r.m10() * z, 0.0f), Vec4(transform.position, 1.0f));
    }

    Vec3 ApplyReference(const Mat4& m, const Vec3& value, bool point)
    {
        const auto matrix = std::bit_cast<std::array<float, 16>>(m);
        const double x = value.x(), y = value.y(), z = value.z();
        const auto component = [&](std::size_t column) {
            return Detail::NarrowFloat(x * matrix[column] + y * matrix[4 + column] + z * matrix[8 + column]
                + (point ? matrix[12 + column] : 0.0));
        };
        return Vec3(component(0), component(1), component(2));
    }
}

MATH_TEST(Transform_Backends_RoundedRowsAndApplication)
{
    const Transform mixed(Vec3(0x1p25f, -7, 3), Quat(2, -3, 7, 5), Vec3(-2, 0.25f, 4));
    const std::array fixtures{
        Transform(), mixed, Transform(Vec3(2, 3, 4), Quat(0, 0, 0, 0), Vec3(-0.0f, -1, 0)),
        Transform(Vec3(inf, -inf, 0), Quat(inf, 0, 0, 1), Vec3(2, 3, -4)),
        Transform(Vec3(0x1p100f, -0x1p100f, -0.0f), Quat(), Vec3(1, 1, 1)),
        Transform(Vec3(-2, 3, 4), Quat(1, 2, 3, 4), Vec3(max, 0.25f, -3))
    };
    for (const auto& transform : fixtures)
    {
        const Mat4 matrix = MatrixReference(transform);
        MATH_CHECK(Same(transform.toMatrix(), matrix));
        MATH_CHECK(Same(ScalarKernel::ToMatrix(transform), matrix));
#ifdef ARCSPAN_MATH_HAS_SSE2
        MATH_CHECK(Same(SSE2Kernel::ToMatrix(transform), matrix));
#endif
        for (const auto& input : {Vec3(3, -4, 5), Vec3(-0.0f, 0.0f, -0.0f), Vec3(max, -max, 1), Vec3(inf, 1, 1)})
        {
            const Vec3 point = ApplyReference(matrix, input, true), vector = ApplyReference(matrix, input, false);
            MATH_CHECK(Same(transform.transformPoint(input), point));
            MATH_CHECK(Same(transform.transformVector(input), vector));
            MATH_CHECK(Same(ScalarKernel::Apply<true>(transform, input), point));
            MATH_CHECK(Same(ScalarKernel::Apply<false>(transform, input), vector));
#ifdef ARCSPAN_MATH_HAS_SSE2
            MATH_CHECK(Same(SSE2Kernel::Apply<true>(transform, input), point));
            MATH_CHECK(Same(SSE2Kernel::Apply<false>(transform, input), vector));
#endif
        }
    }
    MATH_CHECK(Same(fixtures[4].transformPoint(Vec3(max, -max, 0)), Vec3(inf, -inf, 0)));
}

#if defined(_MSC_VER) && !defined(__clang__)
#pragma fenv_access(on)
#endif
MATH_TEST(Transform_Backends_PaddingAndHomogeneousLane)
{
    Transform transform(Vec3(2, 3, 4), Quat(1, 2, 3, 4), Vec3(2, -3, 4));
    Vec3 input(inf, 1.0f, -1.0f);
    const std::uint32_t poison = 0x7f800001u;
    for (Vec3* value : {&input, &transform.position, &transform.scale})
    {
        auto bytes = std::as_writable_bytes(std::span(value, 1));
        std::memcpy(bytes.data() + 3 * sizeof(float), &poison, sizeof(poison));
    }
    std::feclearexcept(FE_ALL_EXCEPT);
    const Vec3 point = transform.transformPoint(input);
    MATH_CHECK(std::fetestexcept(FE_INVALID) == 0 && Same(point, Vec3(inf, inf, -inf)));
#ifdef ARCSPAN_MATH_HAS_SSE2
    std::feclearexcept(FE_ALL_EXCEPT);
    const Vec3 packed = SSE2Kernel::Apply<true>(transform, input);
    MATH_CHECK(std::fetestexcept(FE_INVALID) == 0 && Same(packed, point));
#endif
    transform.scale.x(inf);
    std::feclearexcept(FE_ALL_EXCEPT);
    const Mat4 matrix = transform.toMatrix();
    MATH_CHECK(std::fetestexcept(FE_INVALID) == 0);
    MATH_CHECK(Same(matrix.get(Row4::i0).w(), 0.0f) && Same(matrix.m15(), 1.0f));
    MATH_CHECK(Same(matrix, MatrixReference(transform)));
}

MATH_TEST(Transform_Backends_ComposeAndCheckedAliasing)
{
    const Transform local(Vec3(1, 2, 3), Quat(0, 0, 1, 2), Vec3(1, 2, 1));
    const Transform parent(Vec3(5, 6, 7), Quat(), Vec3(-2, 3, 4));
    const Mat4 expected = MatrixReference(local) * MatrixReference(parent);
    const Mat4 composed = Transform::Compose(local, parent);
    MATH_CHECK(Same(composed, expected));
    MATH_CHECK(Same(ScalarKernel::Compose(local, parent), expected));
#ifdef ARCSPAN_MATH_HAS_SSE2
    MATH_CHECK(Same(SSE2Kernel::Compose(local, parent), expected));
#endif
    MATH_CHECK(std::abs(Vec3(composed.get(Row4::i0)).dot(Vec3(composed.get(Row4::i1)))) > 1.0f);

    Transform shifted(Vec3(0x1p25f, 0, 0), Quat(), Vec3(3, -2, 4));
    const Vec3 world(0x1p25f + 4, 4, -4);
    MATH_CHECK(shifted.tryInverseTransformPoint(world, shifted.position));
    MATH_CHECK(Same(shifted.position, Vec3(4.0f * (1.0f / 3.0f), -2, -1)));
    Vec3 normal(0, 1, 0);
    MATH_CHECK(shifted.tryTransformNormal(normal, normal) && normal.y() == -1);
    shifted.scale.x(0);
    Vec3 sentinel = world;
    MATH_CHECK(!shifted.tryInverseTransformPoint(sentinel, sentinel) && Same(sentinel, world));
    MATH_CHECK(!shifted.tryTransformNormal(sentinel, sentinel) && Same(sentinel, world));
}
