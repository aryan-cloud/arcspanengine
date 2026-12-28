#include "TestSupport.h"
#include "Arcspan/Math.h"

#include <algorithm>
#include <limits>
#include <random>
#include <stdexcept>

using namespace Arcspan::Math;

static_assert(sizeof(Vec3) == 16 && alignof(Vec3) == 16);
static_assert(sizeof(Vec4) == 16 && alignof(Vec4) == 16);
static_assert(sizeof(Mat3) == 64 && alignof(Mat3) == 16);
static_assert(sizeof(Mat4) == 64 && alignof(Mat4) == 16);
static_assert(sizeof(Rot) == 64 && alignof(Rot) == 16);
static_assert(sizeof(Scale) == 64 && alignof(Scale) == 16);
static_assert(sizeof(Trans) == 64 && alignof(Trans) == 16);
static_assert(sizeof(Vec3Proxy) == 12 && alignof(Vec3Proxy) == 4);
static_assert(sizeof(Vec4Proxy) == 16 && alignof(Vec4Proxy) == 4);
static_assert(sizeof(Mat4Proxy) == 1 && alignof(Mat4Proxy) == 1);
static_assert(sizeof(Vec3App) == 1 && alignof(Vec3App) == 1);
static_assert(sizeof(Trig) == 1 && alignof(Trig) == 1);
static_assert(sizeof(Util) == 1 && alignof(Util) == 1);

namespace
{
    constexpr float infinity = std::numeric_limits<float>::infinity();
    constexpr float tiny = std::numeric_limits<float>::denorm_min();
    constexpr float huge = std::numeric_limits<float>::max();
    constexpr float quietNaN = std::numeric_limits<float>::quiet_NaN();
    constexpr int sampleCount = 10000;

    bool Near(float actual, float expected, float absolute = 2e-6f, float relative = 2e-6f)
    {
        return std::isfinite(actual) && std::isfinite(expected) &&
            std::abs(actual - expected) <= absolute + relative * std::max(std::abs(actual), std::abs(expected));
    }

    Mat3 Diagonal3(float x, float y, float z)
    {
        return Mat3(Vec3(x, 0, 0), Vec3(0, y, 0), Vec3(0, 0, z));
    }

    template<class Matrix>
    void CheckInverse(const Matrix& matrix, float epsilon = 5e-6f)
    {
        Matrix inverse;
        MATH_CHECK(matrix.tryInverse(inverse));
        MATH_CHECK((matrix * inverse).isIdentity(epsilon));
        MATH_CHECK((inverse * matrix).isIdentity(epsilon));
        MATH_CHECK(matrix.getInv().isEqual(inverse, 0.0f));

        Matrix inPlace = matrix;
        MATH_CHECK(inPlace.tryInverse(inPlace));
        MATH_CHECK(inPlace.isEqual(inverse, 0.0f));
        inPlace = matrix;
        MATH_CHECK(&inPlace.inv() == &inPlace);
        MATH_CHECK(inPlace.isEqual(inverse, 0.0f));
    }

    template<class Matrix>
    void CheckInverseFailure(const Matrix& matrix)
    {
        Matrix output(Identity);
        output.m0(7.0f);
        const Matrix original = output;
        MATH_CHECK(!matrix.tryInverse(output));
        MATH_CHECK(output.isEqual(original, 0.0f));

        bool threw = false;
        try { static_cast<void>(matrix.getInv()); }
        catch (const std::domain_error&) { threw = true; }
        MATH_CHECK(threw);
    }

    template<class Matrix>
    void CheckInPlaceFailure(Matrix matrix)
    {
        const Matrix original = matrix;
        MATH_CHECK(!matrix.tryInverse(matrix));
        MATH_CHECK(matrix.isEqual(original, 0.0f));
        bool threw = false;
        try { matrix.inv(); }
        catch (const std::domain_error&) { threw = true; }
        MATH_CHECK(threw);
        MATH_CHECK(matrix.isEqual(original, 0.0f));
    }

