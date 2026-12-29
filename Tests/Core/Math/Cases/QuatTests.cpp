#include "Arcspan/Math/Quat.h"
#include "Arcspan/Math/Scale.h"
#include "Arcspan/Math/Trans.h"
#include "TestSupport.h"

#include <array>
#include <bit>
#include <limits>
#include <random>
#include <stdexcept>
#include <type_traits>
#include <utility>

using namespace Arcspan::Math;

static_assert(sizeof(Quat) == 16 && alignof(Quat) == 16);
static_assert(std::is_trivially_copyable_v<Quat> && std::is_standard_layout_v<Quat>);
static_assert(std::bit_cast<std::array<float, 4>>(Quat(1.0f, 2.0f, 3.0f, 4.0f)) ==
    std::array{1.0f, 2.0f, 3.0f, 4.0f});

namespace
{
    constexpr float tolerance = 6e-6f;
    constexpr float tiny = std::numeric_limits<float>::denorm_min();
    constexpr float huge = std::numeric_limits<float>::max();
    constexpr float inf = std::numeric_limits<float>::infinity();
    constexpr float quietNaN = std::numeric_limits<float>::quiet_NaN();

    bool Near(float actual, float expected, float absolute = tolerance, float relative = tolerance)
    {
        return std::isfinite(actual) && std::abs(actual - expected) <= absolute + relative * std::abs(expected);
    }

    float Sample(std::mt19937& random)
    {
        return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f;
    }

    Vec3 RandomVector(std::mt19937& random)
    {
        const float x = Sample(random), y = Sample(random), z = Sample(random);
        return Vec3(x, y, z);
    }

    Quat RandomQuat(std::mt19937& random)
    {
        const float x = Sample(random), y = Sample(random), z = Sample(random), w = Sample(random);
        return Quat(x, y, z, 1.25f + w);
    }

    void CheckMatrixRoundTrip(const Mat4& matrix, const Quat& expected)
    {
        Quat recovered;
        MATH_CHECK(Quat::tryFromMatrix(matrix, recovered));
        MATH_CHECK(recovered.isNormalized(tolerance));
        MATH_CHECK(recovered.isSameRotation(expected, tolerance));
        MATH_CHECK(recovered.toMatrix().isEqual(matrix, tolerance));
    }
}

MATH_TEST(Quat_LayoutAndComponents)
{
    constexpr Quat identity;
    static_assert(identity.x() == 0.0f && identity.y() == 0.0f && identity.z() == 0.0f && identity.w() == 1.0f);
    MATH_CHECK(Quat(Identity).isEqual(identity, 0.0f));
    Quat q(Vec3(1.0f, 2.0f, 3.0f), 4.0f);
    MATH_CHECK(q.isEqual(Quat(1.0f, 2.0f, 3.0f, 4.0f), 0.0f));
    q.x(5.0f); q.y(6.0f); q.z(7.0f); q.w(8.0f);
    const Quat copy(q);
    MATH_CHECK(copy.isEqual(Quat(5.0f, 6.0f, 7.0f, 8.0f), 0.0f));
    q.set(1.0f, -2.0f, 3.0f, -4.0f);
    Quat moved(std::move(q));
    q = copy;
    MATH_CHECK(moved.isEqual(Quat(1.0f, -2.0f, 3.0f, -4.0f), 0.0f));
    moved = std::move(q);
    MATH_CHECK(moved.isEqual(copy, 0.0f));
}

MATH_TEST(Quat_ArithmeticAndComposition)
{
    const Quat a(1.0f, 2.0f, 3.0f, 4.0f), b(-2.0f, 1.0f, 4.0f, 3.0f);
    MATH_CHECK((a + b).isEqual(Quat(-1.0f, 3.0f, 7.0f, 7.0f), 0.0f));
    MATH_CHECK((a - b).isEqual(Quat(3.0f, 1.0f, -1.0f, 1.0f), 0.0f));
    MATH_CHECK((-a).isEqual(Quat(-1.0f, -2.0f, -3.0f, -4.0f), 0.0f));
    MATH_CHECK((2.0f * a).isEqual(a * 2.0f, 0.0f));
    MATH_CHECK(a.dot(b) == 24.0f);
    MATH_CHECK(a.lenSqr() == 30.0f);
    MATH_CHECK(Near(a.len(), std::sqrt(30.0f)));
    MATH_CHECK((a * b).isEqual(Quat(-10.0f, 20.0f, 20.0f, 0.0f), 0.0f));
    Quat self = a;
    MATH_CHECK(&(self *= self) == &self);
    MATH_CHECK(self.isEqual(a * a, 0.0f));
    MATH_CHECK((self *= 2.0f).isEqual((a * a) * 2.0f, 0.0f));

    const Quat x(Rot1::X, MATH_PI2), y(Rot1::Y, MATH_PI2);
    const Vec3 axis(0.0f, 1.0f, 0.0f);
    MATH_CHECK((x * y).rotate(axis).isEqual(Vec3(1.0f, 0.0f, 0.0f), tolerance));
    MATH_CHECK(!(y * x).rotate(axis).isEqual((x * y).rotate(axis), tolerance));
    MATH_CHECK((x * y).toMatrix().isEqual(x.toMatrix() * y.toMatrix(), tolerance));
}

