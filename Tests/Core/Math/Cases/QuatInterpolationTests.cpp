#include "Arcspan/Math/Quat.h"
#include "TestSupport.h"

#include <array>
#include <limits>
#include <numeric>
#include <random>

using namespace Arcspan::Math;

namespace
{
    constexpr float tolerance = 6e-6f;

    float Sample(std::mt19937& random)
    {
        return static_cast<float>(random() >> 8) / 16777216.0f;
    }

    std::array<double, 4> Components(const Quat& q)
    {
        return {q.x(), q.y(), q.z(), q.w()};
    }

    Quat ReferenceMidpoint(const Quat& start, const Quat& end)
    {
        const auto a = Components(start);
        const auto b = Components(end);
        const auto length = [](const auto& q)
        {
            return std::hypot(std::hypot(q[0], q[1]), std::hypot(q[2], q[3]));
        };
        const double dot = std::inner_product(a.begin(), a.end(), b.begin(), 0.0);
        const double sign = dot < 0.0 ? -1.0 : 1.0;
        const double aLength = length(a), bLength = length(b);
        // On a unit sphere, the normalized sum bisects the selected arc.
        std::array<double, 4> midpoint{};
        for (std::size_t i = 0; i < midpoint.size(); ++i)
            midpoint[i] = a[i] / aLength + sign * b[i] / bLength;
        const double midpointLength = length(midpoint);
        return Quat(static_cast<float>(midpoint[0] / midpointLength), static_cast<float>(midpoint[1] / midpointLength),
            static_cast<float>(midpoint[2] / midpointLength), static_cast<float>(midpoint[3] / midpointLength));
    }

    void CheckMidpoint(const Quat& start, const Quat& end)
    {
        const Quat expected = ReferenceMidpoint(start, end);
        for (const auto interpolate : {&Quat::Nlerp, &Quat::Slerp})
        {
            const Quat midpoint = interpolate(start, end, 0.5f);
            MATH_CHECK(midpoint.isNormalized(tolerance));
            MATH_CHECK(midpoint.isSameRotation(expected, tolerance));
        }
    }
}

MATH_TEST(Quat_InterpolationDegenerateInputs)
{
    const Quat a(Rot1::Z, 0.3f), close(Rot1::Z, 0.30001f);
    const Quat zero(0, 0, 0, 0);
    constexpr float inf = std::numeric_limits<float>::infinity();
    constexpr float quietNaN = std::numeric_limits<float>::quiet_NaN();
    for (const auto interpolate : {&Quat::Nlerp, &Quat::Slerp})
    {
        MATH_CHECK(interpolate(a, a, 0.5f).isSameRotation(a, tolerance));
        MATH_CHECK(interpolate(a * 2.0f, -a * 3.0f, 0.5f).isSameRotation(a, tolerance));
        MATH_CHECK(interpolate(a, close, 0.5f).isSameRotation(Quat(Rot1::Z, 0.300005f), 1e-7f));
        MATH_CHECK(interpolate(a, close, 0.5f).isNormalized(tolerance));
        MATH_CHECK(interpolate(a, close, -2.0f).isSameRotation(a, tolerance));
        MATH_CHECK(interpolate(a, close, 2.0f).isSameRotation(close, tolerance));
        MATH_CHECK(interpolate(a, close, inf).isSameRotation(a, tolerance));
        MATH_CHECK(interpolate(a, close, quietNaN).isSameRotation(a, tolerance));
        MATH_CHECK(interpolate(zero, Quat(inf, 0, 0, 1), 0.5f).isIdentity(0.0f));
        MATH_CHECK(interpolate(zero, a, 0.5f).isSameRotation(Quat(Rot1::Z, 0.15f), tolerance));
    }
}

MATH_TEST(Quat_InterpolationShortestArcAndHalfTurn)
{
    const Quat identity;
    const Quat longArc(Rot1::Y, 3.0f * MATH_PI2);
    const Vec3 forward(0, 0, 1);
    const Quat exactHalfTurn(0, 1, 0, 0);
    MATH_CHECK(identity.dot(longArc) < 0.0f);
    for (const auto interpolate : {&Quat::Nlerp, &Quat::Slerp})
    {
        MATH_CHECK(interpolate(identity, longArc, 0.0f).isIdentity(0.0f));
        MATH_CHECK(interpolate(identity, longArc, 1.0f).isSameRotation(longArc, tolerance));
        MATH_CHECK(interpolate(identity, longArc, 0.5f).toMatrix().isEqual(Rot(Rot1::Y, -MATH_PI4), tolerance));
        MATH_CHECK(interpolate(identity, exactHalfTurn, 0.5f).rotate(forward).isEqual(Vec3(1, 0, 0), tolerance));
        MATH_CHECK(interpolate(identity, -exactHalfTurn, 0.5f).rotate(forward).isEqual(Vec3(-1, 0, 0), tolerance));
        MATH_CHECK(interpolate(identity, exactHalfTurn, 1.0f).isSameRotation(exactHalfTurn, tolerance));
    }
}