    void CheckOrientation(const Vec3& forward, const Vec3& up)
    {
        const Rot local(Orient::LocalToWorld, forward, up);
        const Rot world(Orient::WorldToLocal, forward, up);
        constexpr float tolerance = 5e-6f;
        MATH_CHECK(local.isRotation(tolerance));
        MATH_CHECK(world.isRotation(tolerance));
        MATH_CHECK(Near(local.det(), 1.0f));
        MATH_CHECK(Near(world.det(), 1.0f));
        for (const Rot* orientation : {&local, &world})
        {
            const Vec3 xAxis(orientation->get(Row4::i0));
            const Vec3 yAxis(orientation->get(Row4::i1));
            const Vec3 zAxis(orientation->get(Row4::i2));
            MATH_CHECK(Near(xAxis.dot(xAxis), 1.0f, tolerance, 0.0f));
            MATH_CHECK(Near(yAxis.dot(yAxis), 1.0f, tolerance, 0.0f));
            MATH_CHECK(Near(zAxis.dot(zAxis), 1.0f, tolerance, 0.0f));
            MATH_CHECK(Near(xAxis.dot(yAxis), 0.0f, tolerance, 0.0f));
            MATH_CHECK(Near(yAxis.dot(zAxis), 0.0f, tolerance, 0.0f));
            MATH_CHECK(Near(zAxis.dot(xAxis), 0.0f, tolerance, 0.0f));
        }
        MATH_CHECK(Vec3(local.get(Row4::i2)).isEqual(forward.getNorm(), tolerance));
        MATH_CHECK(local.getT().isEqual(world, 0.0f));
        MATH_CHECK((local * world).isIdentity(tolerance));
        MATH_CHECK((world * local).isIdentity(tolerance));
        const Vec4 point(1.0f, -2.0f, 3.0f, 1.0f);
        MATH_CHECK(((point * local) * world).isEqual(point, tolerance));
        Rot setter;
        setter.set(Orient::LocalToWorld, forward, up);
        MATH_CHECK(setter.isEqual(local, 0.0f));
        setter.set(Orient::WorldToLocal, forward, up);
        MATH_CHECK(setter.isEqual(world, 0.0f));
    }

    float Sample(std::mt19937& random)
    {
        // A fixed integer-to-float mapping also makes the samples portable.
        return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f;
    }

    Vec3 RandomVector(std::mt19937& random)
    {
        const float x = Sample(random);
        const float y = Sample(random);
        const float z = Sample(random);
        return Vec3(x, y, z);
    }
}

MATH_TEST(Numerical_RotationMatrixConversion)
{
    const Rot a(Rot1::X, 0.5f);
    const Rot b(Rot1::Y, 0.3f);
    const Mat4 expected = a * b;
    const Rot result = a * b;
    MATH_CHECK(result.isEqual(expected, 0.0f));
    MATH_CHECK(result.isRotation(5e-6f));
    const Vec4 vector(1, 2, 3, 0);
    MATH_CHECK((vector * result).isEqual((vector * a) * b, 5e-6f));
    const Mat4 translated = result * Trans(1, 2, 3);
    const Rot copy(translated);
    MATH_CHECK(copy.isEqual(translated, 0.0f));
    MATH_CHECK(!copy.isRotation());
}

MATH_TEST(Numerical_OrientationDegeneracy)
{
    const Vec3 forward(0, 1, 1);
    CheckOrientation(forward, Vec3(0, 1, 0));
    CheckOrientation(forward, Vec3());
    CheckOrientation(forward, forward);
    CheckOrientation(forward, -forward);
    CheckOrientation(forward, Vec3(1e-7f, 1, 1));
    CheckOrientation(forward, Vec3(infinity, 0, 0));
    CheckOrientation(Vec3(0, tiny, tiny), Vec3(0, huge, 0));
    const Rot fallback(Orient::LocalToWorld, forward, Vec3());
    MATH_CHECK(Vec3(fallback.get(Row4::i0)).isEqual(Vec3(1, 0, 0).cross(forward.getNorm()).getNorm(), 2e-6f));
    for (const auto mode : {Orient::LocalToWorld, Orient::WorldToLocal})
    {
        MATH_CHECK(Rot(mode, Vec3(), forward).isIdentity(0.0f));
        Rot setter(Rot1::Z, 0.4f);
        setter.set(mode, Vec3(quietNaN, 0, 1), forward);
        MATH_CHECK(setter.isIdentity(0.0f));
    }
}