MATH_TEST(Quat_NormalizationAndEquivalence)
{
    const Quat q(1.0f, 1.0f, 1.0f, 1.0f);
    for (float scale : {tiny, 1.0f, huge})
    {
        Quat scaled = q * scale;
        MATH_CHECK(scaled.getNorm().isEqual(Quat(0.5f, 0.5f, 0.5f, 0.5f), tolerance));
        MATH_CHECK(&scaled.norm() == &scaled);
        MATH_CHECK(scaled.isNormalized(tolerance));
    }
    const Quat zero(0.0f, 0.0f, 0.0f, 0.0f);
    const Quat invalid(inf, quietNaN, 0.0f, 1.0f);
    MATH_CHECK(zero.getNorm().isIdentity());
    MATH_CHECK(invalid.getNorm().isIdentity());
    MATH_CHECK(!zero.isIdentity() && !invalid.isNormalized());
    MATH_CHECK(!invalid.isNormalized(inf));
    MATH_CHECK(!q.isEqual(-q));
    MATH_CHECK(q.isSameRotation(-q, 0.0f));
    MATH_CHECK(q.isSameRotation(q * 2.0f, tolerance));
    MATH_CHECK(!q.isSameRotation(q.conjugate()));
    MATH_CHECK(!zero.isSameRotation(Quat()));
    MATH_CHECK((-Quat()).isIdentity(0.0f));
}

MATH_TEST(Quat_CheckedAndUncheckedInverse)
{
    const Quat value(1.0f, 2.0f, 3.0f, 4.0f);
    MATH_CHECK(value.conjugate().isEqual(Quat(-1.0f, -2.0f, -3.0f, 4.0f), 0.0f));
    const Quat inverse = value.getInv();
    MATH_CHECK(inverse.isEqual(Quat(-1.0f / 30.0f, -2.0f / 30.0f, -3.0f / 30.0f, 4.0f / 30.0f), tolerance));
    MATH_CHECK((value * inverse).isEqual(Quat(), tolerance));
    MATH_CHECK((inverse * value).isEqual(Quat(), tolerance));
    Quat alias = value;
    MATH_CHECK(alias.tryInverse(alias));
    MATH_CHECK(alias.isEqual(inverse, 0.0f));
    MATH_CHECK(alias.inv().isEqual(value, tolerance));
    for (const Quat& invalid : {Quat(0, 0, 0, 0), Quat(0, 0, 0, tiny), Quat(0, 0, inf, 1), Quat(quietNaN, 0, 0, 1)})
    {
        Quat output = value;
        MATH_CHECK(!invalid.tryInverse(output));
        MATH_CHECK(output.isEqual(value, 0.0f));
        bool threw = false;
        try { static_cast<void>(invalid.getInv()); }
        catch (const std::domain_error&) { threw = true; }
        MATH_CHECK(threw);
    }
    Quat zero(0, 0, 0, 0);
    MATH_CHECK(!zero.tryInverse(zero));
    MATH_CHECK(zero.isEqual(Quat(0, 0, 0, 0), 0.0f));
    bool threw = false;
    try { zero.inv(); }
    catch (const std::domain_error&) { threw = true; }
    MATH_CHECK(threw && zero.isEqual(Quat(0, 0, 0, 0), 0.0f));
    const Quat large(0, 0, 0, huge);
    MATH_CHECK((large * large.getInv()).isEqual(Quat(), tolerance));
}

