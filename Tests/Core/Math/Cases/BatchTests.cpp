#include "Arcspan/Math.h"
#include "SIMD/Scalar/BatchScalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/BatchSSE2.h"
#endif
#include "TestSupport.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

using namespace Arcspan::Math;

namespace
{
    using ScalarKernel = Detail::Scalar::BatchKernel;
#ifdef ARCSPAN_MATH_HAS_SSE2
    using SSE2Kernel = Detail::SSE2::BatchKernel;
#endif

    constexpr auto inf = std::numeric_limits<float>::infinity();
    constexpr auto quietNaN = std::numeric_limits<float>::quiet_NaN();
    constexpr auto max = std::numeric_limits<float>::max();
    constexpr auto tiny = std::numeric_limits<float>::denorm_min();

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
}

MATH_TEST(Batch_SharedTransformAndRotation)
{
    const Transform transform(Vec3(9, -4, 3), Quat(2, -3, 7, 5), Vec3(-2, 0.25f, 3));
    std::array<Vec3, 17> input;
    for (std::size_t i = 0; i < input.size(); ++i)
        input[i] = Vec3(static_cast<float>(i) - 7, 4 - static_cast<float>(i), -2);
    const Vec3 guard(-91, 39, 21);

    for (std::size_t count : {0, 1, 2, 3, 4, 5, 7, 8, 9, 17})
    {
        const auto in = std::span<const Vec3>(input).first(count);
        std::array<Vec3, 19> storage;
        storage.fill(guard);
        const auto out = std::span(storage).subspan(1, count);
        MATH_CHECK(Batch::TransformPoints(transform, in, out));
        for (std::size_t i = 0; i < count; ++i)
            MATH_CHECK(Same(out[i], transform.transformPoint(in[i])));
        MATH_CHECK(Same(storage.front(), guard) && Same(storage[count + 1], guard));

        std::copy(in.begin(), in.end(), out.begin());
        MATH_CHECK(Batch::TransformVectors(transform, out, out));
        for (std::size_t i = 0; i < count; ++i)
            MATH_CHECK(Same(out[i], transform.transformVector(in[i])));

        MATH_CHECK(Batch::TransformDirections(transform, in, out));
        for (std::size_t i = 0; i < count; ++i)
            MATH_CHECK(Same(out[i], transform.transformDirection(in[i])));

        std::copy(in.begin(), in.end(), out.begin());
        MATH_CHECK(Batch::RotateVectors(transform.rotation, out, out));
        for (std::size_t i = 0; i < count; ++i)
            MATH_CHECK(Same(out[i], transform.rotation.rotate(in[i])));
    }
}

MATH_TEST(Batch_ValidationAndAliasedTransformMembers)
{
    Transform transform(Vec3(2, 3, 4), Quat(1, 2, 3, 4), Vec3(2, -3, 1));
    const std::array points{Vec3(1, 2, 3), Vec3(4, 5, 6), Vec3(7, 8, 9)};
    auto values = points;
    const std::span span(values);
    MATH_CHECK(!Batch::TransformPoints(transform, span.first(2), span));
    MATH_CHECK(!Batch::TransformVectors(transform, span.first(2), span.last(2)));
    MATH_CHECK(!Batch::TransformDirections(transform, span.last(2), span.first(2)));
    MATH_CHECK(!Batch::RotateVectors(transform.rotation, span.last(2), span.first(2)));
    MATH_CHECK(!Batch::TransformPoints(std::span(&transform, 1), points, span));
    for (std::size_t i = 0; i < points.size(); ++i)
        MATH_CHECK(Same(values[i], points[i]));
    const Vec3 original = transform.position;
    const auto member = std::span(&transform.position, 1);
    MATH_CHECK(!Batch::TransformPoints(std::span(&transform, 1), std::span(points).first(1), member));
    MATH_CHECK(Same(transform.position, original));
    MATH_CHECK(Batch::TransformPoints(transform, std::span(points).first(1), member));
    MATH_CHECK(Same(transform.position, Transform(original, transform.rotation, transform.scale).transformPoint(points[0])));
    MATH_CHECK(Batch::TransformPoints(std::span<const Transform>{}, {}, {}));
    MATH_CHECK(Batch::MultiplyMatrices({}, {}, {}));
}