MATH_TEST(Numerical_Mat3Inversion)
{
    CheckInverse(Mat3(Identity));
    CheckInverse(Mat3(Rot(Rot1::Y, 0.6f)));
    CheckInverse(Diagonal3(0.01f, 0.01f, 0.01f));
    CheckInverse(Diagonal3(1e30f, -2e-30f, 8.0f));
    CheckInverse(Diagonal3(-3, 4, 2) * Mat3(Rot(Rot1::Z, 0.4f)));
    const Mat3 singular = Diagonal3(0, 1, 1);
    const Mat3 nearlySingular(Vec3(1, 1, 0), Vec3(1, std::nextafter(1.0f, 2.0f), 0), Vec3(0, 0, 1));
    CheckInverseFailure(singular);
    CheckInverseFailure(nearlySingular);
    CheckInPlaceFailure(nearlySingular);
    CheckInverseFailure(Diagonal3(tiny, 1, 1));
    CheckInverseFailure(Diagonal3(quietNaN, 1, 1));
}

MATH_TEST(Numerical_Mat4Inversion)
{
    CheckInverse(Mat4(Identity));
    CheckInverse(Mat4(Trans(2, -3, 4)));
    CheckInverse(Mat4(Trans(1e30f, 0, 0)));
    CheckInverse(Mat4(Rot(Rot3::YZX, 0.4f, 0.6f, 0.8f)));
    const Mat4 small = Scale(0.01f, 0.01f, 0.01f);
    CheckInverse(small);
    MATH_CHECK(Near(small.getInv().m0(), 100.0f));
    CheckInverse(Mat4(Scale(1e30f, -2e-30f, 8)));
    CheckInverse(Scale(2, -3, 0.5f) * Rot(Rot1::Z, 0.4f) * Trans(2, -1, 0.5f));
    const Mat4 singular = Scale(1, 0, 1);
    Mat4 nearlySingular(Identity);
    nearlySingular.set(Row4::i0, Vec4(1, 1, 0, 0));
    nearlySingular.set(Row4::i1, Vec4(1, std::nextafter(1.0f, 2.0f), 0, 0));
    CheckInverseFailure(singular);
    CheckInverseFailure(nearlySingular);
    CheckInPlaceFailure(singular);
    CheckInverseFailure(Mat4(Scale(tiny, 1, 1)));
    CheckInverseFailure(Mat4(Trans(infinity, 0, 0)));
}

MATH_TEST(Numerical_VectorNormalization)
{
    for (const Vec3 input : {Vec3(tiny, tiny, 0), Vec3(huge, huge, 0), Vec3(2, 2, 0)})
    {
        Vec3 inPlace = input;
        const Vec3 normal = input.getNorm();
        MATH_CHECK(Near(normal.x(), MATH_INV_SQRT_2));
        MATH_CHECK(Near(static_cast<float>(normal.len()), 1.0f));
        MATH_CHECK(inPlace.norm().isEqual(normal, 0.0f));
    }
    for (const Vec4 input : {Vec4(tiny, tiny, tiny, tiny), Vec4(huge, huge, huge, huge), Vec4(2, 2, 2, 2)})
    {
        Vec4 inPlace = input;
        const Vec4 normal = input.getNorm();
        MATH_CHECK(normal.isEqual(Vec4(0.5f, 0.5f, 0.5f, 0.5f), 2e-6f));
        MATH_CHECK(Near(normal.len(), 1.0f));
        MATH_CHECK(inPlace.norm().isEqual(normal, 0.0f));
    }
    MATH_CHECK(Vec3().getNorm().isZero(0.0f));
    MATH_CHECK(Vec4().getNorm().isZero(0.0f));
    MATH_CHECK(Vec3(infinity, 1, 2).norm().isZero(0.0f));
    MATH_CHECK(Vec4(1, 2, quietNaN, 4).norm().isZero(0.0f));
}