MATH_TEST(Quat_AxisAndEulerRotations)
{
    const Vec3 x(1.0f, 0.0f, 0.0f), y(0.0f, 1.0f, 0.0f), z(0.0f, 0.0f, 1.0f);
    MATH_CHECK(Quat(Rot1::X, MATH_PI2).rotate(y).isEqual(z, tolerance));
    MATH_CHECK(Quat(Rot1::Y, MATH_PI2).rotate(z).isEqual(x, tolerance));
    MATH_CHECK(Quat(Rot1::Z, MATH_PI2).rotate(x).isEqual(y, tolerance));
    const Vec3 axis(2.0f, -3.0f, 5.0f);
    for (float angle : {-MATH_PI2, MATH_2PI + 0.7f})
    {
        const Quat q = Quat::FromAxisAngle(axis, angle);
        MATH_CHECK(q.toMatrix().isEqual(Rot(Axis::AxisAngle, axis, angle), tolerance));
        MATH_CHECK(q.toRot().isRotation(tolerance));
    }
    for (Rot3 order : {Rot3::XYZ, Rot3::XZY, Rot3::YXZ, Rot3::YZX, Rot3::ZXY, Rot3::ZYX})
    {
        const Quat q(order, 0.4f, -0.7f, 1.2f);
        MATH_CHECK(q.toMatrix().isEqual(Rot(order, 0.4f, -0.7f, 1.2f), tolerance));
    }
    MATH_CHECK(Quat::FromAxisAngle(Vec3(tiny, 0.0f, 0.0f), MATH_PI2).rotate(y).isEqual(z, tolerance));
    MATH_CHECK(Quat::FromAxisAngle(Vec3(0.0f, huge, 0.0f), MATH_PI2).rotate(z).isEqual(x, tolerance));
    MATH_CHECK(Quat::FromAxisAngle(Vec3(), 1.0f).isIdentity(0.0f));
    MATH_CHECK(Quat::FromAxisAngle(Vec3(inf, 0.0f, 0.0f), 1.0f).isIdentity(0.0f));
    MATH_CHECK(Quat::FromAxisAngle(x, inf).isIdentity(0.0f));
    MATH_CHECK(Quat(Rot3::ZYX, 1.0f, quietNaN, 0.5f).isIdentity(0.0f));
}

MATH_TEST(Quat_MatrixRoundTrips)
{
    CheckMatrixRoundTrip(Mat4(Identity), Quat());
    for (Rot1 axis : {Rot1::X, Rot1::Y, Rot1::Z})
    {
        CheckMatrixRoundTrip(Rot(axis, MATH_PI), Quat(axis, MATH_PI));
        CheckMatrixRoundTrip(Rot(axis, MATH_PI - 1e-5f), Quat(axis, MATH_PI - 1e-5f));
        CheckMatrixRoundTrip(Rot(axis, 0.3f), Quat(axis, 0.3f));
    }
    const Vec3 axis(3.0f, -4.0f, 5.0f);
    const Quat q = Quat::FromAxisAngle(axis, MATH_PI);
    CheckMatrixRoundTrip(Rot(Axis::AxisAngle, axis, MATH_PI), q);
    MATH_CHECK((-q).toMatrix().isEqual(q.toMatrix(), 0.0f));
    MATH_CHECK((q * 7.0f).toMatrix().isEqual(q.toMatrix(), tolerance));
    MATH_CHECK(Quat(0, 0, 0, 0).toMatrix().isIdentity(0.0f));
    MATH_CHECK(Quat(inf, 0, 0, 0).rotate(axis).isEqual(axis, 0.0f));
    MATH_CHECK(q.toMatrix().get(Row4::i3).isEqual(Vec4(0, 0, 0, 1), 0.0f));
}

MATH_TEST(Quat_InvalidMatrixRejection)
{
    Mat4 shear(Identity), perspective(Identity), homogeneous(Identity), invalid(Identity);
    shear.m1(0.1f);
    perspective.m3(0.1f);
    homogeneous.m15(0.5f);
    invalid.m5(quietNaN);
    const Quat sentinel(1, 2, 3, 4);
    for (const Mat4& matrix : {Mat4(Scale(2, 1, 1)), Mat4(Scale(-1, 1, 1)),
        Mat4(Trans(1, 2, 3)), shear, perspective, homogeneous, invalid})
    {
        Quat output = sentinel;
        MATH_CHECK(!Quat::tryFromMatrix(matrix, output));
        MATH_CHECK(output.isEqual(sentinel, 0.0f));
    }
}

MATH_TEST(Quat_RandomizedArithmetic)
{
    std::mt19937 random(0x616c6765u);
    for (int sample = 0; sample < 10000; ++sample)
    {
        const Quat a = RandomQuat(random), b = RandomQuat(random), c = RandomQuat(random);
        const float scale = std::ldexp(1.0f, sample % 201 - 100);
        const Quat scaled = a * scale;
        MATH_CHECK(scaled.getNorm().isNormalized(tolerance));
        Quat inverse;
        MATH_CHECK(scaled.tryInverse(inverse));
        MATH_CHECK((scaled * inverse).isEqual(Quat(), tolerance));
        MATH_CHECK((inverse * scaled).isEqual(Quat(), tolerance));
        MATH_CHECK(((a * b) * c).isEqual(a * (b * c), 2e-5f));
    }
}