MATH_TEST(Batch_PairwiseMatchesIndividualProducts)
{
    const std::array transforms{
        Transform(Vec3(2, 3, 4), Quat(1, 2, 3, 4), Vec3(-3, 2, 1)),
        Transform(Vec3(), Quat(), Vec3(-0.0f, 5, 3)),
        Transform(Vec3(1, 2, 3), Quat(1, 0, inf, 0), Vec3(2, 3, -4))
    };
    const std::array points{Vec3(5, 4, 2), Vec3(-0.0f, 3, 4), Vec3(max, 2, 3)};
    auto results = points;
    MATH_CHECK(Batch::TransformPoints(transforms, results, results));
    for (std::size_t i = 0; i < results.size(); ++i)
        MATH_CHECK(Same(results[i], transforms[i].transformPoint(points[i])));

    const std::array left{transforms[0].toMatrix(), transforms[1].toMatrix(),
        Mat4(Vec4(1, 2, 3, 4), Vec4(0, 1, 2, 3), Vec4(6, 2, 3, 1), Vec4(2, 3, 5, 7))};
    const std::array right{transforms[2].toMatrix(), left[2], left[0]};
    auto matrices = right;
    MATH_CHECK(Batch::MultiplyMatrices(left, matrices, matrices));
    for (std::size_t i = 0; i < matrices.size(); ++i)
        MATH_CHECK(Same(matrices[i], left[i] * right[i]));
    matrices = left;
    MATH_CHECK(Batch::MultiplyMatrices(matrices, right, matrices));
    for (std::size_t i = 0; i < matrices.size(); ++i)
        MATH_CHECK(Same(matrices[i], left[i] * right[i]));

#ifdef ARCSPAN_MATH_HAS_SSE2
    SSE2Kernel::TransformPairwise(transforms, points, results);
    SSE2Kernel::MultiplyMatrices(left, right, matrices);
    for (std::size_t i = 0; i < matrices.size(); ++i)
    {
        MATH_CHECK(Same(results[i], transforms[i].transformPoint(points[i])));
        MATH_CHECK(Same(matrices[i], left[i] * right[i]));
    }
#endif

    matrices = right;
    const std::span matrixSpan(matrices);
    MATH_CHECK(!Batch::MultiplyMatrices(std::span(left).first(2), matrixSpan.first(2), matrixSpan.last(2)));
    MATH_CHECK(!Batch::MultiplyMatrices(left, std::span(right).first(2), matrices));
    for (std::size_t i = 0; i < matrices.size(); ++i)
        MATH_CHECK(Same(matrices[i], right[i]));
}

#if defined(_MSC_VER) && !defined(__clang__)
#pragma fenv_access(on)
#endif
MATH_TEST(Batch_BackendsNumericalBoundariesAndPadding)
{
    std::array input{Vec3(inf, 1, -1), Vec3(1, 2, 3), Vec3(-max, max, tiny), Vec3(quietNaN, -0.0f, 0), Vec3(tiny, -tiny, max)};
    const std::uint32_t poison = 0x7f800001u;
    for (Vec3& vector : input)
    {
        auto bytes = std::as_writable_bytes(std::span(&vector, 1));
        std::memcpy(bytes.data() + 3 * sizeof(float), &poison, sizeof(poison));
    }
    const auto in = std::span<const Vec3>(input);
    std::array<Vec3, 5> scalar, packed;
    const Transform transform(Vec3(0x1p100f, -0.0f, tiny), Quat(1, 2, 3, 4), Vec3(2, -3, 4));
    std::feclearexcept(FE_ALL_EXCEPT);
    MATH_CHECK(Batch::TransformPoints(transform, in.first(2), std::span(packed).first(2)));
    MATH_CHECK(std::fetestexcept(FE_INVALID) == 0);
    ScalarKernel::TransformShared<true>(transform, in, scalar);
#ifdef ARCSPAN_MATH_HAS_SSE2
    std::feclearexcept(FE_ALL_EXCEPT);
    SSE2Kernel::TransformShared<true>(transform, in.first(2), std::span(packed).first(2));
    MATH_CHECK(std::fetestexcept(FE_INVALID) == 0);
    SSE2Kernel::TransformShared<true>(transform, in, packed);
#else
    MATH_CHECK(Batch::TransformPoints(transform, in, packed));
#endif
    for (std::size_t i = 0; i < input.size(); ++i)
        MATH_CHECK(Same(scalar[i], packed[i]) && Same(scalar[i], transform.transformPoint(input[i])));

    const Transform translated(Vec3(0x1p100f, -0x1p100f, -0.0f));
    const std::array edge{Vec3(max, -max, -0.0f), Vec3(0.0f, -0.0f, 0.0f)};
    const auto edgeOut = std::span(packed).first(edge.size());
    MATH_CHECK(Batch::TransformPoints(translated, edge, edgeOut));
    MATH_CHECK(Same(edgeOut[0], Vec3(inf, -inf, 0.0f)));

    for (const Quat& q : {Quat(2, 3, 0, 0), Quat(tiny, -tiny, tiny, 0), Quat(0, 0, 0, 0), Quat(0, inf, quietNaN, 1)})
    {
        ScalarKernel::RotateShared(q, in, scalar);
#ifdef ARCSPAN_MATH_HAS_SSE2
        SSE2Kernel::RotateShared(q, in, packed);
#else
        MATH_CHECK(Batch::RotateVectors(q, in, packed));
#endif
        for (std::size_t i = 0; i < input.size(); ++i)
            MATH_CHECK(Same(scalar[i], packed[i]) && Same(scalar[i], q.rotate(input[i])));
    }
}