MATH_TEST(Numerical_VectorAngles)
{
    const Vec3 axis(1, 0, 0);
    MATH_CHECK(axis.getAngle(Vec3(huge, 0, 0)) == 0.0f);
    MATH_CHECK(Near(axis.getAngle(Vec3(-huge, 0, 0)), MATH_PI));
    MATH_CHECK(Near(Vec3(tiny, 0, 0).getAngle(Vec3(0, huge, 0)), MATH_PI2));
    MATH_CHECK(axis.getAngle(Vec3()) == 0.0f);
    MATH_CHECK(Vec3().getAngle(axis) == 0.0f);
    MATH_CHECK(axis.getAngle(Vec3(0, quietNaN, 0)) == 0.0f);
    MATH_CHECK(Near(axis.getAngle(Vec3(1, 1e-7f, 0)), 1e-7f, 1e-10f));
    MATH_CHECK(Near(Vec3(huge, huge, 0).getAngle(Vec3(tiny, 0, 0)), MATH_PI4));
}

MATH_TEST(Numerical_AxisAngle)
{
    const Rot expected(Rot1::X, 0.5f);
    MATH_CHECK(Rot(Axis::AxisAngle, Vec3(tiny, 0, 0), 0.5f).isEqual(expected, 2e-6f));
    MATH_CHECK(Rot(Axis::AxisAngle, Vec3(huge, 0, 0), 0.5f).isEqual(expected, 2e-6f));
    const Vec3 axis = Vec3(1, 2, 3).getNorm();
    for (const auto mode : {Axis::AxisAngle, Axis::UnitAxisAngle})
    {
        const Rot rotation(mode, axis, 0.5f);
        MATH_CHECK(rotation.isRotation(5e-6f));
        Rot setter;
        setter.set(mode, axis, 0.5f);
        MATH_CHECK(setter.isEqual(rotation, 0.0f));
        setter.set(mode, Vec3(), 0.5f);
        MATH_CHECK(setter.isIdentity(0.0f));
        MATH_CHECK(Rot(mode, Vec3(infinity, 0, 0), 0.5f).isIdentity(0.0f));
        MATH_CHECK(Rot(mode, axis, infinity).isIdentity(0.0f));
    }
    MATH_CHECK(Rot(Axis::UnitAxisAngle, Vec3(2, 0, 0), 0.5f).isIdentity(0.0f));
    MATH_CHECK(Rot(Rot1::X, quietNaN).isIdentity(0.0f));
    MATH_CHECK(Rot(Rot3::XYZ, 0.3f, 0.2f, infinity).isIdentity(0.0f));
}

MATH_TEST(Numerical_PureRotation)
{
    const Rot rotation(Rot3::XYZ, 0.1f, 0.2f, 0.3f);
    MATH_CHECK(Mat4(Identity).isRotation());
    MATH_CHECK(rotation.isRotation());
    MATH_CHECK(!Trans(1, 2, 3).isRotation());
    MATH_CHECK(!Scale(2, 1, 0.5f).isRotation());
    MATH_CHECK(!Scale(-1, 1, 1).isRotation());
    MATH_CHECK(!(rotation * Trans(1, 2, 3)).isRotation());
    MATH_CHECK(!(Scale(1, 2, 1) * rotation).isRotation());
    Mat4 invalid = rotation;
    invalid.m3(0.25f);
    MATH_CHECK(!invalid.isRotation());
    invalid = rotation;
    invalid.m15(0.0f);
    MATH_CHECK(!invalid.isRotation());
    invalid = Mat4(Identity);
    invalid.m1(0.5f);
    MATH_CHECK(!invalid.isRotation());
    invalid.m1(quietNaN);
    MATH_CHECK(!invalid.isRotation());
    MATH_CHECK(!rotation.isRotation(infinity));
}