MATH_TEST(Quat_RandomizedRotations)
{
    std::mt19937 random(0x726f7471u);
    for (int sample = 0; sample < 10000; ++sample)
    {
        const Vec3 axis = RandomVector(random), vector = RandomVector(random), secondAxis = RandomVector(random);
        const float angle = Sample(random) * MATH_2PI, secondAngle = Sample(random) * MATH_2PI;
        const Quat a = Quat::FromAxisAngle(axis, angle), b = Quat::FromAxisAngle(secondAxis, secondAngle);
        const Rot reference(Axis::AxisAngle, axis, angle);
        const Rot secondReference(Axis::AxisAngle, secondAxis, secondAngle);
        const Mat4 matrix = a.toMatrix();
        const Vec3 rotated = a.rotate(vector);
        MATH_CHECK(matrix.isEqual(reference, tolerance));
        MATH_CHECK(rotated.isEqual(Vec3(Vec4(vector, 0.0f) * reference), tolerance));
        MATH_CHECK(Near(rotated.dot(rotated), vector.dot(vector)));
        MATH_CHECK((a * b).toMatrix().isEqual(reference * secondReference, tolerance));
        MATH_CHECK((a * b).rotate(vector).isEqual(b.rotate(rotated), tolerance));
        MATH_CHECK(a.getInv().rotate(rotated).isEqual(vector, tolerance));
        MATH_CHECK((-a).toMatrix().isEqual(matrix, 0.0f));
        MATH_CHECK(matrix.isRotation(tolerance) && Near(matrix.det(), 1.0f));
        CheckMatrixRoundTrip(reference, a);
    }
}

MATH_TEST(Quat_VectorRotationExtremeMagnitudes)
{
    const Quat halfTurn(2, 3, 0, 0);
    MATH_CHECK(halfTurn.rotate(Vec3(0, 0, huge)).isEqual(Vec3(0, 0, -huge), 0.0f));
    MATH_CHECK(Quat(0.1f, 0.2f, 0, 0).rotate(Vec3(0, 0, huge)).isEqual(Vec3(0, 0, -huge), 0.0f));
    MATH_CHECK(halfTurn.rotate(Vec3(0, 0, tiny)).isEqual(Vec3(0, 0, -tiny), 0.0f));
    MATH_CHECK(Quat(1, 0, 0, 1).rotate(Vec3(0, huge, 0)).isEqual(Vec3(0, 0, huge), 0.0f));
    MATH_CHECK(Quat(huge, huge * 0.5f, 0, 0).rotate(Vec3(0, 0, huge)).isEqual(Vec3(0, 0, -huge), 0.0f));
    MATH_CHECK(Quat(tiny, tiny, 0, 0).rotate(Vec3(0, 0, tiny)).isEqual(Vec3(0, 0, -tiny), 0.0f));
    MATH_CHECK(Quat(0, 0, inf, 1).rotate(Vec3(0, 0, huge)).isEqual(Vec3(0, 0, huge), 0.0f));
    MATH_CHECK(Quat(0, 0, 0, 0).rotate(Vec3(0, 0, huge)).isEqual(Vec3(0, 0, huge), 0.0f));
    MATH_CHECK(Quat(0, 0, 0, 2).rotate(Vec3(0, 0, huge)).isEqual(Vec3(0, 0, huge), 0.0f));

    const Quat rotation(0, 0, 1, 2); // cos = 3/5 and sin = 4/5.
    for (const float length : {huge, 1e-35f})
    {
        const Vec3 rotated = rotation.rotate(Vec3(length, 0, 0));
        MATH_CHECK(Near(rotated.x(), 0.6f * length, 0.0f, tolerance));
        MATH_CHECK(Near(rotated.y(), 0.8f * length, 0.0f, tolerance));
        const double magnitude = std::hypot(static_cast<double>(rotated.x()), static_cast<double>(rotated.y()));
        MATH_CHECK(std::abs(magnitude - length) <= tolerance * static_cast<double>(length));
    }

    const Vec3 overflow = rotation.rotate(Vec3(huge, -huge, 0));
    MATH_CHECK(std::isinf(overflow.x()) && overflow.x() > 0.0f);
    MATH_CHECK(Near(overflow.y(), 0.2f * huge, 0.0f, tolerance));
}
