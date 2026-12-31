#include "Arcspan/Math.h"
#include "SIMD/Scalar/Mat4Scalar.h"
#ifdef ARCSPAN_MATH_HAS_SSE2
#include "SIMD/SSE2/Mat4SSE2.h"
#endif
#include "TestSupport.h"

#include <array>
#include <limits>

using namespace Arcspan::Math;

static_assert(sizeof(Vec3) == 16 && alignof(Vec3) == 16);
static_assert(sizeof(Vec4) == 16 && alignof(Vec4) == 16);
static_assert(sizeof(Quat) == 16 && alignof(Quat) == 16);
static_assert(sizeof(Mat4) == 64 && alignof(Mat4) == 16);

namespace
{
    using ReferenceRows = std::array<std::array<double, 4>, 4>;

    ReferenceRows ReadRows(const Mat4& matrix)
    {
        constexpr Row4 indices[]{Row4::i0, Row4::i1, Row4::i2, Row4::i3};
        ReferenceRows result;
        for (std::size_t i = 0; i < result.size(); ++i)
        {
            const Vec4 row = matrix.get(indices[i]);
            result[i] = {row.x(), row.y(), row.z(), row.w()};
        }
        return result;
    }

    void CheckProduct(const Mat4& a, const Mat4& b, const Mat4& product)
    {
        const auto left = ReadRows(a), right = ReadRows(b), actual = ReadRows(product);
        constexpr double u = std::numeric_limits<float>::epsilon() / 2.0;
        // Each term passes through at most four float roundings, including its product.
        constexpr double gamma = (4 * u) / (1 - 4 * u);
        for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t j = 0; j < 4; ++j)
        {
            double expected = 0, magnitude = 0;
            for (std::size_t k = 0; k < 4; ++k)
            {
                const double term = left[i][k] * right[k][j];
                expected += term;
                magnitude += std::abs(term);
            }
            MATH_CHECK(std::abs(actual[i][j] - expected) <= gamma * magnitude);
        }
    }

    const Mat4 general(Vec4(-1.25f, 2, 0.625f, 4), Vec4(1.5f, -3, 2, -0.75f),
        Vec4(-2, 0.25f, 5, 0.5f), Vec4(1, 4, -0.75f, -2));

    const Mat4 other(Vec4(4, 3.5f, 2, 0.25f), Vec4(-1, 0, -0.375f, 2),
        Vec4(-4, 1.75f, 2, 1), Vec4(2, 6, 0.125f, 3));

    void CheckBackends(const Mat4& a, const Mat4& b)
    {
        const Mat4 scalar = Detail::Scalar::Mat4Kernel::Multiply(a, b);
        CheckProduct(a, b, scalar);
#ifdef ARCSPAN_MATH_HAS_SSE2
        const Mat4 sse = Detail::SSE2::Mat4Kernel::Multiply(a, b);
        CheckProduct(a, b, sse);
        MATH_CHECK(sse.isEqual(scalar, 0));
#endif
        CheckProduct(a, b, a * b);
    }
}

MATH_TEST(Mat4_Backends_DeterministicProducts)
{
    const Mat4 identity(Identity), zero;
    const Mat4 translate = Trans(2.5f, -7.0f, 0.5f);
    const Mat4 rotate = Rot(Rot3::XYZ, 0.2f, -0.45f, 0.75f);
    const Mat4 scale = Scale(2.0f, -1.5f, 0.25f);
    const Mat4 trs = Transform::Compose(Transform(Vec3(2, -3, 0.5f), Quat(Rot1::X, 0.5f), Vec3(2, 1, 3)),
        Transform(Vec3(-1, 2, 0.25f)));
    Mat4 perspective, orthographic;
    MATH_CHECK(TryPerspective({1.2f, 1.5f, 0.075f, 200.0f, DepthMode::ReverseZ}, perspective));
    MATH_CHECK(TryOrthographic({-2.5f, 8, -4, 2, -1.5f, 120, DepthMode::Standard}, orthographic));

    CheckBackends(identity, general);
    CheckBackends(general, identity);
    CheckBackends(zero, general);
    CheckBackends(general, zero);
    CheckBackends(rotate, translate);
    CheckBackends(translate, rotate);
    CheckBackends(scale, rotate);
    CheckBackends(scale * rotate, translate);
    CheckBackends(trs, perspective);
    CheckBackends(orthographic, general);
    CheckBackends(general, other);
    CheckBackends(other, general);
    MATH_CHECK((identity * general).isEqual(general, 0));
    MATH_CHECK((general * identity).isEqual(general, 0));
    MATH_CHECK((zero * general).isEqual(zero, 0));
    MATH_CHECK((general * zero).isEqual(zero, 0));
    MATH_CHECK(!(rotate * translate).isEqual(translate * rotate));
    MATH_CHECK(!(general * other).isEqual(other * general));
}

MATH_TEST(Mat4_Backends_InPlaceAndSelf)
{
    CheckBackends(general, general);
    Mat4 a = general, b = other;
    MATH_CHECK(&(a *= b) == &a);
    CheckProduct(general, other, a);
    MATH_CHECK(b.isEqual(other, 0));

    a = general;
    MATH_CHECK(&(a *= a) == &a);
    CheckProduct(general, general, a);
    MATH_CHECK(a.isEqual(general * general, 0));
}