MATH_TEST(Numerical_RandomMatrices)
{
    std::mt19937 random(0x413243u);
    for (int sample = 0; sample < sampleCount; ++sample)
    {
        Vec4 rows[4];
        for (int row = 0; row < 4; ++row)
        {
            float values[4];
            for (int column = 0; column < 4; ++column)
                values[column] = Sample(random) + (row == column ? 5.0f : 0.0f);
            rows[row].set(values[0], values[1], values[2], values[3]);
        }
        const Mat4 matrix(rows[0], rows[1], rows[2], rows[3]);
        const Mat3 basis(matrix);
        CheckInverse(matrix);
        CheckInverse(basis);
        MATH_CHECK(matrix.getT().getT().isEqual(matrix, 0.0f));
        MATH_CHECK(basis.getT().getT().isEqual(basis, 0.0f));
        const Vec3 angles = RandomVector(random);
        const Mat4 transform = Rot(Rot3::ZXY, angles.x(), angles.y(), angles.z());
        MATH_CHECK((matrix * transform).getT().isEqual(transform.getT() * matrix.getT(), 3e-6f));
    }
}

MATH_TEST(Numerical_RandomOrientationsAndVectors)
{
    std::mt19937 random(0x726f74u);
    for (int sample = 0; sample < sampleCount; ++sample)
    {
        const Vec3 forward = Vec3(1, 2, 4) + RandomVector(random);
        const Vec3 up = forward + Vec3(2, -2, 0) + RandomVector(random);
        CheckOrientation(forward, up);
        const Vec3 first = forward.getNorm();
        const Vec3 second = up.getNorm();
        const Vec3 cross = first.cross(second);
        MATH_CHECK(std::abs(first.dot(second)) > 0.1f);
        MATH_CHECK(Near(first.dot(first), 1.0f));
        MATH_CHECK(Near(second.dot(second), 1.0f));
        MATH_CHECK(Near(cross.dot(first), 0.0f));
        MATH_CHECK(Near(cross.dot(second), 0.0f));
        MATH_CHECK(Near(first.dot(second), second.dot(first)));
        const Rot rotation(Axis::AxisAngle, first, Sample(random) * MATH_PI);
        const Rot combined = rotation * Rot(Rot1::Y, Sample(random));
        MATH_CHECK(combined.isRotation(5e-6f));
        MATH_CHECK(Near(combined.det(), 1.0f));
    }
}

MATH_TEST(Numerical_NearlyParallelOrientation)
{
    const Vec3 forward(1.0f, 1.0f, 3.0f);
    const Vec3 up(1.00002f, 1.0f, 3.0f);
    CheckOrientation(forward, up);
    CheckOrientation(forward, -up);
}

MATH_TEST(Numerical_RandomNearlyCollinearOrientations)
{
    std::mt19937 random(0x6f727468u);
    for (int sample = 0; sample < sampleCount; ++sample)
    {
        const Vec3 forward = (Vec3(1.0f, 1.0f, 3.0f) + RandomVector(random)).getNorm();
        const Vec3 tangent = forward.cross(Vec3(1.0f, 0.0f, 0.0f)).getNorm();
        const float sign = sample % 2 == 0 ? 1.0f : -1.0f;
        const float offset = 4.5e-5f + Sample(random) * 3.5e-5f;
        const Vec3 up = sign * forward + offset * tangent;

        // Exercise the cross product above the fallback threshold.
        const Vec3 unitUp = up.getNorm();
        const Vec3 cross = unitUp.cross(forward);
        MATH_CHECK(cross.dot(cross) > 8.0e-6f * 8.0e-6f);
        MATH_CHECK(Near(forward.dot(unitUp), sign, 5e-6f, 0.0f));
        CheckOrientation(forward, up);
    }
}
