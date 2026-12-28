#include "Arcspan/Math/Quat.h"
#include "TestSupport.h"

#include <limits>
#include <random>

using namespace Arcspan::Math;

namespace
{
    constexpr float tolerance = 6e-6f;

    float Sample(std::mt19937& random)
    {
        return static_cast<float>(random() >> 8) / 16777216.0f;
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
