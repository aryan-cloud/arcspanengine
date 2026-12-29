#include "Arcspan/Math/Vec2.h"
#include "TestSupport.h"

#include <array>
#include <bit>
#include <limits>
#include <random>
#include <type_traits>
#include <utility>

using namespace Arcspan::Math;

static_assert(sizeof(Vec2) == 8 && alignof(Vec2) == alignof(float));
static_assert(std::is_trivially_copyable_v<Vec2> && std::is_standard_layout_v<Vec2>);
static_assert(std::bit_cast<std::array<float, 2>>(Vec2(1.0f, 2.0f)) == std::array{1.0f, 2.0f});

namespace
{
    constexpr float tolerance = 2e-6f;

    float Sample(std::mt19937& random)
    {
        return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f;
    }
}

MATH_TEST(Vec2_ConstructionAndAccess)
{
    Vec2 v;
    MATH_CHECK(v.isZero(0.0f));
    v[x] = 2.0f;
    v[y] = -3.0f;
    const Vec2 copy(v);
    MATH_CHECK(copy[x] == 2.0f && copy[y] == -3.0f);
    v.x(4.0f);
    v.y(5.0f);
    MATH_CHECK(v.x() == 4.0f && v.y() == 5.0f);
    v.set(6.0f, 7.0f);
    const Vec2 moved(std::move(v));
    MATH_CHECK(moved.isEqual(Vec2(6.0f, 7.0f), 0.0f));
    v = copy;
    Vec2 assigned;
    assigned = std::move(v);
    MATH_CHECK(assigned.isEqual(copy, 0.0f));
}

MATH_TEST(Vec2_ArithmeticAndGeometry)
{
    const Vec2 a(3.0f, 4.0f), b(2.0f, -1.0f);
    MATH_CHECK((+a).isEqual(a, 0.0f));
    MATH_CHECK((-a).isEqual(Vec2(-3.0f, -4.0f), 0.0f));
    MATH_CHECK((a + b).isEqual(Vec2(5.0f, 3.0f), 0.0f));
    MATH_CHECK((a - b).isEqual(Vec2(1.0f, 5.0f), 0.0f));
    MATH_CHECK((2.0f * a).isEqual(a * 2.0f, 0.0f));
    Vec2 composed = a;
    MATH_CHECK(&(composed += b) == &composed);
    MATH_CHECK(&(composed -= b) == &composed);
    MATH_CHECK(&(composed *= 2.0f) == &composed);
    MATH_CHECK(composed.isEqual(Vec2(6.0f, 8.0f), 0.0f));
    MATH_CHECK(a.dot(b) == 2.0f);
    MATH_CHECK(a.cross(b) == -11.0f);
    MATH_CHECK(a.len() == 5.0f && a.lenSqr() == 25.0f);
    MATH_CHECK(a.distanceSqr(b) == 26.0f);
    MATH_CHECK(std::abs(a.distance(b) - std::sqrt(26.0f)) <= tolerance);
    MATH_CHECK(Vec2(0.0005f, -0.0005f).isZero());
    MATH_CHECK(!Vec2(0.0005f, 0.0f).isZero(0.0f));
    MATH_CHECK(a.isEqual(Vec2(3.0005f, 4.0f)));
}

MATH_TEST(Vec2_NormalizationAndAngles)
{
    constexpr float tiny = std::numeric_limits<float>::denorm_min();
    constexpr float huge = std::numeric_limits<float>::max();
    constexpr float inf = std::numeric_limits<float>::infinity();
    constexpr float quietNaN = std::numeric_limits<float>::quiet_NaN();
    const Vec2 unitX(1.0f, 0.0f);
    const Vec2 unitY(0.0f, 1.0f);
    for (float scale : {tiny, 1.0f, huge})
    {
        Vec2 vector(scale, scale);
        const Vec2 normalized = vector.getNorm();
        MATH_CHECK(normalized.isEqual(Vec2(MATH_INV_SQRT_2, MATH_INV_SQRT_2), tolerance));
        MATH_CHECK(&vector.norm() == &vector);
        MATH_CHECK(vector.isEqual(normalized, 0.0f));
    }
    MATH_CHECK(Vec2().getNorm().isZero(0.0f));
    MATH_CHECK(Vec2(inf, 1.0f).getNorm().isZero(0.0f));
    MATH_CHECK(Vec2(1.0f, quietNaN).getNorm().isZero(0.0f));
    MATH_CHECK(Vec2(tiny, tiny).len() > 0.0f);
    MATH_CHECK(Vec2(huge, 0.0f).len() == huge);
    MATH_CHECK(Vec2(huge, 0.0f).distance(unitY) == huge);
    MATH_CHECK(std::isinf(Vec2(huge, huge).len()));
    MATH_CHECK(std::abs(unitX.getAngle(unitY) - MATH_PI2) <= tolerance);
    MATH_CHECK(std::abs(unitX.getAngle(-unitX) - MATH_PI) <= tolerance);
    MATH_CHECK(std::abs(unitX.getAngle(Vec2(1.0f, 1e-7f)) - 1e-7f) <= 1e-10f);
    MATH_CHECK(std::abs(Vec2(huge, 0.0f).getAngle(Vec2(0.0f, tiny)) - MATH_PI2) <= tolerance);
    MATH_CHECK(unitX.getAngle(Vec2()) == 0.0f);
    MATH_CHECK(unitX.getAngle(Vec2(inf, 0.0f)) == 0.0f);
}

MATH_TEST(Vec2_Interpolation)
{
    constexpr float huge = std::numeric_limits<float>::max();
    const Vec2 start(huge, 2.0f), end(-huge, 6.0f);
    MATH_CHECK(Vec2::Lerp(start, end, 0.0f).isEqual(start, 0.0f));
    MATH_CHECK(Vec2::Lerp(start, end, 1.0f).isEqual(end, 0.0f));
    MATH_CHECK(Vec2::Lerp(start, end, 0.5f).isEqual(Vec2(0.0f, 4.0f), 0.0f));
    MATH_CHECK(Vec2::Lerp(Vec2(), Vec2(1.0f, 2.0f), 2.0f).isEqual(Vec2(2.0f, 4.0f), 0.0f));
}

MATH_TEST(Vec2_RandomizedProperties)
{
    std::mt19937 random(0x76656332u);
    for (int sample = 0; sample < 10000; ++sample)
    {
        const float ax = Sample(random), ay = Sample(random), bx = Sample(random), by = Sample(random);
        const Vec2 a(ax, ay), b(bx, by);
        MATH_CHECK(a.dot(b) == b.dot(a));
        MATH_CHECK(a.cross(b) == -b.cross(a));
        MATH_CHECK(a.distance(b) == b.distance(a));
        const Vec2 normal = a.getNorm();
        MATH_CHECK(std::abs(normal.len() - 1.0f) <= tolerance);
        MATH_CHECK(std::abs(a.cross(normal)) <= tolerance);
    }
}
