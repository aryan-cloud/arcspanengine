#include "Arcspan/Math.h"
#include "TestSupport.h"

#include <algorithm>
#include <random>

using namespace Arcspan::Math;

namespace
{
    constexpr int samples = 10000;
    constexpr float tolerance = 2e-5f;

    float Sample(std::mt19937& random)
    {
        return static_cast<float>(random() >> 8) / 8388608.0f - 1.0f;
    }

    Vec3 Vector(std::mt19937& random)
    {
        const float x = Sample(random), y = Sample(random), z = Sample(random);
        return Vec3(x, y, z);
    }

    Vec3 Scales(std::mt19937& random)
    {
        const Vec3 sample = Vector(random);
        const auto makeScale = [](float input)
        {
            return std::copysign(0.25f + 3.0f * std::abs(input), input);
        };
        return Vec3(makeScale(sample.x()), makeScale(sample.y()), makeScale(sample.z()));
    }
}

MATH_TEST(Transform_RandomizedApplicationAndInverse)
{
    std::mt19937 random(0x747273u);
    for (int sample = 0; sample < samples; ++sample)
    {
        const Vec3 axis = Vector(random), input = Vector(random), position = Vector(random);
        const float angle = Sample(random) * MATH_2PI;
        const Transform transform(position, Quat::FromAxisAngle(axis, angle), Scales(random));
        const Rot referenceRotation(Axis::AxisAngle, axis, angle);
        const Mat4 reference = Scale(transform.scale) * referenceRotation * Trans(position);
        MATH_CHECK(transform.toMatrix().isEqual(reference, tolerance));
        const Vec3 point = transform.transformPoint(input), vector = transform.transformVector(input);
        MATH_CHECK(point.isEqual(Vec3(Vec4(input, 1) * reference), tolerance));
        MATH_CHECK(vector.isEqual(Vec3(Vec4(input, 0) * reference), tolerance));
        const Vec3 direction = transform.transformDirection(input);
        MATH_CHECK(direction.isEqual(Vec3(Vec4(input, 0) * referenceRotation), tolerance));
        MATH_CHECK(std::abs(direction.dot(direction) - input.dot(input)) <= tolerance);
        Mat4 inverse;
        MATH_CHECK(transform.tryInverseMatrix(inverse));
        MATH_CHECK((reference * inverse).isIdentity(tolerance));
        MATH_CHECK((inverse * reference).isIdentity(tolerance));
        Vec3 result;
        MATH_CHECK(transform.tryInverseTransformPoint(point, result) && result.isEqual(input, tolerance));
        MATH_CHECK(transform.tryInverseTransformVector(vector, result) && result.isEqual(input, tolerance));

        const Vec3 tangentA = Vector(random), tangentB = Vector(random);
        const Vec3 normal = tangentA.cross(tangentB);
        MATH_CHECK(transform.tryTransformNormal(normal, result));
        MATH_CHECK(std::abs(result.dot(transform.transformVector(tangentA))) <= tolerance);
        MATH_CHECK(std::abs(result.dot(transform.transformVector(tangentB))) <= tolerance);
        MATH_CHECK(std::abs(result.dot(result) - 1.0f) <= tolerance);
    }
}

MATH_TEST(Transform_RandomizedDecompositionAndInterpolation)
{
    std::mt19937 random(0x6465636fu);
    for (int sample = 0; sample < samples; ++sample)
    {
        const Vec3 axis = Vector(random), position = Vector(random), goal = Vector(random);
        const float angle = Sample(random) * MATH_PI;
        const Vec3 scales = Scales(random);
        const float factor = std::ldexp(1.0f, sample % 181 - 90);
        const Mat4 original = Scale(scales * factor) * Rot(Axis::AxisAngle, axis, angle) * Trans(position);
        Transform recovered;
        MATH_CHECK(Transform::tryFromMatrix(original, recovered));
        const Mat4 reconstructed = recovered.toMatrix();
        MATH_CHECK(reconstructed.get(Row4::i3).isEqual(original.get(Row4::i3), 0.0f));
        for (Row4 row : {Row4::i0, Row4::i1, Row4::i2})
        {
            const Vec4 expected = original.get(row);
            const float magnitude = std::max({std::abs(expected.x()), std::abs(expected.y()), std::abs(expected.z())});
            MATH_CHECK(reconstructed.get(row).isEqual(expected, tolerance * magnitude));
        }
        const float t = 0.5f * (1.0f + Sample(random));
        const Transform a(position), b(goal, Quat::FromAxisAngle(axis, angle), Vec3(2, 2, 2));
        const Transform mid = Transform::Interpolate(a, b, t);
        MATH_CHECK(mid.rotation.isNormalized(tolerance));
        MATH_CHECK(mid.position.isEqual(position * (1.0f - t) + goal * t, tolerance));
        MATH_CHECK(mid.rotation.toMatrix().isEqual(Rot(Axis::AxisAngle, axis, angle * t), 2e-4f));
    }
}