MATH_TEST(Quat_SlerpConstantAngularProgression)
{
    const Quat end(Rot1::Y, MATH_PI2);
    const Vec3 forward(0, 0, 1);
    Vec3 previous = forward;
    for (int step = 0; step <= 4; ++step)
    {
        const float t = static_cast<float>(step) / 4.0f;
        const Quat q = Quat::Slerp(Quat(), end, t);
        const Vec3 current = q.rotate(forward);
        MATH_CHECK(q.isNormalized(tolerance));
        MATH_CHECK(q.toMatrix().isEqual(Rot(Rot1::Y, t * MATH_PI2), tolerance));
        if (step > 0)
            MATH_CHECK(std::abs(previous.getAngle(current) - MATH_PI2 / 4.0f) <= tolerance);
        previous = current;
    }
}

MATH_TEST(Quat_RandomizedInterpolation)
{
    std::mt19937 random(0x736c7270u);
    for (int sample = 0; sample < 10000; ++sample)
    {
        const float y = Sample(random), z = Sample(random);
        const float otherX = Sample(random), otherZ = Sample(random);
        const Vec3 axis(1.0f, y, z);
        const Vec3 otherAxis(otherX, -1.0f, otherZ);
        const float initialAngle = Sample(random) * MATH_2PI;
        // Keep angular distances outside the intentional near-angle NLERP fallback.
        const float turn = 0.1f + Sample(random) * 3.0f;
        const float t = Sample(random);
        const Quat start = Quat::FromAxisAngle(axis, initialAngle);
        const Quat end = start * Quat::FromAxisAngle(otherAxis, turn);
        const Quat supplied = sample % 2 == 0 ? end : -end;
        const Quat slerp = Quat::Slerp(start, supplied, t);
        const Quat nlerp = Quat::Nlerp(start, supplied, t);
        const Mat4 reference = Rot(Axis::AxisAngle, axis, initialAngle) * Rot(Axis::AxisAngle, otherAxis, turn * t);
        MATH_CHECK(slerp.isNormalized(tolerance));
        MATH_CHECK(nlerp.isNormalized(tolerance));
        MATH_CHECK(slerp.toMatrix().isEqual(reference, tolerance));
        MATH_CHECK(nlerp.isSameRotation(Quat::Nlerp(start, end, t), tolerance));
        MATH_CHECK(Quat::Nlerp(start, supplied, 0.5f).isSameRotation(Quat::Slerp(start, end, 0.5f), tolerance));
    }
}

MATH_TEST(Quat_InterpolationHemispherePrecision)
{
    CheckMidpoint(Quat(0, 0, 1, 3), Quat(0, -2, -3, 1));
    CheckMidpoint(Quat(0, 0, 1, 7), Quat(0, 1, -35, 5.00000048f));
}

MATH_TEST(Quat_RandomizedNearlyOrthogonalInterpolation)
{
    std::mt19937 random(0x68616c66u);
    constexpr float infinity = std::numeric_limits<float>::infinity();
    for (int sample = 0; sample < 10000; ++sample)
    {
        const auto component = [&random]() { return static_cast<float>(1u + (random() & 127u)); };
        const float x = component(), y = component(), z = component(), w = component();
        const Quat a(x, y, z, w);
        Quat b(-y, x, -w, z); // Exactly orthogonal before the ULP perturbation.
        const int side = sample % 3;
        if (side != 0)
            b.w(std::nextafter(b.w(), side == 1 ? infinity : -infinity));
        const double dot = static_cast<double>(w) * (b.w() - z);
        MATH_CHECK(side == 0 ? dot == 0.0 : (side == 1 ? dot > 0.0 : dot < 0.0));
        const float aScale = std::ldexp(1.0f, static_cast<int>(random() % 201u) - 100);
        const float bScale = std::ldexp(1.0f, static_cast<int>(random() % 201u) - 100);
        CheckMidpoint(a * aScale, b * bScale);
    }
}
